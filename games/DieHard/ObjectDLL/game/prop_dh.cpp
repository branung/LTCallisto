// Die Hard's CProp: a prop model whose pieces break off and which can be pushed or knocked
// over. Its property array is generated in props_dh.cpp and repeated here for the class macros.

#include "prop_dh.h"
#include "iltcommon.h"
#include "iltmodel.h"
#include "iltphysics.h"
#include "iobjectplugin.h"
#include <math.h>
#include <string.h>

// Die Hard's prop records and their manager
#include "dh/PropTypeMgr.h"


class CPropPlugin : public IObjectPlugin
{
public:
	virtual LTRESULT PreHook_EditStringList(const char* szRezPath, const char* szPropName,
		char** aszStrings, uint32* pcStrings, const uint32 cMaxStrings, const uint32 cMaxStringLength);
	virtual LTRESULT PreHook_Dims(const char* szRezPath, const char* szPropValue,
		char* szModelFilenameBuf, int nModelFilenameBufLen, LTVector & vDims);

protected:
	CPropTypeMgrPlugin	m_PropTypeMgrPlugin;
};

#include "dh/ServerSoundMgr.h"

extern ILTCSBase* g_pBaseLT;
// The server interface ObjectMessageFn reads an object's scale through
extern ILTServer* g_pDHServerDE;

#include "dh/DebrisMgr.h"

LTBOOL SendTriggerMsgToObjects(LPBASECLASS pSender, const char* pName, const char* pMsg);

// Die Hard's property reader
void SetPropSource(uint32 dwUserData);
LTBOOL GetPropString(const char* pName, char* pBuf);
LTBOOL DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
LTBOOL DH_GetPropVector(const char* pName, LTVector* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);
void DH_GetPropRotation(const char* pName, LTRotation* pVal);
LTBOOL DH_PropIsSet(const char* pName);

LTBOOL MoveObjectToFloor(HOBJECT hObj);


BEGIN_CLASS(CProp)
	ADD_STRINGPROP_FLAG(Filename, "", 0x4014)
	ADD_STRINGPROP_FLAG(Skin0, "", 0x4000)
	ADD_STRINGPROP_FLAG(Skin1, "", 0x4000)
	ADD_VECTORPROP_VAL_FLAG(Scale, 1.0f, 1.0f, 1.0f, 0)
	ADD_BOOLPROP_FLAG(Visible, LTTRUE, 0)
	ADD_BOOLPROP_FLAG(Solid, LTFALSE, 0)
	ADD_BOOLPROP_FLAG(Gravity, LTFALSE, 0)
	ADD_BOOLPROP_FLAG(Shadow, LTFALSE, 0)
	ADD_BOOLPROP_FLAG(MoveToFloor, LTTRUE, 0)
	ADD_BOOLPROP_FLAG(DetailTexture, LTFALSE, 0)
	ADD_BOOLPROP_FLAG(Chrome, LTFALSE, 0)
	ADD_REALPROP_FLAG(Alpha, 1.0f, 0)
	ADD_COLORPROP_FLAG(ObjectColor, 255.0f, 255.0f, 255.0f, 0)
	ADD_BOOLPROP_FLAG(Chromakey, LTFALSE, 0)
	ADD_BOOLPROP_FLAG(Additive, LTFALSE, 0)
	ADD_BOOLPROP_FLAG(Multiply, LTFALSE, 0)
	ADD_BOOLPROP_FLAG(RayHit, LTTRUE, 0)
	ADD_STRINGPROP_FLAG(TouchSound, "", 0x4000)
	ADD_REALPROP_FLAG(TouchSoundRadius, 500.0f, 0x2)
	ADD_STRINGPROP_FLAG(Type, "None", 0x20014)
END_CLASS_DEFAULT_FLAGS_PLUGIN(CProp, GameBase, NULL, NULL, 0, CPropPlugin)

LTRESULT CPropPlugin::PreHook_EditStringList(const char* szRezPath, const char* szPropName,
	char** aszStrings, uint32* pcStrings, const uint32 cMaxStrings, const uint32 cMaxStringLength)
{
	if (!g_pBaseLT)
	{
		g_pBaseLT = g_pLTServer;
	}

	if (_stricmp("Type", szPropName) == 0)
	{
		if (m_PropTypeMgrPlugin.PreHook_EditStringList(szRezPath, szPropName,
			aszStrings, pcStrings, cMaxStrings, cMaxStringLength) == LT_OK)
		{
			return LT_OK;
		}
	}

	return LT_UNSUPPORTED;
}

LTRESULT CPropPlugin::PreHook_Dims(const char* szRezPath, const char* szPropValue,
	char* szModelFilenameBuf, int nModelFilenameBufLen, LTVector & vDims)
{
	if (m_PropTypeMgrPlugin.PreHook_Dims(szRezPath, szPropValue,
		szModelFilenameBuf, nModelFilenameBufLen, vDims) == LT_OK)
	{
		return LT_OK;
	}

	return LT_UNSUPPORTED;
}

// TriggerMsg's parse state
static char s_tokenSpace[PARSE_MAXTOKENS*PARSE_MAXTOKENSIZE];
static char *s_pTokens[PARSE_MAXTOKENS];
static char *s_pCommandPos;
static ILTMath* s_pMathLT;

