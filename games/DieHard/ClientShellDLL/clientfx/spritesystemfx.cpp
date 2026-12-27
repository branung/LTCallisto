// CSpriteSystem, the particle effect.
// Init reads the properties, takes the animation from a sprite object that is never shown and precomputes
// the emissions. Update emits, moves and expires the sprites and draws each as two triangles through ILTDrawPrim.
// The detail level scales the emission interval twice and the sprites per emission once, as retail does.

#include "spritesystemfx.h"
#include "spritefx.h"		// g_vFxRandomDir, g_fFxRandom (FX_NUM_RANDOM)
#include "clientfx.h"
#include "iltspritecontrol.h"

// Jupiter's ILTClient has both interfaces the sprites draw through behind accessors

#define SS_TEXINTERFACE(pClient)	(pClient)->GetTexInterface()
#define SS_DRAWPRIM(pClient)		(pClient)->GetDrawPrim()
#define SS_SPRITECONTROL			ILTSpriteControl


// The "SSDraw" console variable's two flags. Draw is set each Update and cleared by SSDraw 2.
// The other is set by 0, cleared by 1 and read by nothing.
static bool			s_bSSDraw;
static bool			s_bSSDrawZero;

// One vertex of the buffer, as polytrailfx.cpp's SetupVert
inline void SetupSpriteVert(LT_POLYGT3 *pPoly, int nIndex, float x, float y, float z, uint8 r, uint8 g, uint8 b, uint8 a, float u, float v)
{
	pPoly->verts[nIndex].x = x;
	pPoly->verts[nIndex].y = y;
	pPoly->verts[nIndex].z = z;
	pPoly->verts[nIndex].rgba.r = r;
	pPoly->verts[nIndex].rgba.g = g;
	pPoly->verts[nIndex].rgba.b = b;
	pPoly->verts[nIndex].rgba.a = a;
	pPoly->verts[nIndex].u = u;
	pPoly->verts[nIndex].v = v;
}

static void CalcSpriteColour(CLinkList<FX_COLOURKEY> *pKeys, float tmStart, float tmCur, float tmLifespan, float *pRed, float *pGreen, float *pBlue, float *pAlpha);

//------------------------------------------------------------------
//
//   FUNCTION : CSpriteSystem()
//
//   PURPOSE  : Standard constuctor
//
//------------------------------------------------------------------

