// Die Hard's spotlight effect, which NOLF does not have: a light that a model carries.
// It spins the model's Bone02 and Bone04, aims Bone08 by yaw and pitch, casts a ray from Bone08 and puts a dynamic light where the ray lands, dimmer and wider with distance.
// The server drives it with SPOT ON, SPOT OFF, SPOT IDLE, SPOT TRACK, SPOT TRACK FAST, SPOT PAN and REMOVE, and only the track modes move the light.

// NOLF's CSurfaceMgr and its global are renamed while NOLF's headers are read, so Die Hard's class can carry the name
#include "dhfx.h"
#include "stdafx.h"
#include "ltcodes.h"
#include "SpotLightFX_dh.h"
#undef CSurfaceMgr
#undef g_pSurfaceMgr

extern ILTClient* g_pLTClient;

// In ShellGlue.cpp and CommonUtilities_dh.cpp
HOBJECT	DieHard_GetPlayerObject();
void	DieHard_SendLightLanded(LTVector* pVec);		// tells the server where the light landed
float	DieHard_VectorYaw(LTVector* pForward);		// a yaw
float	DieHard_VectorPitch(LTVector* pForward);		// a pitch
float	DieHard_AngleDiff(float fFrom, float fTo);	// the difference of two angles, wrapped

// The surface manager's lookup, where Die Hard's GetSurface takes an int
class CSurfaceMgr; extern CSurfaceMgr* g_pSurfaceMgr;


CDHSpotLightFX::CDHSpotLightFX() : CSpecialFX()
{
}

CDHSpotLightFX::~CDHSpotLightFX()
{
	if (m_hLight)
	{
		g_pLTClient->RemoveObject(m_hLight);
		m_hLight = LTNULL;
	}
}

LTBOOL CDHSpotLightFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
	CSpecialFX::Init(hServObj, hMessage);

	// LT2.5's callback shape on Jupiter's
	g_pLTClient->ModelNodeControl(GetServerObj(), DH_NodeControlThunk<&CDHSpotLightFX::NodeControlFn>, this);

	m_fSpin		= 0.0f;
	m_hBone02	= 0;
	m_hBone04	= 0;

	HMODELNODE hNode = INVALID_MODEL_NODE;
	int nCount = 0;
	while (g_pLTClient->GetNextModelNode(GetServerObj(), hNode, &hNode) == LT_OK)
	{
		if (nCount++ > 1000) break;

		char szName[64] = "";
		g_pLTClient->GetModelNodeName(GetServerObj(), hNode, szName, 64);

		if (_stricmp(szName, "Bone02") == 0)
		{
			m_hBone02 = hNode;
		}
		else if (_stricmp(szName, "Bone04") == 0)
		{
			m_hBone04 = hNode;
		}
		else if (_stricmp(szName, "Bone08") == 0)
		{
			m_hBone08 = hNode;
		}
	}

	return LTTRUE;
}

// The axes the bones turn about, of which the x axis is not read
LTVector g_vDHSpotRight(1.0f, 0.0f, 0.0f);
LTVector g_vDHSpotUp(0.0f, 1.0f, 0.0f);
LTVector g_vDHSpotForward(0.0f, 0.0f, 1.0f);

// The ray ignores the spotlight, the local client object, the player and the
// listed surface types and user-flag bits; it stops on the main world and on any
// surface that cannot be seen through.
static bool SpotLightFilterFn(HOBJECT hObj, void* pUserData)
{
	HOBJECT* hList = (HOBJECT*)pUserData;

	int nCount = 0;
	while (hList && *hList)
	{
		if (nCount++ > 1000) break;
		if (hObj == *hList) return LTFALSE;
		hList++;
	}

	if (IsMainWorld(hObj)) return LTTRUE;

	uint32 dwUserFlags;
	g_pLTClient->GetObjectUserFlags(hObj, &dwUserFlags);

	int eType = dwUserFlags & 0xff;
	if (eType == 1 || eType == 3 || eType == 4) return LTFALSE;

	uint32 dwBits = dwUserFlags & 0xff00;
	if (dwBits == 0x200 || dwBits == 0x400 || dwBits == 0x700) return LTFALSE;

	SURFACE* pSurf = g_pSurfaceMgr->GetSurface(eType);
	if (!pSurf) return LTTRUE;

	return !pSurf->bCanSeeThrough;
}