// The memset clears 100 bytes of the 100 piece counts; PostPropRead sets them all.
CProp::CProp() : GameBase(OT_MODEL)
{
	m_bMoveToFloor = LTTRUE;
	m_vScale.Init(1.0f, 1.0f, 1.0f);
	m_vObjectColor.Init(255.0f, 255.0f, 255.0f);
	m_dwUsrFlgs = 0x20000;
	m_dwFlags2 = 0;
	m_hstrTouchSound = LTNULL;
	m_hTouchSnd = LTNULL;
	m_dw224 = 0;
	m_b24c = LTFALSE;
	m_bFalling = LTFALSE;
	m_nPropTypeId = 0;
	m_dwFlags = 0x800000;
	m_fAlpha = 1.0f;
	m_fTouchSoundRadius = 500.0f;
	memset(m_nPieceHits, 0, DH_PROP_MAX_PIECES);
	m_nSurfaceType = -1;
}

CProp::~CProp()
{
	if (m_hstrTouchSound)
	{
		g_pLTServer->FreeString(m_hstrTouchSound);
		m_hstrTouchSound = LTNULL;
	}

	if (m_hTouchSnd)
	{
		g_pLTServer->KillSound(m_hTouchSnd);
		m_hTouchSnd = LTNULL;
	}
}

LTBOOL CProp::DH_TestHit(IntersectInfo* pInfo, LTVector* pvDir)
{
	if (!m_nPropTypeId) return LTTRUE;

	PROPTYPE* pType = g_pPropTypeMgr->GetPropType(m_nPropTypeId);
	if (!pType) return LTTRUE;
	PROPHITBOXES* pHitBoxes = pType->pHitBoxes;
	if (!pHitBoxes) return LTTRUE;

	LTBOOL bHit;
	if (pType->pPieces)
	{
		bHit = pHitBoxes->TestPieces(pInfo->m_hObject, pvDir, pInfo, pInfo, m_nPieceHits);
	}
	else
	{
		bHit = pHitBoxes->Test(pInfo->m_hObject, pvDir, pInfo, pInfo);
	}

	if (bHit)
	{
		m_dwHitBox = pType->pHitBoxes->m_nHitBox;
	}

	return bHit;
}

uint32 CProp::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_TOUCHNOTIFY:
		{
			HandleTouch((HOBJECT)pData);
		}
		break;

		case MID_PRECREATE:
		{
			if (!pData) break;

			if (fData != PRECREATE_SAVEGAME)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			uint32 dwRet = GameBase::EngineMessageFn(MID_PRECREATE, pData, fData);

			if (fData != PRECREATE_SAVEGAME)
			{
				PostPropRead((ObjectCreateStruct*)pData);
			}

			CacheFiles();
			return dwRet;
		}

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}
		}
		break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// Where a damage message says the hit was, and how hard.
struct DHHitInfo
{
	LTVector	vPos;
	LTFLOAT		fImpulse;
};


int GetRandom(int nMin, int nMax);

