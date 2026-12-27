// Die Hard's fire hose effect. It draws one flat textured strip from the server object's "Socket0" to a
// point 15 units behind the player, bent where it crosses the wall outline, and plays the pull sound
// while the player moves along the line to the hose. The server message "OFF" removes it.

#include "BasePolyDrawFX_dh.h"	// ahead of NOLF's headers
#include "iltclient.h"
#include "iltmodel.h"
#include "iltsoundmgr.h"
#include <math.h>
#include <string.h>

extern ILTClient* g_pLTClient;

#include "CMoveMgr_dh.h"
int				DieHard_IsCameraHeld();
void			DieHard_GetPlayerPos(LTVector* pPos);
CMoveMgr*	DieHard_GetMoveMgr();
float			DieHard_GetObjectYaw(HOBJECT hObj);	// the yaw of the object's forward vector

extern LTVector g_vDieHardUp;	// (0, 1, 0)

#include "CMoveMgr_dh.h"
#include "GameClientShell_dh.h"
extern CGameClientShell* g_pGameClientShell;

#include "ClientSoundMgr_dh.h"
extern CClientSoundMgr* g_pClientSoundMgr;

#include "dh_ltdrawprim.h"

#define DH_HOSE_MAX_POINTS		10
#define DH_HOSE_TEXTURE			"Textures\\Misc\\firehose.dtx"

// A plane through a point
struct DHPlane
{
	void	Init(LTVector & vNormal, LTVector & vPoint);

	LTVector	m_Normal;
	float		m_Dist;
};

// The create struct
struct DHFIREHOSECREATESTRUCT : public SFXCREATESTRUCT
{
	DHFIREHOSECREATESTRUCT();

	LTVector	vPos;
};

inline DHFIREHOSECREATESTRUCT::DHFIREHOSECREATESTRUCT()
{
	vPos.Init();
}

class CDHFireHoseFX : public CBasePolyDrawFX
{
	public :

		CDHFireHoseFX();
		~CDHFireHoseFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL CreateObject(ILTClient* pClientDE);
        virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);

	protected :

        virtual LTBOOL Draw();

		void	DrawHose(LTVector* pStart, LTVector* pEnd, LTVector* pWidth);
		void	SetDefaultPoints();
		void	UpdateSound();
		void	PlayPullSound();

		DHFIREHOSECREATESTRUCT	m_cs;
		LTVector				m_vPos;
		DHTEXTURE				m_hTexture;
		HLTSOUND				m_hSound;
		LTFLOAT					m_fSoundTime;
		LTVector				m_aPoints[DH_HOSE_MAX_POINTS];
		int						m_nPoints;
};


CDHFireHoseFX::CDHFireHoseFX() : CBasePolyDrawFX()
{
	m_vPos.Init();
	m_hTexture = 0;
}

// ----------------------------------------------------------------------- //
//
//	The segment (pA, pB) against the plane: the point where it crosses, if it does.
//
// ----------------------------------------------------------------------- //