LTBOOL CDHSpotLightFX::CastLight(LTVector vPos, LTVector vDir, LTFLOAT fFrameTime, LTBOOL bUnused)
{
	IntersectQuery iQuery;
	IntersectInfo iInfo;

	iQuery.m_Flags		= INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;
	iQuery.m_FilterFn	= SpotLightFilterFn;

	HOBJECT hFilterList[] = { GetServerObj(), g_pLTClient->GetClientObject(), DieHard_GetPlayerObject(), LTNULL };

	iQuery.m_pUserData	= hFilterList;
	iQuery.m_From		= vPos;
	VEC_ADDSCALED(iQuery.m_To, vPos, vDir, 2000.0f);

	if (!g_pLTClient->IntersectSegment(&iQuery, &iInfo)) return LTFALSE;

	m_vLightPos = iInfo.m_Point;
	DieHard_SendLightLanded(&m_vLightPos);

	return LTTRUE;
}

// A global, not a constant
LTFLOAT g_fDHSpotSpinRate = 0.01f;

LTBOOL CDHSpotLightFX::Update()
{
	if (m_bWantRemove) return LTFALSE;

	// LT2.5's callback shape on Jupiter's
	g_pLTClient->ModelNodeControl(GetServerObj(), DH_NodeControlThunk<&CDHSpotLightFX::NodeControlFn>, this);

	LTFLOAT fTime		= g_pLTClient->GetTime();
	LTFLOAT fFrameTime	= g_pLTClient->GetFrameTime();
	if (fFrameTime > 0.05f) fFrameTime = 0.05f;

	LTFLOAT fSpin = g_fDHSpotSpinRate * fFrameTime + m_fSpin + 0.98f;
	m_fSpin = fSpin;
	m_mBone02.SetupRot(g_vDHSpotUp, fSpin);
	m_mBone04.SetupRot(g_vDHSpotForward, fSpin);

	if (m_bOn)
	{
		HMODELNODE hNode;
		g_pLTClient->GetModelLT()->GetNode(GetServerObj(), "Bone08", hNode);

		LTransform tf;
		g_pLTClient->GetModelLT()->GetNodeTransform(GetServerObj(), hNode, tf, LTTRUE);

		LTVector vU, vR, vF;
		g_pLTClient->GetRotationVectors(&tf.m_Rot, &vU, &vR, &vF);

		LTVector vPos = tf.m_Pos;
		LTVector vDown = -vU;
		CastLight(vPos, vDown, fFrameTime, LTFALSE);

		g_pLTClient->SetObjectPos(m_hLight, &m_vLightPos);

		LTFLOAT fDist = vPos.Dist(m_vLightPos);
		LTFLOAT fScale = (fDist - 500.0f) * 0.0005f;
		if (fScale < 0.0f) fScale = 0.0f;
		if (fScale > 1.0f) fScale = 1.0f;
		fScale = 1.0f - fScale;

		g_pLTClient->SetLightColor(m_hLight, fScale * m_vColor.x, fScale * m_vColor.y, fScale * m_vColor.z);
		g_pLTClient->SetLightRadius(m_hLight, m_fRadius * (fDist * 0.0025f));

		LTRotation rRot;
		g_pLTClient->GetObjectRotation(GetServerObj(), &rRot);
		g_pLTClient->GetRotationVectors(&rRot, &vU, &vR, &vF);

		LTVector vForward = vF;
		LTVector vFlat = vF;
		vFlat.y = 0.0f;
		vFlat.Normalize();

		switch (m_nMode)
		{
			case SPOT_TRACK:
			case SPOT_TRACK_FAST:
			{
				LTFLOAT fInterval = (m_nMode == SPOT_TRACK_FAST) ? 0.01f : 3.0f;
				if (fTime - m_fLastAimTime > fInterval)
				{
					if (m_fYawRate == 0.0f || m_nMode == SPOT_TRACK_FAST)
					{
						LTVector vTarget;
						g_pLTClient->GetObjectPos(m_hTarget, &vTarget);

						LTVector vDir = vTarget - vPos;
						vDir.y = 0.0f;
						vDir.Normalize();

						LTFLOAT fTargetYaw	= DieHard_VectorYaw(&vDir);
						LTFLOAT fCurYaw		= DieHard_VectorYaw(&vFlat);
						m_fYawTarget = DieHard_AngleDiff(fCurYaw, fTargetYaw);

						LTFLOAT fDiff = DieHard_AngleDiff(m_fYaw, m_fYawTarget);
						if (fDiff > 0.0f)
						{
							m_fYawRate = 2.5f;
						}
						else if (fDiff < 0.0f)
						{
							m_fYawRate = -2.5f;
						}
						else
						{
							m_fYawRate = 0.0f;
						}
					}

					if (m_fPitchRate == 0.0f || m_nMode == SPOT_TRACK_FAST)
					{
						LTVector vTarget;
						g_pLTClient->GetObjectPos(m_hTarget, &vTarget);

						LTVector vDir = vTarget - vPos;
						vDir.Normalize();

						LTFLOAT fTargetPitch	= DieHard_VectorPitch(&vDir) + MATH_HALFPI;
						LTFLOAT fCurPitch		= DieHard_VectorPitch(&vForward);
						m_fPitchTarget = DieHard_AngleDiff(fCurPitch, fTargetPitch);

						LTFLOAT fDiff = DieHard_AngleDiff(m_fPitch, m_fPitchTarget);
						if (fDiff > 0.0f)
						{
							m_fPitchRate = 2.5f;
						}
						else if (fDiff < 0.0f)
						{
							m_fPitchRate = -2.5f;
						}
						else
						{
							m_fPitchRate = 0.0f;
						}
					}

					m_fLastAimTime = fTime;
				}

				if (m_fYawRate != 0.0f)
				{
					m_fYaw += fFrameTime * m_fYawRate;
					if ((DieHard_AngleDiff(m_fYaw, m_fYawTarget) > 0.0f) != (m_fYawRate > 0.0f))
					{
						m_fYaw		= m_fYawTarget;
						m_fYawRate	= 0.0f;
					}
				}

				if (m_fPitchRate != 0.0f)
				{
					m_fPitch += fFrameTime * m_fPitchRate;
					if ((DieHard_AngleDiff(m_fPitch, m_fPitchTarget) > 0.0f) != (m_fPitchRate > 0.0f))
					{
						m_fPitch		= m_fPitchTarget;
						m_fPitchRate	= 0.0f;
					}
				}
			}
			break;
		}

		g_pLTClient->SetupEuler(&rRot, m_fPitch, m_fYaw, 0.0f);
		g_pLTClient->GetMathLT()->SetupRotationMatrix(m_mBone08, rRot);
	}

	return LTTRUE;
}