// MID_DAMAGE, as long as the prop is not broken. With a prop type:
// - a movable prop is pushed along the hit's direction (mass under 1000) and
//   set turning about the vertical by the hit's lever arm, and a prop that
//   can flip is knocked over when hit above 0.85 of its height: about the
//   side axis that faces the hit most (flip type 0) or the axis across the
//   hit (any other flip type);
// - a bomb, or damage type 7, breaks everything at once (DH_BreakAll) and
//   kills the prop;
// - otherwise the hit box hit (DH_TestHit) names a piece: it loses the
//   damage from its hit count and breaks off when that reaches 0, unless
//   its group has had its fill of broken pieces, spawning it (special effect
//   0x2d) or showing its "_dmg" replacement, and breaking every piece when
//   it says so; a prop without pieces loses hit points instead. When nothing
//   is left standing, it dies: the update stops, the die target gets its
//   message and the object is removed;
// - the hit, piece and death debris (special effect 0x10) and the piece and
//   death sounds follow.
uint32 CProp::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	if (messageID == MID_DAMAGE && !m_bBroken)
	{
		LTBOOL bHit = LTFALSE;
		LTBOOL bPieceBroke = LTFALSE;
		LTBOOL bDied = LTFALSE;
		PROPPIECE* pPiece = LTNULL;

		LTVector vDir;
		g_pLTServer->ReadFromMessageVector(hRead, &vDir);
		g_pLTServer->ReadFromMessageFloat(hRead);
		LTFLOAT fDamage = g_pLTServer->ReadFromMessageFloat(hRead);
		int eType = g_pLTServer->ReadFromMessageByte(hRead);
		HOBJECT hDamager = g_pLTServer->ReadFromMessageObject(hRead);
		g_pLTServer->ReadFromMessageObject(hRead);
		DHHitInfo hit;
		g_pLTServer->ReadFromMessageVector(hRead, &hit.vPos);
		hit.fImpulse = g_pLTServer->ReadFromMessageFloat(hRead);
		LTVector vPoint;
		g_pLTServer->ReadFromMessageVector(hRead, &vPoint);

		PROPTYPE* pType;
		if (m_nPropTypeId > 0 && (pType = g_pPropTypeMgr->GetPropType(m_nPropTypeId)))
		{
			LTVector vHitDir = vDir;
			LTVector vHitPos = vPoint;

			LTVector vObjPos;
			g_pLTServer->GetObjectPos(m_hObject, &vObjPos);
			s_pMathLT = g_pLTServer->GetMathLT();

			if (pType->bCanMove)
			{
				// The push and the spin, both on the ground plane.
				LTVector vFlatDir;
				vFlatDir.y = 0.0f;
				vFlatDir.x = vHitDir.x;
				vFlatDir.z = vHitDir.z;
				LTVector vRel = vHitPos - vObjPos;
				LTVector vRelDir;
				*(LTVector*)&vRelDir = vRel;
				vRelDir.Normalize();
				LTVector vFlatRel;
				vFlatRel.y = 0.0f;
				vFlatRel.x = vRel.x;
				vFlatRel.z = vRel.z;

				LTFLOAT fDot = vRelDir.Dot(vHitDir);
				if (fDot >= 0.0f)
				{
					fDot = -fDot;
				}

				LTFLOAT fSide = vFlatRel.Cross(vFlatDir).y;
				LTVector vArm;
				vArm = vFlatRel - vFlatDir * vFlatRel.Dot(vFlatDir);
				LTFLOAT fLen = vArm.Mag();
				LTFLOAT fTorque = (fSide > 0.0f ? -1.0f : 1.0f) * fLen;

				int nMass = pType->nMass;
				if (nMass < 1000 && nMass > 0)
				{
					LTVector vPush = vHitDir;
					vPush *= (10000.0f / (LTFLOAT)nMass) * (-fDot);
					if (vPush.y <= 0.0f)
					{
						vPush.y = -vPush.y;
					}

					ILTPhysics* pPhysics = g_pLTServer->Physics();
					LTVector vVel;
					pPhysics->GetVelocity(m_hObject, &vVel);
					vVel = vVel * 0.2f + vPush;
					pPhysics->SetVelocity(m_hObject, &vVel);
					SetNextUpdate(0.01f);
				}

				if (!m_bFalling && pType->nMass < 1000 && pType->nMass > 0)
				{
					g_pLTServer->GetObjectRotation(m_hObject, &m_rRot);
					m_fAngle = 0.0f;
					m_fAngVel = (20.0f / (LTFLOAT)pType->nMass) * fTorque;
					if (m_fAngVel > 0.0f)
					{
						m_vAxis.Init(0.0f, 1.0f, 0.0f);
					}
					else
					{
						m_vAxis.Init(0.0f, -1.0f, 0.0f);
						m_fAngVel = -m_fAngVel;
					}

					SetNextUpdate(0.01f);
				}

				if (pType->bCanFlip)
				{
					LTVector vDims;
					g_pLTServer->GetObjectDims(m_hObject, &vDims);

					if (!m_b24c && vDims.y * 0.85f < vRel.y)
					{
						if (!pType->nFlipType)
						{
							// Over the side the hit faces most: right, forward,
							// left or back (up and down are skipped).
							int nBest = 0;
							int aAxis[6] = { 2, -1, 3, 5, -1, 0 };

							LTRotation rRot;
							g_pLTServer->GetObjectRotation(m_hObject, &rRot);

							LTVector av[6];
							g_pLTServer->GetRotationVectors(&rRot, &av[1], &av[0], &av[2]);
							int i;	// One declaration for both loops, because GCC scopes a for variable to the loop
							for (i = 0; i < 3; i++)
							{
								av[i + 3] = -av[i];
							}

							LTFLOAT fBest = -10000.0f;
							for (i = 0; i < 6; i++)
							{
								if (i == 1 || i == 4) continue;

								LTFLOAT f = -vHitDir.Dot(av[i]);
								if (f > fBest)
								{
									fBest = f;
									nBest = i;
								}
							}

							int nAxis = aAxis[nBest];
							if (nAxis > -1)
							{
								m_b24c = LTTRUE;
								m_bFalling = LTTRUE;
								m_vAxis = av[nAxis];
								m_fAngVel = 10.0f;
								m_fAngle = 0.0f;
							}

							SetNextUpdate(0.01f);
						}
						else
						{
							m_b24c = LTTRUE;
							m_bFalling = LTTRUE;
							m_vAxis = vHitDir.Cross(LTVector(0.0f, 1.0f, 0.0f));
							m_fAngle = 0.0f;
							m_fAngVel = 10.0f;
							SetNextUpdate(0.01f);
						}
					}
				}
			}

			// A bomb, or damage type 7, breaks it all.
			HCLASS hClass = g_pLTServer->GetObjectClass(hDamager);
			if (hClass == g_pLTServer->GetClass("CBomb") || eType == 7)
			{
				DH_BreakAll(hRead);
				SetNextUpdate(0.0f);

				if (pType->szDieTarget && pType->szDieMessage)
				{
					SendTriggerMsgToObjects(LTNULL, pType->szDieTarget, pType->szDieMessage);
				}

				Remove();
				m_bBroken = LTTRUE;
			}

			PROPHITBOXES* pHitBoxes = pType->pHitBoxes;
			if (pHitBoxes && ((int)m_dwHitBox < 0 || (int)m_dwHitBox >= pHitBoxes->m_nNum))
			{
				goto effects;
			}

			if (pType->pHitBoxes && pType->pPieces)
			{
				bHit = LTTRUE;
				if (!pType->bCanBreak) goto effects;

				int nPiece = pHitBoxes->m_pBoxes[m_dwHitBox].m_nPiece;
				if (nPiece == -1) goto effects;

				int nHits = m_nPieceHits[nPiece];
				if (nHits <= 0) goto effects;

				pPiece = &pType->pPieces->pPieces[nPiece];

				int nMaxBreak = 100000;
				if (pType->pGroups)
				{
					if (m_b24c)
					{
						nMaxBreak = pType->pGroups->pGroups[pPiece->nGroupId].nMaxBreakFlipped;
					}
					else
					{
						nMaxBreak = pType->pGroups->pGroups[pPiece->nGroupId].nMaxBreak;
					}
				}

				if (m_nGroupHits[pPiece->nGroupId] >= nMaxBreak) goto effects;

				int nLeft = nHits - (int)fDamage;
				if (nLeft >= 0)
				{
					m_nPieceHits[nPiece] = nLeft;
				}
				else
				{
					m_nPieceHits[nPiece] = 0;
				}

				if (m_nPieceHits[nPiece] > 0) goto effects;

				m_nGroupHits[pPiece->nGroupId]++;
				bPieceBroke = LTTRUE;

				HMODELPIECE hPiece;
				ILTModel* pModelLT = g_pLTServer->GetModelLT();
				pModelLT->GetPiece(m_hObject, (char*)pType->pPieces->pPieces[nPiece].szName, hPiece);
				g_pLTServer->GetModelLT()->SetPieceHideStatus(m_hObject, hPiece, LTTRUE);

				if (pPiece->bSpawn && !pPiece->bSpawnInBreakAll)
				{
					HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vObjPos);
					g_pLTServer->WriteToMessageByte(hMessage, 0x2d);
					g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
					g_pLTServer->WriteToMessageWord(hMessage, nPiece);
					g_pLTServer->WriteToMessageVector(hMessage, &vHitPos);
					g_pLTServer->WriteToMessageVector(hMessage, &vHitDir);
					g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
				}
				else if (pPiece->nReplace)
				{
					// The piece's damaged replacement comes into view.
					char szName[64];
					strcpy(szName, pPiece->szName);
					strcat(szName, "_dmg");

					HMODELPIECE hDmg;
					g_pLTServer->GetModelLT()->GetPiece(m_hObject, szName, hDmg);
					g_pLTServer->GetModelLT()->SetPieceHideStatus(m_hObject, hDmg, LTFALSE);
				}

				if (pPiece->bBreakAll)
				{
					for (int i = 0; i < pType->pPieces->nNumPieces; i++)
					{
						if (pType->pPieces->pPieces[i].nHitPoints == 10000) continue;
						if (m_nPieceHits[i] <= 0) continue;

						m_nPieceHits[i] = 0;

						ILTModel* pModel = g_pLTServer->GetModelLT();
						pModel->GetPiece(m_hObject, (char*)pType->pPieces->pPieces[i].szName, hPiece);
						g_pLTServer->GetModelLT()->SetPieceHideStatus(m_hObject, hPiece, LTTRUE);

						if (pType->pPieces->pPieces[i].bSpawn)
						{
							HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vObjPos);
							g_pLTServer->WriteToMessageByte(hMessage, 0x2d);
							g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
							g_pLTServer->WriteToMessageWord(hMessage, i);
							g_pLTServer->WriteToMessageVector(hMessage, &vHitPos);
							g_pLTServer->WriteToMessageVector(hMessage, &vHitDir);
							g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
						}
					}
				}
			}
			else
			{
				bHit = LTTRUE;
				if (!pType->bCanBreak) goto effects;

				m_nHitPoints -= (int)fDamage;
				if (m_nHitPoints > 0) goto effects;
			}

			// Anything still standing?
			{
				int nLeft = 0;
				if (pType->pHitBoxes)
				{
					if (pType->pPieces)
					{
						int nPieces = pType->pPieces->nNumPieces;
						for (int i = 0; i < nPieces; i++)
						{
							nLeft = m_nPieceHits[i];
							if (nLeft) break;
						}
					}
				}
				else
				{
					nLeft = m_nHitPoints;
				}

				if (nLeft <= 0)
				{
					SetNextUpdate(0.0f);

					if (pType->szDieTarget && pType->szDieMessage)
					{
						SendTriggerMsgToObjects(LTNULL, pType->szDieTarget, pType->szDieMessage);
					}

					Remove();
					m_bBroken = LTTRUE;
					bDied = LTTRUE;
				}
			}

		effects:
			LTRotation rRot;
			g_pLTServer->GetObjectRotation(m_hObject, &rRot);
			LTVector vScale;
			g_pDHServerDE->GetObjectScale(m_hObject, &vScale);

			if (pType->nHitDebris && bHit)
			{
				if (g_pDebrisMgr->GetDebris((uint8)pType->nHitDebris))
				{
					HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vHitPos);
					g_pLTServer->WriteToMessageByte(hMessage, 0x10);
					g_pLTServer->WriteToMessageRotation(hMessage, &rRot);
					g_pLTServer->WriteToMessageCompPosition(hMessage, &vHitPos);
					g_pLTServer->WriteToMessageByte(hMessage, (uint8)pType->nHitDebris);
					g_pLTServer->EndMessage(hMessage);
				}
			}

			LTVector vPiecePos;
			if (pType->nPieceDebris && bPieceBroke)
			{
				if (g_pDebrisMgr->GetDebris((uint8)pType->nPieceDebris) && pPiece)
				{
					// Where the piece is, in the world.
					LTMatrix mMat;
					rRot.ConvertToMatrix(mMat);
					mMat.Scale(vScale.x, vScale.y, vScale.z);
					mMat.SetTranslation(vObjPos);
					mMat.Apply(pPiece->vOffset, vPiecePos);

					HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vPiecePos);
					g_pLTServer->WriteToMessageByte(hMessage, 0x10);
					g_pLTServer->WriteToMessageRotation(hMessage, &rRot);
					g_pLTServer->WriteToMessageCompPosition(hMessage, &vPiecePos);
					g_pLTServer->WriteToMessageByte(hMessage, (uint8)pType->nPieceDebris);
					g_pLTServer->EndMessage(hMessage);
				}
			}

			if (pType->pPieceSound && bPieceBroke && pType->pPieceSound->nNumSounds)
			{
				g_pLTServer->GetObjectPos(m_hObject, &vPiecePos);
				g_pServerSoundMgr->PlaySoundFromPos(vPiecePos,
					pType->pPieceSound->szSounds[GetRandom(0, pType->pPieceSound->nNumSounds - 1)],
					pType->pPieceSound->fRadius, SOUNDPRIORITY_MISC_LOW);
			}

			if (pType->nDieDebris && bDied)
			{
				if (g_pDebrisMgr->GetDebris((uint8)pType->nDieDebris))
				{
					HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vObjPos);
					g_pLTServer->WriteToMessageByte(hMessage, 0x10);
					g_pLTServer->WriteToMessageRotation(hMessage, &rRot);
					g_pLTServer->WriteToMessageCompPosition(hMessage, &vObjPos);
					g_pLTServer->WriteToMessageByte(hMessage, (uint8)pType->nDieDebris);
					g_pLTServer->EndMessage(hMessage);
				}
			}

			if (pType->pAllSound && bDied && pType->pAllSound->nNumSounds)
			{
				g_pLTServer->GetObjectPos(m_hObject, &vPiecePos);
				g_pServerSoundMgr->PlaySoundFromPos(vPiecePos,
					pType->pAllSound->szSounds[GetRandom(0, pType->pAllSound->nNumSounds - 1)],
					pType->pAllSound->fRadius, SOUNDPRIORITY_MISC_LOW);
			}
		}
	}

	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