LTBOOL DH_SegmentHitsPlane(DHPlane* pPlane, LTVector* pA, LTVector* pB, LTVector* pHit)
{
	LTVector vDir = *pB - *pA;
	float fLen = vDir.Mag();
	const float& rLen = fLen;
	vDir /= rLen;

	float fDot = vDir.x * pPlane->m_Normal.x + vDir.y * pPlane->m_Normal.y + vDir.z * pPlane->m_Normal.z;
	if (fDot == 0.0f) return LTFALSE;

	float t = (pA->Dot(pPlane->m_Normal) - pPlane->m_Dist) * (-1.0f / fDot);
	if (t >= 0.0f && t <= fLen)
	{
		*pHit = *pA + vDir * t;
		return LTTRUE;
	}

	return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	The wall edge (pA, pB) against the hose (pStart, pEnd) and its plane.
//
// ----------------------------------------------------------------------- //

LTBOOL DH_HoseCrossesEdge(DHPlane* pPlane, LTVector* pStart, LTVector* pEnd, LTVector* pA, LTVector* pB, LTVector* pHit)
{
	if (!DH_SegmentHitsPlane(pPlane, pA, pB, pHit)) return LTFALSE;

	if (pStart->DistSqr(*pHit) > pStart->DistSqr(*pEnd)) return LTFALSE;

	{
		LTVector vHitFlat = *pHit;
		vHitFlat.y = pStart->y;
		float fHitDist = pStart->Dist(vHitFlat);

		LTVector vEdgeFlat = *pB;
		vEdgeFlat.y = pStart->y;
		float fEdgeDist = pStart->Dist(vEdgeFlat);

		float fEdgeLen = pStart->Dist(*pB);		// unused

		float fDY = pEnd->y - pStart->y;
		float fY = (fHitDist / fEdgeDist) * fDY;
		fY += pStart->y;
		if (fY - (pHit->y - 5.0f) < 0.0f) return LTTRUE;
	}

	return LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	One textured quad from pA to pB, pWidth either side.
//
// ----------------------------------------------------------------------- //

void DH_DrawHoseQuad(LTVector* pA, LTVector* pB, LTVector* pWidth)
{
	CDHHoseDrawPrim* pDrawPrim = ((DHLTCLIENTHOSEVIEW*)g_pLTClient)->m_pDrawPrim;

	LTVector v0 = *pA - *pWidth;
	LTVector v1 = *pA + *pWidth;
	LTVector v2 = *pB + *pWidth;
	LTVector v3 = *pB - *pWidth;

	float fLen = (*pB - *pA).Mag();

	DHHOSEPOLY poly;
	poly.verts[0].x = v0.x;
	poly.verts[0].y = v0.y;
	poly.verts[0].z = v0.z;
	poly.verts[0].u = 0.0f;
	poly.verts[0].v = fLen * 0.05f;
	poly.verts[1].x = v1.x;
	poly.verts[1].y = v1.y;
	poly.verts[1].z = v1.z;
	poly.verts[1].u = 1.0f;
	poly.verts[1].v = fLen * 0.05f;
	poly.verts[2].x = v2.x;
	poly.verts[2].y = v2.y;
	poly.verts[2].z = v2.z;
	poly.verts[2].u = 1.0f;
	poly.verts[2].v = 0.0f;
	poly.verts[3].x = v3.x;
	poly.verts[3].y = v3.y;
	poly.verts[3].z = v3.z;
	poly.verts[3].u = 0.0f;
	poly.verts[3].v = 0.0f;

	pDrawPrim->DrawPrim(&poly, 1);
}

// ----------------------------------------------------------------------- //
//
//	The hose from pStart to pEnd, bent where it crosses the wall outline.
//
// ----------------------------------------------------------------------- //

void CDHFireHoseFX::DrawHose(LTVector* pStart, LTVector* pEnd, LTVector* pWidth)
{
	LTVector vDir = *pEnd - *pStart;
	vDir.Normalize();

	LTVector vUp(0.0f, 1.0f, 0.0f);
	LTVector vNormal = vUp.Cross(vDir);
	DHPlane plane;
	plane.Init(vNormal, *pStart);

	LTVector vA, vB, vHit;
	LTBOOL bCrosses = LTFALSE;
	for (int i=0; i < m_nPoints; i++)
	{
		vA = m_aPoints[i];
		vB = m_aPoints[(i+1) % m_nPoints];

		if (DH_HoseCrossesEdge(&plane, pStart, pEnd, &vA, &vB, &vHit))
		{
			bCrosses = LTTRUE;
			break;
		}
	}

	if (!bCrosses)
	{
		DH_DrawHoseQuad(pStart, pEnd, pWidth);
	}
	else
	{
		DH_DrawHoseQuad(pStart, &vHit, pWidth);
		DH_DrawHoseQuad(&vHit, pEnd, pWidth);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHFireHoseFX::OnServerMessage
//
// ----------------------------------------------------------------------- //

LTBOOL CDHFireHoseFX::OnServerMessage(HMESSAGEREAD hMessage)
{
	if (!CSpecialFX::OnServerMessage(hMessage)) return LTFALSE;

	HSTRING hStr = m_pClientDE->ReadFromMessageHString(hMessage);
	char* pMsg = m_pClientDE->GetStringData(hStr);

	ConParse parse;
	parse.Init(pMsg);
	g_pLTClient->Common()->Parse(&parse);

	if (!pMsg) return LTFALSE;

	if (strcmp(pMsg, "OFF") == 0)
	{
		CSpecialFX::WantRemove(LTTRUE);
	}

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHFireHoseFX::Draw
//
// ----------------------------------------------------------------------- //

LTBOOL CDHFireHoseFX::Draw()
{
	if (DieHard_IsCameraHeld()) return LTTRUE;

	CDHHoseDrawPrim* pDrawPrim = ((DHLTCLIENTHOSEVIEW*)g_pLTClient)->m_pDrawPrim;
	pDrawPrim->SetTransformType(2);
	pDrawPrim->SetAlphaBlendMode(0);
	pDrawPrim->SetColorOp(3);
	pDrawPrim->SetCullMode(0);

	LTVector vPlayerPos;
	DieHard_GetPlayerPos(&vPlayerPos);

	if (m_hServerObject)
	{
		HMODELSOCKET hSocket;
		g_pLTClient->GetModelLT()->GetSocket(m_hServerObject, "Socket0", hSocket);

		LTransform transform;
		g_pLTClient->GetModelLT()->GetSocketTransform(m_hServerObject, hSocket, transform, LTTRUE);
		m_vPos = transform.m_Pos;
	}

	float fYaw = DieHard_GetObjectYaw(DieHard_GetMoveMgr()->m_hObject);
	LTVector vBack;					// y is never set or read
	vBack.x = (float)cos(fYaw) * 15.0f;
	vBack.z = (float)sin(fYaw) * 15.0f;

	LTVector vDir = m_vPos - vPlayerPos;
	vDir.Mag();
	vDir = m_vPos - vPlayerPos;

	LTVector vWidth = vDir.Cross(g_vDieHardUp);
	vWidth.Normalize();
	vWidth *= 4.0f;

	pDrawPrim->SetTexture(m_hTexture);

	LTVector vStart, vEnd;
	vStart = m_vPos;
	vEnd = LTVector(vPlayerPos.x - vBack.x, vPlayerPos.y, vPlayerPos.z - vBack.z);
	DrawHose(&vStart, &vEnd, &vWidth);

	return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	The wall outline the hose bends round, until the server sends one.
//
// ----------------------------------------------------------------------- //

void CDHFireHoseFX::SetDefaultPoints()
{
	m_aPoints[0].Init(-2955.0f, -2062.0f, 410.0f);
	m_aPoints[1].Init(-2955.0f, -2062.0f, 165.0f);
	m_aPoints[2].Init(-3235.0f, -2062.0f, 165.0f);
	m_aPoints[3].Init(-3235.0f, -2062.0f, -105.0f);
	m_nPoints = 4;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHFireHoseFX::Init
//
// ----------------------------------------------------------------------- //

LTBOOL CDHFireHoseFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	DHFIREHOSECREATESTRUCT* pCS = (DHFIREHOSECREATESTRUCT*)psfxCreateStruct;
	m_vPos = pCS->vPos;

	((DHLTCLIENTHOSEVIEW*)g_pLTClient)->m_pTexInterface->CreateTextureFromName(m_hTexture, DH_HOSE_TEXTURE);

	m_hServerObject	= LTNULL;
	m_hSound		= LTNULL;
	SetDefaultPoints();

	return LTTRUE;
}

LTBOOL CDHFireHoseFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead)
{
	m_hServerObject = hServObj;
	g_pLTClient->ReadFromMessageVector(hRead, &m_vPos);
	m_hServerObject = g_pLTClient->ReadFromMessageObject(hRead);

	((DHLTCLIENTHOSEVIEW*)g_pLTClient)->m_pTexInterface->CreateTextureFromName(m_hTexture, DH_HOSE_TEXTURE);

	m_hSound = LTNULL;
	SetDefaultPoints();

	int nPoints = g_pLTClient->ReadFromMessageWord(hRead);
	if (nPoints)
	{
		m_nPoints = nPoints;
		for (int i=0; i < m_nPoints; i++)
		{
			g_pLTClient->ReadFromMessageVector(hRead, &m_aPoints[i]);
		}
	}

	return LTTRUE;
}

LTBOOL CDHFireHoseFX::CreateObject(ILTClient* pClientDE)
{
	return CBasePolyDrawFX::CreateObject(pClientDE) != LTFALSE;
}

void DHPlane::Init(LTVector & vNormal, LTVector & vPoint)
{
	m_Normal	= vNormal;
	m_Dist		= vPoint.Dot(vNormal);
}

// ----------------------------------------------------------------------- //
//
//	The pull sound: while the player runs toward or away from the hose.
//
// ----------------------------------------------------------------------- //

void CDHFireHoseFX::UpdateSound()
{
	LTVector vVel;
	vVel = *g_pGameClientShell->GetMoveMgr()->GetLastVelocity();
	LTVector vVelDir = vVel;
	vVelDir.Normalize();
	float fSpeed = vVel.Mag();

	LTVector vPlayerPos;
	DieHard_GetPlayerPos(&vPlayerPos);

	LTVector vDiff = m_vPos - vPlayerPos;
	LTVector vToHose = vDiff;
	vToHose.Normalize();

	if (fSpeed > 150.0f)
	{
		// fabs, so the sound plays while the player moves along the line to the hose, either way
		float fCos = (float)fabs(vToHose.Dot(vVelDir));
		if (fCos > 0.75f)
		{
			if (!m_hSound)
			{
				PlayPullSound();
			}
			return;
		}
	}

	if (m_hSound)
	{
		LTBOOL bDone;
		if (g_pLTClient->SoundMgr()->IsSoundDone(m_hSound, bDone) != LT_OK ||
			g_pLTClient->GetTime() - m_fSoundTime > 1.0f)
		{
			g_pLTClient->KillSound(m_hSound);
			m_hSound = LTNULL;
		}
	}
}

void CDHFireHoseFX::PlayPullSound()
{
	PlaySoundInfo psi;
	PLAYSOUNDINFO_INIT(psi);

	psi.m_dwFlags = PLAYSOUND_GETHANDLE | PLAYSOUND_3D;
	strcpy(psi.m_szSoundName, "Sound\\Actions\\FHosePull.wav");
	psi.m_nPriority		= 0;
	psi.m_hObject		= LTNULL;
	psi.m_fOuterRadius	= 300.0f;
	psi.m_fInnerRadius	= 100.0f;
	psi.m_vPosition		= m_vPos;

	// PlaySound(PlaySoundInfo&) is protected in the owner's class
	m_hSound = g_pClientSoundMgr->PlaySound(&psi);
	m_fSoundTime = g_pLTClient->GetTime();
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CDHFireHoseFX::Update
//
// ----------------------------------------------------------------------- //

LTBOOL CDHFireHoseFX::Update()
{
	if (m_bWantRemove) return LTFALSE;

	Draw();
	UpdateSound();

	return LTTRUE;
}

CDHFireHoseFX::~CDHFireHoseFX()
{
	if (m_hTexture)
	{
		((DHLTCLIENTHOSEVIEW*)g_pLTClient)->m_pTexInterface->ReleaseTextureHandle(m_hTexture);
	}
}


// The class is defined in this unit only, so SFXMgr_dh.cpp's CreateSFX makes it here
CSpecialFX* DHPort_NewFireHoseFX() { return new CDHFireHoseFX; }