void CDHSpotLightFX::NodeControlFn(HOBJECT hObj, HMODELNODE hNode, LTMatrix *pGlobalMat, void *pUserData)
{
	((CDHSpotLightFX*)pUserData)->NodeControl(hNode, pGlobalMat);
}

void CDHSpotLightFX::NodeControl(HMODELNODE hNode, LTMatrix *pGlobalMat)
{
	LTMatrix mTemp;
	if (hNode == m_hBone02)
	{
		MatMul(&mTemp, pGlobalMat, &m_mBone02);
		*pGlobalMat = mTemp;
	}
	else if (hNode == m_hBone04)
	{
		MatMul(&mTemp, pGlobalMat, &m_mBone04);
		*pGlobalMat = mTemp;
	}
	else if (hNode == m_hBone08)
	{
		MatMul(&mTemp, pGlobalMat, &m_mBone08);
		*pGlobalMat = mTemp;
	}
}

// CSpecialFX::WantRemove is called directly, not through the vtable
LTBOOL CDHSpotLightFX::OnServerMessage(HMESSAGEREAD hMessage)
{
	if (!CSpecialFX::OnServerMessage(hMessage)) return LTFALSE;

	HSTRING hStr = m_pClientDE->ReadFromMessageHString(hMessage);
	char* pMsg = m_pClientDE->GetStringData(hStr);

	ConParse parse;
	parse.Init(pMsg);
	g_pLTClient->Common()->Parse(&parse);

	if (!pMsg) return LTFALSE;

	if (strcmp(pMsg, "ON") == 0 || strcmp(pMsg, "OFF") == 0)
	{
		// The light's own messages; the spotlight answers its "SPOT" ones.
	}
	else if (strcmp(pMsg, "SPOT ON") == 0)
	{
		SetOn(LTTRUE);
	}
	else if (strcmp(pMsg, "SPOT OFF") == 0)
	{
		SetOn(LTFALSE);
		return LTTRUE;
	}
	else if (strcmp(pMsg, "SPOT IDLE") == 0)
	{
		m_nMode			= SPOT_IDLE;
		m_fModeTime		= g_pLTClient->GetTime();
		m_fLastAimTime	= -1.0e11f;
	}
	else if (strcmp(pMsg, "SPOT TRACK") == 0)
	{
		m_nMode			= SPOT_TRACK;
		m_hTarget		= m_pClientDE->ReadFromMessageObject(hMessage);
		m_fModeTime		= g_pLTClient->GetTime();
		m_fLastAimTime	= -1.0e11f;
	}
	else if (strcmp(pMsg, "SPOT PAN LEFT RIGHT") == 0)
	{
		m_nMode			= SPOT_PAN_LEFT_RIGHT;
		m_fModeTime		= g_pLTClient->GetTime();
		m_fLastAimTime	= -1.0e11f;
	}
	else if (strcmp(pMsg, "SPOT PAN UP DOWN") == 0)
	{
		m_nMode			= SPOT_PAN_UP_DOWN;
		m_fModeTime		= g_pLTClient->GetTime();
		m_fLastAimTime	= -1.0e11f;
	}
	else if (strcmp(pMsg, "SPOT PAN RANDOM") == 0)
	{
		m_nMode			= SPOT_PAN_RANDOM;
		m_fModeTime		= g_pLTClient->GetTime();
		m_fLastAimTime	= -1.0e11f;
	}
	else if (strcmp(pMsg, "SPOT TRACK FAST") == 0)
	{
		m_nMode			= SPOT_TRACK_FAST;
		m_hTarget		= m_pClientDE->ReadFromMessageObject(hMessage);
		m_fModeTime		= g_pLTClient->GetTime();
		m_fLastAimTime	= -1.0e11f;
		return LTTRUE;
	}
	else if (strcmp(pMsg, "REMOVE") == 0)
	{
		SetOn(LTFALSE);
		CSpecialFX::WantRemove(LTTRUE);
	}

	return LTTRUE;
}