// Reads the damage message again and breaks off every piece still standing,
// spawning the ones that say so (special effect 0x2d).
void CProp::DH_BreakAll(HMESSAGEREAD hRead)
{
	LTVector vDir;
	g_pLTServer->ReadFromMessageVector(hRead, &vDir);
	g_pLTServer->ReadFromMessageFloat(hRead);
	g_pLTServer->ReadFromMessageFloat(hRead);
	g_pLTServer->ReadFromMessageByte(hRead);
	g_pLTServer->ReadFromMessageObject(hRead);
	g_pLTServer->ReadFromMessageObject(hRead);
	DHHitInfo hit;
	g_pLTServer->ReadFromMessageVector(hRead, &hit.vPos);
	hit.fImpulse = g_pLTServer->ReadFromMessageFloat(hRead);
	LTVector vDir2;
	g_pLTServer->ReadFromMessageVector(hRead, &vDir2);

	PROPTYPE* pType;
	if (m_nPropTypeId > 0 && (pType = g_pPropTypeMgr->GetPropType(m_nPropTypeId)))
	{
		LTVector vSpawnDir = vDir;
		LTVector vSpawnDir2 = vDir2;

		LTVector vObjPos;
		g_pLTServer->GetObjectPos(m_hObject, &vObjPos);

		if (pType->pPieces)
		{
			for (int i = 0; i < pType->pPieces->nNumPieces; i++)
			{
				if (m_nPieceHits[i] <= 0) continue;

				m_nPieceHits[i] = 0;

				HMODELPIECE hPiece;
				g_pLTServer->GetModelLT()->GetPiece(m_hObject, (char*)pType->pPieces->pPieces[i].szName, hPiece);
				g_pLTServer->GetModelLT()->SetPieceHideStatus(m_hObject, hPiece, LTTRUE);

				if (pType->pPieces->pPieces[i].bSpawn)
				{
					HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&vObjPos);
					g_pLTServer->WriteToMessageByte(hMessage, 0x2d);
					g_pLTServer->WriteToMessageObject(hMessage, m_hObject);
					g_pLTServer->WriteToMessageWord(hMessage, i);
					g_pLTServer->WriteToMessageVector(hMessage, &vSpawnDir2);
					g_pLTServer->WriteToMessageVector(hMessage, &vSpawnDir);
					g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
				}
			}
		}
	}
}