CSpriteSystem::CSpriteSystem()
{
	m_nSpritesPerEmission	= 1;
	m_tmLastEmission		= -1.0e9f;
	m_fEmissionInterval		= 1.0f;
	m_fSpriteLifespan		= 1.0f;
	m_nEmissionType			= SS_POINT;
	m_fRadius				= 100.0f;
	m_vPlaneDir.x			= 0.0f;
	m_vPlaneDir.y			= 1.0f;
	m_vPlaneDir.z			= 0.0f;
	m_fVelocity				= 10.0f;
	m_vWindDir.x			= 0.0f;
	m_vWindDir.y			= -1.0f;
	m_vWindDir.z			= 0.0f;
	m_fWindAmount			= 1.0f;
	m_vRotation.Init(0.0f, 0.0f, 0.0f);
	m_fStretchU				= 1.0f;
	m_fStretchV				= 1.0f;
	m_pEmissions			= NULL;
	m_nAlphaType			= SS_ALPHA_NORM;
	m_pTexArray				= NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : ~CSpriteSystem
//
//   PURPOSE  : Destructor
//
//------------------------------------------------------------------

CSpriteSystem::~CSpriteSystem()
{
	if (m_hObject) m_pClientDE->DeleteObject(m_hObject);
	m_hObject = NULL;

	if (m_hSprite) m_pClientDE->DeleteObject(m_hSprite);
	m_hSprite = NULL;

	if (m_pEmissions) delete m_pEmissions;
	if (m_pTexArray) delete [] m_pTexArray;
}

//------------------------------------------------------------------
//
//   FUNCTION : Init()
//
//   PURPOSE  : Initialises class CSpriteSystem
//
//------------------------------------------------------------------

bool CSpriteSystem::Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps)
{
	// Perform base class initialisation

	if (!CBaseFX::Init(pClientDE, pData, pProps)) return false;

	// DIEHARD: the base data's position, after the base's rotation block and before the property loop
	m_vLastPos = pData->m_vPos;

	CLinkListNode<FX_PROP> *pNode = pProps->GetHead();

	while (pNode)
	{
		if (!stricmp(pNode->m_Data.m_sName, "Sprite"))
		{
			char sTmp[256];
			strcpy(sTmp, pNode->m_Data.m_data.m_sVal);
			strtok(sTmp, "|");
			char *sExt = strtok(NULL, "|");
			if (sExt) strcpy(m_sSpriteName, sExt);
		}

		if (!stricmp(pNode->m_Data.m_sName, "SpritesPerEmission"))
		{
			m_nBaseSpritesPerEmission = m_nSpritesPerEmission = pNode->m_Data.m_data.m_nVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "EmissionInterval"))
		{
			m_fEmissionInterval = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "SpriteLifespan"))
		{
			m_fSpriteLifespan = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "Radius"))
		{
			m_fRadius = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "StretchU"))
		{
			m_fStretchU = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "StretchV"))
		{
			m_fStretchV = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "EmissionType"))
		{
			char sTmp[256];
			strcpy(sTmp, pNode->m_Data.m_data.m_sVal);
			m_nEmissionType = atoi(strtok(sTmp, ","));
		}
		else if (!stricmp(pNode->m_Data.m_sName, "AType"))
		{
			char sTmp[256];
			strcpy(sTmp, pNode->m_Data.m_data.m_sVal);
			m_nAlphaType = atoi(strtok(sTmp, ","));
		}
		else if (!stricmp(pNode->m_Data.m_sName, "Velocity"))
		{
			m_fVelocity = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "WindDir"))
		{
			m_vWindDir.x = pNode->m_Data.m_data.m_fVec[0];
			m_vWindDir.y = pNode->m_Data.m_data.m_fVec[1];
			m_vWindDir.z = pNode->m_Data.m_data.m_fVec[2];

			if (m_hParent)
			{
				// Into the parent's frame

				LTRotation rRot;
				m_pClientDE->GetObjectRotation(m_hParent, &rRot);

				LTVector vR, vU, vF;
				m_pClientDE->GetRotationVectors(&rRot, &vU, &vR, &vF);

				LTMatrix mMat;
				Mat_SetBasisVectors(&mMat, &vR, &vU, &vF);
				LTVector vTmp = m_vWindDir;
				mMat.Apply(vTmp, m_vWindDir);
			}
		}
		else if (!stricmp(pNode->m_Data.m_sName, "WindAmount"))
		{
			m_fWindAmount = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "PlaneDir"))
		{
			m_vPlaneDir.x = pNode->m_Data.m_data.m_fVec[0];
			m_vPlaneDir.y = pNode->m_Data.m_data.m_fVec[1];
			m_vPlaneDir.z = pNode->m_Data.m_data.m_fVec[2];

			if (m_bUseTargetData)
			{
				m_vPlaneDir = m_vTargetNorm;
			}

			if (m_hParent)
			{
				// Into the parent's frame

				LTRotation rRot;
				m_pClientDE->GetObjectRotation(m_hParent, &rRot);

				LTVector vR, vU, vF;
				m_pClientDE->GetRotationVectors(&rRot, &vU, &vR, &vF);

				LTMatrix mMat;
				Mat_SetBasisVectors(&mMat, &vR, &vU, &vF);
				LTVector vTmp = m_vPlaneDir;
				mMat.Apply(vTmp, m_vPlaneDir);
			}

			// The two vectors spanning the plane. The plane direction is not normalized.

			float fRefX = 0.0f;
			float fRefY = 1.0f;

			LTVector vAbs(fabs(m_vPlaneDir.x), fabs(m_vPlaneDir.y), fabs(m_vPlaneDir.z));

			if ((vAbs.x == 0.0f) && (vAbs.y == 1.0f) && (vAbs.z == 0.0f))
			{
				fRefX = -1.0f;
				fRefY = 0.0f;
			}

			LTVector vRef(fRefX, fRefY, 0.0f);

			m_vPerp2 = vRef.Cross(m_vPlaneDir);
			m_vPerp1 = m_vPerp2.Cross(m_vPlaneDir);
		}

		pNode = pNode->m_pNext;
	}

	if ((m_vRotAdd.x == 0.0f) && (m_vRotAdd.y == 0.0f) && (m_vRotAdd.z == 0.0f))
	{
		m_bUseRotation = false;
	}
	else
	{
		m_bUseRotation = true;
	}

	// Enough sprites for one lifespan of emissions, plus one emission

	uint32 nNumSprites = (uint32)(((1.0f / m_fEmissionInterval) * (float)(int)m_nSpritesPerEmission) * m_fSpriteLifespan) + m_nSpritesPerEmission;

	m_collSprites.Attach(new SS_SPRITE[nNumSprites], nNumSprites);

	// The sprite object: only its frames are used

	ObjectCreateStruct ocs;
	INIT_OBJECTCREATESTRUCT(ocs);

	ocs.m_ObjectType	= OT_SPRITE;
	ocs.m_Flags			= 0;
	ocs.m_Pos			= m_vPos;
	ocs.m_Scale.x		= 1.0f;
	ocs.m_Scale.y		= 1.0f;
	ocs.m_Scale.z		= 1.0f;
	strcpy(ocs.m_Filename, m_sSpriteName);

	m_hSprite = m_pClientDE->CreateObject(&ocs);

	if (!m_hSprite)
	{
		HCONSOLEVAR hVar = m_pClientDE->GetConsoleVar("fxdebug");

		if (hVar && (m_pClientDE->GetVarValueFloat(hVar) != 0.0f))
		{
			m_pClientDE->CPrint("SpriteSystemFX : Invalid sprite [%s]", ocs.m_Filename);
		}

		return false;
	}

	ILTSpriteControl *pControl;
	m_pClientDE->GetSpriteControl(m_hSprite, pControl);

	if (pControl)
	{
		uint32 nLength;
		((SS_SPRITECONTROL*)pControl)->GetAnimLength(nLength, 0);
		m_fSpriteLen = (float)nLength * 0.001f;

		pControl->GetNumFrames(0, m_nSpriteFrames);

		if (m_nSpriteFrames)
		{
			m_pTexArray = new PTTEXTURE[m_nSpriteFrames];

			for (uint32 i = 0; i < m_nSpriteFrames; i ++)
			{
				((SS_SPRITECONTROL*)pControl)->GetFrameTextureHandle(m_pTexArray[i], 0, i);
			}
		}
	}

	// Precompute the emissions

	m_pEmissions = (SS_EMISSION*)operator new(sizeof(SS_EMISSION) * SS_NUM_EMISSIONS);

	for (int i = 0; i < SS_NUM_EMISSIONS; i ++)
	{
		SS_EMISSION emission;

		switch (m_nEmissionType)
		{
			case SS_POINT :
			{
				emission.m_vPos.x = 0.0f;
				emission.m_vPos.y = 0.0f;
				emission.m_vPos.z = 0.0f;

				emission.m_vVel.x = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)] * m_fVelocity;
				emission.m_vVel.y = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)] * m_fVelocity;
				emission.m_vVel.z = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)] * m_fVelocity;
			}
			break;

			case SS_PLANE :
			case SS_CIRCLE :
			{
				float fA = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)] * m_fRadius;
				float fB = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)] * m_fRadius;

				emission.m_vPos = (m_vPerp1 * fB) + (m_vPerp2 * fA);
				emission.m_vVel = m_vPlaneDir * m_fVelocity;
			}
			break;

			case SS_SPHERE :
			{
				int nRand = rand() % (FX_NUM_RANDOM - 1);

				// DIEHARD: % 0x1fff here, & 0x1fff elsewhere
				float fRadius = m_fRadius;

				emission.m_vPos = LTVector(fRadius * g_vFxRandomDir[nRand].x, fRadius * g_vFxRandomDir[nRand].y, fRadius * g_vFxRandomDir[nRand].z);
				emission.m_vVel = emission.m_vPos;
				emission.m_vVel.Norm();
				emission.m_vVel *= m_fVelocity;
			}
			break;

			case SS_PLANEOUT :
			{
				float fA = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)] * m_fRadius;
				float fB = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)] * m_fRadius;

				// On the circle of the radius, moving outwards

				emission.m_vPos = (m_vPerp1 * fB) + (m_vPerp2 * fA);
				emission.m_vPos.Norm(m_fRadius);
				emission.m_vVel = emission.m_vPos;
				emission.m_vVel.Norm();
				emission.m_vVel *= m_fVelocity;
			}
			break;

			case SS_CONE :
			{
				float fA = g_fFxRandom[rand() % (FX_NUM_RANDOM - 1)] * m_fRadius;
				float fB = g_fFxRandom[rand() % (FX_NUM_RANDOM - 1)] * m_fRadius;

				emission.m_vPos.x = 0.0f;
				emission.m_vPos.y = 0.0f;
				emission.m_vPos.z = 0.0f;

				emission.m_vVel = (m_vPerp1 * fB) + (m_vPerp2 * fA);
				emission.m_vVel += m_vPlaneDir * 100.0f;
				emission.m_vVel.Norm();
				emission.m_vVel *= m_fVelocity;
			}
			break;
		}

		m_pEmissions[i] = emission;
	}

	// The sprites take their color and scale from the keys themselves

	m_bUpdateColour = false;
	m_bUpdateScale  = false;

	m_vWindDir = m_vWindDir * m_fWindAmount;

	if ((m_fEmissionInterval != 0.0f) && (g_fDetail != 0.0f))
	{
		m_fEmissionInterval *= 1.0f / g_fDetail;
	}

	// Success !!

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : Term()
//
//   PURPOSE  : Terminates class CSpriteSystem, and deletes it: the
//              shell's manager calls Term and nothing else
//
//------------------------------------------------------------------