void CDHSpotLightFX::SetOn(LTBOOL bOn)
{
	LTBOOL bWasOn = m_bOn;
	m_bOn = bOn;

	if (bWasOn)
	{
		if (!bOn && m_hLight)
		{
			g_pLTClient->RemoveObject(m_hLight);
			m_hLight = LTNULL;
		}
	}
	else if (bOn)
	{
		ObjectCreateStruct createStruct;
		INIT_OBJECTCREATESTRUCT(createStruct);

		createStruct.m_ObjectType	= OT_LIGHT;
		createStruct.m_Flags		= FLAG_VISIBLE;
		createStruct.m_Pos.Init();

		m_hLight = m_pClientDE->CreateObject(&createStruct);
		if (m_hLight)
		{
			m_vColor.Init(1.0f, 1.0f, 0.75f);
			m_fRadius = 100.0f;

			m_pClientDE->SetLightColor(m_hLight, m_vColor.x, m_vColor.y, m_vColor.z);
			m_pClientDE->SetLightRadius(m_hLight, 0.0f);
		}

		m_nMode			= SPOT_IDLE;
		m_hTarget		= LTNULL;
		m_fYaw			= 0.0f;
		m_fPitch		= 0.5235988f;	// pi / 6
		m_fDieHard154	= 300.0f;
		m_fPitchRate	= 0.0f;
		m_fYawRate		= 0.0f;
		m_fDieHard158	= 0.0f;
	}
}

LTBOOL CDHSpotLightFX::CreateObject(ILTClient* pClientDE)
{
	CSpecialFX::CreateObject(pClientDE);

	m_bOn = LTFALSE;
	SetOn(LTTRUE);

	return LTTRUE;
}