// The fall after a knock: the angle grows by the rate, which decays by three
// times a second until the prop is down, then settles.
void CProp::Update()
{
	LTFLOAT fTime, fAngle;
	uint32 dwFlags2;
	g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags2);
	if (dwFlags2 & 0x1000) return;

	fTime = g_pLTServer->GetFrameTime();
	SetNextUpdate(0.01f, eControlDeactivation);

	m_fAngle = fAngle = m_fAngle + fTime * m_fAngVel;

	if (!m_bFalling)
	{
		m_fAngVel = m_fAngVel - (fTime * 3.0f) * m_fAngVel;
	}
	else if (fAngle >= MATH_HALFPI)
	{
		m_fAngle = MATH_HALFPI;
		m_fAngVel = 0.0f;
	}

	LTRotation rRot(0.0f, 0.0f, 0.0f, 1.0f);
	s_pMathLT->RotateAroundAxis(rRot, m_vAxis, m_fAngle);

	LTRotation rNew = rRot * m_rRot;
	g_pLTServer->SetObjectRotation(m_hObject, &rNew);

	if (m_fAngVel < 0.3f)
	{
		if (m_bFalling)
		{
			m_bFalling = LTFALSE;
		}

		m_fAngVel = 0.0f;
		SetNextUpdate(0.0f, eControlDeactivation);
		g_pLTServer->GetObjectRotation(m_hObject, &m_rRot);
	}

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	LTVector vScale;
	g_pLTServer->GetObjectScale(m_hObject, &vScale);
	DH_SetDimsFromKeyPoints(&rNew, &vPos, &vScale);
}