void CSpriteSystem::Term()
{
	if (m_hObject)
	{
		m_pClientDE->DeleteObject(m_hObject);
		m_hObject = NULL;
	}

	if (m_hSprite)
	{
		m_pClientDE->DeleteObject(m_hSprite);
		m_hSprite = NULL;
	}

	delete m_pEmissions;
	m_pEmissions = NULL;

	if (m_pTexArray) delete [] m_pTexArray;
	m_pTexArray = NULL;

	delete this;
}

//------------------------------------------------------------------
//
//   FUNCTION : Update()
//
//   PURPOSE  : Updates class CSpriteSystem: emits, moves, expires
//              and draws the sprites
//
//------------------------------------------------------------------

bool CSpriteSystem::Update(float tmCur)
{
	if (!m_hSprite) return true;

	s_bSSDraw = true;

	HCONSOLEVAR hVar = m_pClientDE->GetConsoleVar("SSDraw");

	if (hVar)
	{
		float fVal = m_pClientDE->GetVarValueFloat(hVar);

		if (fVal == 0.0f)
		{
			s_bSSDrawZero = true;
		}
		else if (fVal == 1.0f)
		{
			s_bSSDrawZero = false;
		}
		else if (fVal == 2.0f)
		{
			s_bSSDraw = false;
		}
	}

	// The camera's view transform

	LTVector vCamPos;
	LTRotation rCamRot;
	m_pClientDE->GetObjectPos(m_hCamera, &vCamPos);
	m_pClientDE->GetObjectRotation(m_hCamera, &rCamRot);

	LTVector vCamU, vCamR, vCamF;
	m_pClientDE->GetRotationVectors(&rCamRot, &vCamU, &vCamR, &vCamF);

	vCamU.Norm();
	vCamR.Norm();
	vCamF.Norm();

	vCamPos.y = -vCamPos.y;
	vCamPos.x = -vCamPos.x;
	vCamPos.z = -vCamPos.z;

	LTMatrix mTrans, mRot, mView;

	Mat_SetBasisVectors(&mRot, &vCamR, &vCamU, &vCamF);
	MatTranspose3x3(&mRot);

	Mat_Identity(&mTrans);
	mTrans.m[0][3] = vCamPos.x;
	mTrans.m[1][3] = vCamPos.y;
	mTrans.m[2][3] = vCamPos.z;

	MatMul(&mView, &mRot, &mTrans);

	g_nTris = 0;

	if (m_dwState == FS_INACTIVE)
	{
		m_vLastPos = m_vPos + m_vMotionOffset + m_vRandOffset;
	}

	// Base class update first

	if (!CBaseFX::Update(tmCur)) return false;

	float fInterval = m_fEmissionInterval;
	if (g_fDetail != 0.0f) fInterval *= 1.0f / g_fDetail;

	if ((m_dwState != FS_SHUTDOWN) && (tmCur - m_tmLastEmission > fInterval))
	{
		// Emit along the emitter's motion since the last emission

		LTVector vCur = m_vPos + m_vMotionOffset + m_vRandOffset;
		LTVector vStep;

		m_bInterpolate = true;

		if (m_nSpritesPerEmission)
		{
			LTVector vDelta; vDelta = (m_vPos + m_vMotionOffset + m_vRandOffset) - m_vLastPos;
			float fInv = 1.0f / (float)m_nSpritesPerEmission;
			vStep = LTVector(vDelta.x * fInv, vDelta.y * fInv, vDelta.z * fInv);
		}

		int nEmit = (int)((float)m_nSpritesPerEmission * g_fDetail);
		if (!nEmit && (m_nSpritesPerEmission >= 1)) nEmit = 1;

		for (int i = nEmit; i > 0; i --)
		{
			SS_EMISSION *pEmission = &m_pEmissions[rand() & (SS_NUM_EMISSIONS - 1)];

			SS_SPRITE *pSprite = m_collSprites.Add();

			if (pSprite)
			{
				pSprite->m_tmStart = tmCur;
				pSprite->m_vVel    = pEmission->m_vVel;
				pSprite->m_vPos    = LTVector(vCur.x + pEmission->m_vPos.x, vCur.y + pEmission->m_vPos.y, vCur.z + pEmission->m_vPos.z);
			}

			if (m_bInterpolate)
			{
				vCur.x += vStep.x;
				vCur.y += vStep.y;
				vCur.z += vStep.z;
			}
		}

		m_tmLastEmission = tmCur;
		m_vLastPos		 = m_vPos + m_vMotionOffset + m_vRandOffset;
	}

	if (m_bUseRotation)
	{
		// Spin about the plane's axes, once per Update (not scaled by frame time)

		LTMatrix mX, mY, mZ, mXY;

		Mat_SetupRot(&mX, &m_vPerp2, m_vRotation.x);
		Mat_SetupRot(&mY, &m_vPerp1, m_vRotation.y);
		Mat_SetupRot(&mZ, &m_vPlaneDir, m_vRotation.z);

		MatMul(&mXY, &mX, &mY);
		MatMul(&m_mRotation, &mXY, &mZ);

		m_vRotation.x += m_vRotAdd.x;
		m_vRotation.y += m_vRotAdd.y;
		m_vRotation.z += m_vRotAdd.z;
	}

	// Expire the old sprites

	SS_SPRITE *pSprite = m_collSprites.GetData();
	uint32 nCount = m_collSprites.GetUsed();
	uint32 i;

	for (i = nCount; i > 0; i --)
	{
		if (tmCur - pSprite->m_tmStart >= m_fSpriteLifespan - 0.1f)
		{
			m_collSprites.Remove(pSprite);
		}
		else
		{
			pSprite ++;
		}
	}

	// Draw

	ILTDrawPrim *pDraw = SS_DRAWPRIM(m_pClientDE);

	// As PolyTrail's, Jupiter brackets the draw primitive state and projects through the camera it is given
	pDraw->BeginDrawPrim();
	pDraw->SetCamera(m_hCamera);
	pDraw->SetTransformType(DRAWPRIM_TRANSFORM_CAMERA);

	if (m_nAlphaType)
	{
		pDraw->SetAlphaBlendMode(DRAWPRIM_BLEND_MUL_SRCALPHA_ONE);
	}
	else
	{
		pDraw->SetAlphaBlendMode(DRAWPRIM_BLEND_MOD_SRCALPHA);
	}

	pDraw->SetColorOp(DRAWPRIM_MODULATE);
	pDraw->SetAlphaTestMode(DRAWPRIM_NOALPHATEST);
	pDraw->SetZBufferMode(DRAWPRIM_ZRO);

	pSprite = m_collSprites.GetData();

	for (i = 0; i < m_collSprites.GetUsed(); i ++, pSprite ++)
	{
		float tmDelta = tmCur - m_tmLastUpdate;

		pSprite->m_vPos += LTVector(pSprite->m_vVel.x * tmDelta, pSprite->m_vVel.y * tmDelta, pSprite->m_vVel.z * tmDelta);
		pSprite->m_vVel += m_vWindDir * (tmCur - m_tmLastUpdate);

		LTVector vPos = pSprite->m_vPos;
		vPos -= m_vPos;

		if (m_bUseRotation)
		{
			MatVMul_InPlace(&m_mRotation, &vPos);
		}

		vPos += m_vPos;

		float r, g, b, a;
		CalcSpriteColour(&m_collColourKeys, pSprite->m_tmStart, tmCur, m_fSpriteLifespan, &r, &g, &b, &a);

		float fScale = 0.2f;
		CalcScale(pSprite->m_tmStart, tmCur, m_fSpriteLifespan, &fScale);

		LTVector vCam;
		uint8 nRed   = (uint8)(int)(r * 255.0f);

		MatVMul(&vCam, &mView, &vPos);
		uint8 nGreen = (uint8)(int)(g * 255.0f);
		uint8 nBlue  = (uint8)(int)(b * 255.0f);
		uint8 nAlpha = (uint8)(int)(a * 255.0f);

		// This sprite's frame, by its age

		PTTEXTURE hTex = m_pTexArray[0];
		uint32 nWidth  = 0;
		uint32 nHeight = 0;

		if (m_nSpriteFrames > 1)
		{
			uint32 nFrame = (uint32)((float)fmod(tmCur - pSprite->m_tmStart, m_fSpriteLen) * ((float)m_nSpriteFrames / m_fSpriteLen)) % m_nSpriteFrames;
			hTex = m_pTexArray[nFrame];
		}

		SS_TEXINTERFACE(m_pClientDE)->GetTextureDims(hTex, nWidth, nHeight);

		g_nTris = 0;

		if (tmCur - pSprite->m_tmStart < m_fSpriteLifespan - 0.1f)
		{
			AddSpriteQuad(vCam, (float)nWidth * fScale, (float)nHeight * fScale, hTex, nRed, nGreen, nBlue, nAlpha);

			if (s_bSSDraw && g_bAppFocus && pDraw)
			{
				pDraw->SetTexture(hTex);
				pDraw->DrawPrim(g_pTris, 2);
			}
		}
	}

	pDraw->SetZBufferMode(DRAWPRIM_ZRW);
	pDraw->EndDrawPrim();

	m_tmLastUpdate = tmCur;

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : CalcSpriteColour()
//
//   PURPOSE  : One sprite's color at tmCur from the effect's color
//              keys, whose times are fractions of the sprite's life.
//              CBaseFX::CalcColour's rules, except that the time is
//              not wrapped and a time past the last key takes it.
//
//------------------------------------------------------------------

static void CalcSpriteColour(CLinkList<FX_COLOURKEY> *pKeys, float tmStart, float tmCur, float tmLifespan, float *pRed, float *pGreen, float *pBlue, float *pAlpha)
{
	if (tmLifespan == 0.0f) tmLifespan = 0.01f;

	float tmActual = (tmCur - tmStart) / tmLifespan;

	// DIEHARD: the ratio is compared with the lifespan, not with 1
	if (tmActual >= tmLifespan)
	{
		CLinkListNode<FX_COLOURKEY> *pTail = pKeys->GetTail();

		float r = pTail->m_Data.m_red / 255.0f;
		float g = pTail->m_Data.m_green / 255.0f;
		float b = pTail->m_Data.m_blue / 255.0f;
		float a = pTail->m_Data.m_alpha / 255.0f;

		if (r < 0.0f) r = 0.0f; else if (r > 1.0f) r = 1.0f;
		if (g < 0.0f) g = 0.0f; else if (g > 1.0f) g = 1.0f;
		if (b < 0.0f) b = 0.0f; else if (b > 1.0f) b = 1.0f;

		a = 1.0f - a;
		if (a < 0.0f) a = 0.0f; else if (a > 1.0f) a = 1.0f;

		*pRed	= r;
		*pGreen = g;
		*pBlue	= b;
		*pAlpha = a;

		return;
	}

	CLinkListNode<FX_COLOURKEY> *pKey = pKeys->GetHead();

	while (pKey->m_pNext)
	{
		if ((tmActual >= pKey->m_Data.m_tmKey) && (tmActual < pKey->m_pNext->m_Data.m_tmKey))
		{
			FX_COLOURKEY startKey = pKey->m_Data;
			FX_COLOURKEY endKey   = pKey->m_pNext->m_Data;

			float r, g, b, a;

			float tmDist = endKey.m_tmKey - startKey.m_tmKey;

			if (tmDist > 0.0f)
			{
				float ratio = (tmActual - startKey.m_tmKey) / tmDist;

				r = ((startKey.m_red == endKey.m_red) ? startKey.m_red : startKey.m_red + ((endKey.m_red - startKey.m_red) * ratio)) / 255.0f;
				g = ((startKey.m_green == endKey.m_green) ? startKey.m_green : startKey.m_green + ((endKey.m_green - startKey.m_green) * ratio)) / 255.0f;
				b = ((startKey.m_blue == endKey.m_blue) ? startKey.m_blue : startKey.m_blue + ((endKey.m_blue - startKey.m_blue) * ratio)) / 255.0f;
				a = ((startKey.m_alpha == endKey.m_alpha) ? startKey.m_alpha : startKey.m_alpha + ((endKey.m_alpha - startKey.m_alpha) * ratio)) / 255.0f;
			}
			else
			{
				r = endKey.m_red / 255.0f;
				g = endKey.m_green / 255.0f;
				b = endKey.m_blue / 255.0f;
				a = endKey.m_alpha / 255.0f;
			}

			if (r < 0.0f) r = 0.0f; else if (r > 1.0f) r = 1.0f;
			if (g < 0.0f) g = 0.0f; else if (g > 1.0f) g = 1.0f;
			if (b < 0.0f) b = 0.0f; else if (b > 1.0f) b = 1.0f;
			if (a < 0.0f) a = 0.0f; else if (a > 1.0f) a = 1.0f;

			*pRed	= r;
			*pGreen = g;
			*pBlue	= b;
			*pAlpha = 1.0f - a;
		}

		pKey = pKey->m_pNext;
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : fxGetSpriteSystemProps()
//
//   PURPOSE  : Returns a list of properties for this FX
//
//------------------------------------------------------------------

void fxGetSpriteSystemProps(CFastList<FX_PROP> *pList)
{
	FX_PROP fxProp;
	float fVec[3];
	fVec[0] = 0.0f;
	fVec[1] = 1.0f;
	fVec[2] = 0.0f;

	// Add the base props

	AddBaseProps(pList);

	// Add the sprite system props

	fxProp.Path("Sprite", "spr|...");
	pList->AddTail(fxProp);

	fxProp.Int("SpritesPerEmission", 5);
	pList->AddTail(fxProp);

	fxProp.Float("EmissionInterval", 0.01f);
	pList->AddTail(fxProp);

	fxProp.Float("SpriteLifespan", 2.0f);
	pList->AddTail(fxProp);

	fxProp.Combo("EmissionType", "0,Point,Plane,Sphere,PlaneOut,Cone,Circle");
	pList->AddTail(fxProp);

	fxProp.Float("Radius", 10.0f);
	pList->AddTail(fxProp);

	fxProp.Vector("PlaneDir", fVec);
	pList->AddTail(fxProp);

	fxProp.Float("Velocity", 10.0f);
	pList->AddTail(fxProp);

	fxProp.Vector("WindDir", fVec);
	pList->AddTail(fxProp);

	fxProp.Float("WindAmount", 1.0f);
	pList->AddTail(fxProp);

	fxProp.Combo("AType", "0,Norm,Add");
	pList->AddTail(fxProp);

	fxProp.Float("StretchU", 1.0f);
	pList->AddTail(fxProp);

	fxProp.Float("StretchV", 1.0f);
	pList->AddTail(fxProp);
}

//------------------------------------------------------------------
//
//   FUNCTION : AddSpriteQuad()
//
//   PURPOSE  : Writes one sprite in camera space as two triangles at
//              the end of the shared buffer. The texture is not used
//              here. Nothing nearer than z = 1 is written.
//
//------------------------------------------------------------------

void CSpriteSystem::AddSpriteQuad(LTVector vPos, float fWidth, float fHeight, PTTEXTURE hTex, uint8 r, uint8 g, uint8 b, uint8 a)
{
	LT_POLYGT3 *pTri = &g_pTris[g_nTris];

	if (vPos.z < 1.0f) return;

	float fHalfW = fWidth * m_fStretchU;
	float fHalfH = fHeight * m_fStretchV;

	// Top left, top right, bottom right

	SetupSpriteVert(pTri, 0, vPos.x - fHalfW, vPos.y + fHalfH, vPos.z, r, g, b, a, 0.0f, 0.0f);
	SetupSpriteVert(pTri, 1, vPos.x + fHalfW, vPos.y + fHalfH, vPos.z, r, g, b, a, 1.0f, 0.0f);
	SetupSpriteVert(pTri, 2, vPos.x + fHalfW, vPos.y - fHalfH, vPos.z, r, g, b, a, 1.0f, 1.0f);

	// Top left, bottom right, bottom left

	pTri ++;

	SetupSpriteVert(pTri, 0, vPos.x - fHalfW, vPos.y + fHalfH, vPos.z, r, g, b, a, 0.0f, 0.0f);
	SetupSpriteVert(pTri, 1, vPos.x + fHalfW, vPos.y - fHalfH, vPos.z, r, g, b, a, 1.0f, 1.0f);
	SetupSpriteVert(pTri, 2, vPos.x - fHalfW, vPos.y - fHalfH, vPos.z, r, g, b, a, 0.0f, 1.0f);

	g_nTris += 2;
}

//------------------------------------------------------------------
//
//   FUNCTION : SetDetail()
//
//   PURPOSE  : Scales the sprites per emission by the detail
//
//------------------------------------------------------------------

void CSpriteSystem::SetDetail(float fDetail)
{
	if (fDetail < 0.0f) fDetail = 0.0f;
	else if (fDetail > 1.0f) fDetail = 1.0f;

	m_nSpritesPerEmission = (uint32)((float)m_nBaseSpritesPerEmission * fDetail);
	m_fDetailSetting = fDetail;
}