// The dims that hold every key point of the prop type, turned and scaled.
LTBOOL CProp::DH_SetDimsFromKeyPoints(LTRotation* pRot, LTVector* pvPos, LTVector* pvScale)
{
	PROPTYPE* pType = g_pPropTypeMgr->GetPropType(m_nPropTypeId);
	if (!pType) return LTFALSE;
	if (!pType->pKeyPoints) return LTFALSE;

	LTMatrix mMat;
	pRot->ConvertToMatrix(mMat);
	mMat.Scale(pvScale->x, pvScale->y, pvScale->z);

	LTVector vCur;
	LTVector vPos = *pvPos;
	LTVector vDims(1.0f, 1.0f, 1.0f);
	mMat.SetTranslation(vPos);
	LTVector vPt;

	PROPKEYPOINT* pKeyPoint = pType->pKeyPoints->pKeyPoints;
	for (int i = 0; i < pType->pKeyPoints->nNumKeyPoints; i++)
	{
		mMat.Apply(pKeyPoint->vOffset, vPt);
		vPt -= *pvPos;

		vPt.x = (LTFLOAT)fabs(vPt.x);
		vPt.y = (LTFLOAT)fabs(vPt.y);
		vPt.z = (LTFLOAT)fabs(vPt.z);

		if (vPt.x > vDims.x) vDims.x = vPt.x;
		if (vPt.y > vDims.y) vDims.y = vPt.y;
		if (vPt.z > vDims.z) vDims.z = vPt.z;

		pKeyPoint++;
	}

	g_pLTServer->GetObjectDims(m_hObject, &vCur);
	if (!vCur.NearlyEquals(vDims, 1.0f))
	{
		g_pLTServer->SetObjectDims(m_hObject, &vDims);
	}

	return LTTRUE;
}

void CProp::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropReal("Alpha", &m_fAlpha);
	DH_GetPropVector("ObjectColor", &m_vObjectColor);
	DH_GetPropBool("MoveToFloor", &m_bMoveToFloor);
	DH_GetPropVector("Scale", &m_vScale);
	DH_GetPropReal("TouchSoundRadius", &m_fTouchSoundRadius);
	DH_GetPropRotation("Rotation", &m_rRot);

	if (DH_PropIsSet("Chrome"))
	{
		m_dwFlags |= FLAG_ENVIRONMENTMAP;
	}

	if (DH_PropIsSet("RayHit"))
	{
		m_dwFlags |= FLAG_RAYHIT;
	}

	if (DH_PropIsSet("DetailTexture"))
	{
		m_dwFlags |= 0x8;
	}

	if (DH_PropIsSet("Additive"))
	{
		m_dwFlags2 |= FLAG2_ADDITIVE;
		m_dwFlags |= FLAG_FOGDISABLE;
	}

	if (DH_PropIsSet("Multiply"))
	{
		m_dwFlags2 |= FLAG2_MULTIPLY;
		m_dwFlags |= FLAG_FOGDISABLE;
	}

	if (DH_GetPropHString("TouchSound", &m_hstrTouchSound))
	{
		m_dwFlags |= FLAG_TOUCH_NOTIFY;
	}

	GetPropString("Filename", pStruct->m_Filename);
	GetPropString("Skin", pStruct->m_SkinNames[0]);
	GetPropString("Skin0", pStruct->m_SkinNames[0]);
	GetPropString("Skin1", pStruct->m_SkinNames[1]);
	GetPropString("Skin2", pStruct->m_SkinNames[2]);
	GetPropString("Skin3", pStruct->m_SkinNames[3]);

	GenericProp genProp;
	m_pPropType = LTNULL;
	if (GetPropString("Type", genProp.m_String))
	{
		m_pPropType = g_pPropTypeMgr->GetPropType(genProp.m_String);
	}
	else
	{
		m_pPropType = g_pPropTypeMgr->GetPropType((uint32)0);
	}

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

void CProp::PostPropRead(ObjectCreateStruct* pStruct)
{
	PROPTYPE* pType = m_pPropType;
	m_dwFlags |= 0x8000180;

	if (!pType || !pType->szFilename || !pType->nId) return;

	m_nPropTypeId = pType->nId;

	char* pDst = pStruct->m_Filename;
	strncpy(pDst, pType->szFilename, MAX_CS_FILENAME_LEN);
	pDst[MAX_CS_FILENAME_LEN] = '\0';

	int i;	// DIEHARD: declared outside the loop, which GCC scopes to the loop
	for (i = 0; i < pType->nNumSkins; i++)
	{
		pDst = pStruct->m_SkinNames[i];
		strncpy(pDst, pType->szSkins[i], MAX_CS_FILENAME_LEN);
		pDst[MAX_CS_FILENAME_LEN] = '\0';
	}
	pStruct->m_SkinName[MAX_CS_FILENAME_LEN] = '\0';

	m_fTouchSoundRadius = (LTFLOAT)pType->nTouchSoundRadius;
	m_vObjectColor = pType->vObjectColor;
	m_bMoveToFloor = pType->bMoveToFloor;
	m_fAlpha = pType->fAlpha;
	m_nSurfaceType = pType->nSurfaceType;

	if (m_vScale.x == 1.0 && m_vScale.y == 1.0 && m_vScale.z == 1.0)
	{
		m_vScale = pType->vScale;
	}

	m_dwFlags |= (pType->bVisible != 0);
	m_dwFlags |= pType->bSolid ? FLAG_SOLID : 0;
	m_dwFlags |= pType->bGravity ? 0x20000 : 0;
	m_dwFlags |= pType->bShadow ? FLAG_SHADOW : 0;
	m_dwFlags |= pType->bChrome ? FLAG_ENVIRONMENTMAP : 0;
	m_dwFlags |= pType->bDetailTexture ? 0x8 : 0;

	if (pType->bRayHit)
	{
		m_dwFlags |= 0x11000;
	}

	if (pType->bAdditive)
	{
		m_dwFlags2 |= FLAG2_ADDITIVE;
		m_dwFlags |= FLAG_FOGDISABLE;
	}

	if (pType->bMultiply)
	{
		m_dwFlags2 |= FLAG2_MULTIPLY;
		m_dwFlags |= FLAG_FOGDISABLE;
	}

	if (pType->bChromaKey)
	{
		m_dwFlags2 |= FLAG2_CHROMAKEY;
	}

	if (pType->szTouchSound)
	{
		if (m_hstrTouchSound)
		{
			g_pLTServer->FreeString(m_hstrTouchSound);
			m_hstrTouchSound = LTNULL;
		}

		m_hstrTouchSound = g_pLTServer->CreateString(pType->szTouchSound);
		m_dwFlags |= FLAG_TOUCH_NOTIFY;
	}

	m_nHitPoints = pType->nHitPoints;

	for (i = 0; i < DH_PROP_MAX_PIECES; i++)
	{
		m_nPieceHits[i] = 10000000;
	}

	for (i = 0; i < (pType->pPieces ? pType->pPieces->nNumPieces : 0); i++)
	{
		m_nPieceHits[i] = pType->pPieces->pPieces[i].nHitPoints;
		if (m_nPieceHits[i] == -1)
		{
			m_nPieceHits[i] = 1000000;
		}
	}
}

void CProp::InitialUpdate()
{
	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(m_hObject) | 0x100;
	if (m_nPropTypeId < 0x100)
	{
		dwFlags |= m_nPropTypeId << 24;
	}
	dwFlags |= m_nSurfaceType & 0xff;
	g_pLTServer->SetObjectUserFlags(m_hObject, m_dwUsrFlgs | dwFlags);

	dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
	g_pLTServer->SetObjectFlags(m_hObject, m_dwFlags | dwFlags);

	g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags);
	g_pLTServer->Common()->SetObjectFlags(m_hObject, OFT_Flags2, m_dwFlags2 | dwFlags);

	LTFLOAT r, g, b;
	m_vObjectColor.x = r = m_vObjectColor.x * (1.0f / 255.0f);
	m_vObjectColor.y = g = m_vObjectColor.y * (1.0f / 255.0f);
	m_vObjectColor.z = b = m_vObjectColor.z * (1.0f / 255.0f);
	g_pLTServer->SetObjectColor(m_hObject, r, g, b, m_fAlpha);

	g_pLTServer->ScaleObject(m_hObject, &m_vScale);

	LTVector vPos;
	g_pLTServer->GetObjectPos(m_hObject, &vPos);
	LTRotation rRot;
	g_pLTServer->GetObjectRotation(m_hObject, &rRot);

	if (!DH_SetDimsFromKeyPoints(&rRot, &vPos, &m_vScale))
	{
		LTVector vDims;
		g_pLTServer->GetModelAnimUserDims(m_hObject, &vDims, g_pLTServer->GetModelAnimation(m_hObject));

		LTVector vNewDims;
		vNewDims.x = vDims.x * m_vScale.x;
		vNewDims.y = vDims.y * m_vScale.y;
		vNewDims.z = vDims.z * m_vScale.z;
		g_pLTServer->SetObjectDims(m_hObject, &vNewDims);
	}

	if (m_bMoveToFloor)
	{
		MoveObjectToFloor(m_hObject);
	}

	g_pLTServer->Common()->GetObjectFlags(m_hObject, OFT_Flags2, dwFlags);
	if (dwFlags & 0x1000)
	{
		SetNextUpdate(0.01f);
	}
	else
	{
		SetNextUpdate(0.0f);
	}

	memset(m_nGroupHits, 0, sizeof(m_nGroupHits));
	m_bBroken = LTFALSE;

	for (int i = 0; i < (m_pPropType->pPieces ? m_pPropType->pPieces->nNumPieces : 0); i++)
	{
		if (m_pPropType->pPieces->pPieces[i].nReplace)
		{
			char szName[100];
			strcpy(szName, m_pPropType->pPieces->pPieces[i].szName);
			strcat(szName, "_dmg");

			HMODELPIECE hPiece;
			g_pLTServer->GetModelLT()->GetPiece(m_hObject, szName, hPiece);
			g_pLTServer->GetModelLT()->SetPieceHideStatus(m_hObject, hPiece, LTTRUE);
		}
	}
}

// "ANIM name" plays an animation once, "ANIMLOOP name" loops it.
void CProp::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	char* pCommand = (char*)szMsg;
	LTBOOL bMore;

	do
	{
		int nArgs;
		bMore = g_pLTServer->Parse(pCommand, &s_pCommandPos, s_tokenSpace, s_pTokens, &nArgs);

		if (_stricmp(s_pTokens[0], "ANIM") == 0)
		{
			g_pLTServer->SetModelLooping(m_hObject, LTFALSE);
			g_pLTServer->SetModelAnimation(m_hObject, g_pLTServer->GetAnimIndex(m_hObject, s_pTokens[1]));
		}
		else if (_stricmp(s_pTokens[0], "ANIMLOOP") == 0)
		{
			g_pLTServer->SetModelLooping(m_hObject, LTTRUE);
			g_pLTServer->SetModelAnimation(m_hObject, g_pLTServer->GetAnimIndex(m_hObject, s_pTokens[1]));
		}

		pCommand = s_pCommandPos;
	}
	while (bMore);

	GameBase::TriggerMsg(hSender, szMsg);
}

void CProp::HandleTouch(HOBJECT hObj)
{
	if (!hObj || !m_hstrTouchSound) return;

	if (m_hTouchSnd)
	{
		LTBOOL bIsDone;
		if (g_pLTServer->IsSoundDone(m_hTouchSnd, &bIsDone) != LT_OK || bIsDone)
		{
			g_pLTServer->KillSound(m_hTouchSnd);
			m_hTouchSnd = LTNULL;
		}
	}

	if (m_hstrTouchSound && !m_hTouchSnd)
	{
		char* pSound = g_pLTServer->GetStringData(m_hstrTouchSound);
		if (pSound)
		{
			LTVector vPos;
			g_pLTServer->GetObjectPos(m_hObject, &vPos);
			m_hTouchSnd = g_pServerSoundMgr->PlaySoundFromPos(vPos, pSound, m_fTouchSoundRadius,
				SOUNDPRIORITY_MISC_LOW, 0x20);
		}
	}
}

void CProp::CacheFiles()
{
	if (m_hstrTouchSound)
	{
		char* pFile = g_pLTServer->GetStringData(m_hstrTouchSound);
		if (pFile && pFile[0])
		{
			g_pLTServer->CacheFile(FT_SOUND, pFile);
		}
	}
}

// One raw block, then the touch sound, the type id, and the piece and group
// hit counts as words.
void CProp::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);

	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_b1e8 + 1, (uint8*)(&m_dw260) - (uint8*)(&m_b1e8 + 1));
	hWrite->WriteHString(m_hstrTouchSound);
	hWrite->WriteWord((uint16)m_pPropType->nId);

	int nPieces = m_pPropType->pPieces ? m_pPropType->pPieces->nNumPieces : 0;
	hWrite->WriteWord(nPieces);
	int nGroups = m_pPropType->pGroups ? m_pPropType->pGroups->nNumGroups : 0;
	hWrite->WriteWord(nGroups);

	int i;
	for (i = 0; i < nPieces; i++)
	{
		hWrite->WriteWord((uint16)m_nPieceHits[i]);
	}

	for (i = 0; i < nGroups; i++)
	{
		hWrite->WriteWord((uint16)m_nGroupHits[i]);
	}
}

void CProp::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);

	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_b1e8 + 1, (uint8*)(&m_dw260) - (uint8*)(&m_b1e8 + 1));
	hRead->ReadHStringFL(m_hstrTouchSound);

	uint16 nId;
	hRead->ReadWordFL(nId);
	uint16 nPieces;
	hRead->ReadWordFL(nPieces);
	uint16 nGroups;
	hRead->ReadWordFL(nGroups);

	int i;
	for (i = 0; i < nPieces; i++)
	{
		uint16 nValue;
		hRead->ReadWordFL(nValue);
		m_nPieceHits[i] = nValue;
	}

	for (i = 0; i < nGroups; i++)
	{
		uint16 nValue;
		hRead->ReadWordFL(nValue);
		m_nGroupHits[i] = nValue;
	}

	m_pPropType = g_pPropTypeMgr->GetPropType((uint32)nId);
}

// ----------------------------------------------------------------------- //
