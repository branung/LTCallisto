// Die Hard's blinking light, a part of the bomb effect, which NOLF does not have (BombFX.h)

#include "dhfx.h"
#include "stdafx.h"
#include "BombFX.h"
#include "FXButeMgr.h"

extern ILTModel* g_pModelLT;
extern ILTTransform* g_pTransLT;

BLINKLIGHTCREATESTRUCT::BLINKLIGHTCREATESTRUCT()
{
	memset(this, 0, sizeof(BLINKLIGHTCREATESTRUCT));
}

CBlinkLightFX::CBlinkLightFX() : CSpecialFX()
{
	m_bOn			= LTFALSE;
	m_bFirstUpdate	= LTFALSE;
	m_bDieHard3C	= LTFALSE;
	m_bHidden		= LTTRUE;
	m_fStartTime	= 0.0f;
	m_fElapsed		= 0.0f;
	m_hSocketName	= LTNULL;
	m_hSocket		= 0;
	m_nScaleFXId	= 0;
	m_nDLightFXId	= 0;
	m_bBlinkOn		= LTFALSE;
	m_vPos.Init();
	m_rRot.Init();
}

CBlinkLightFX::~CBlinkLightFX()
{
	if (m_hSocketName)
	{
		g_pLTClient->FreeString(m_hSocketName);
	}

	if (m_hSocket)
	{
		m_hSocket = 0;
	}
}

LTBOOL CBlinkLightFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
	return LTTRUE;
}

LTBOOL CBlinkLightFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	CSpecialFX::Init(psfxCreateStruct);

	CSpecialFX* pScale = &m_ScaleFX;
	pScale->Init(psfxCreateStruct);

	BLINKLIGHTCREATESTRUCT cs = *((BLINKLIGHTCREATESTRUCT*)psfxCreateStruct);

	m_hSocketName	= cs.hSocket;
	m_bScaleFX		= cs.bScaleFX;
	m_nScaleFXId	= cs.nScaleFXId;
	m_bDLightFX		= cs.bDLightFX;
	m_nDLightFXId	= cs.nDLightFXId;

	char* pSocketName = g_pLTClient->GetStringData(m_hSocketName);
	if (g_pModelLT->GetSocket(m_hServerObject, pSocketName, m_hSocket) == LT_OK)
	{
		LTransform transform;
		if (g_pModelLT->GetSocketTransform(m_hServerObject, m_hSocket, transform, LTTRUE) == LT_OK)
		{
			g_pTransLT->GetPos(transform, m_vPos);
			g_pTransLT->GetRot(transform, m_rRot);
		}
	}

	m_fStartTime	= g_pLTClient->GetTime();
	m_bFirstUpdate	= LTTRUE;

	if (m_bScaleFX)
	{
		CreateScaleFX();
	}

	if (m_bDLightFX)
	{
		CreateDLightFX();
	}

	Hide();

	return LTTRUE;
}

void CBlinkLightFX::CreateScaleFX()
{
	CScaleFX* pScaleFX = g_pFXButeMgr->GetScaleFX(m_nScaleFXId);
	LTVector vDir(0.0f, 0.0f, 0.0f);
	g_pFXButeMgr->CreateScaleFX(pScaleFX, m_vPos, vDir, LTNULL, &m_rRot, &m_ScaleFX);
}

void CBlinkLightFX::CreateDLightFX()
{
	DLIGHTFX* pDLightFX = g_pFXButeMgr->GetDLightFX(m_nDLightFXId);
	g_pFXButeMgr->CreateDLightFX(pDLightFX, m_vPos, &m_DLightFX);
}

LTBOOL CBlinkLightFX::Update()
{
	if (m_bWantRemove) return LTFALSE;

	LTFLOAT fTime = g_pLTClient->GetTime();

	if (m_bFirstUpdate)
	{
		m_bFirstUpdate	= LTFALSE;
		m_bDieHard3C	= LTFALSE;
	}

	m_fElapsed = fTime - m_fStartTime;
	if (m_fElapsed >= 0.5f)
	{
		Blink();
	}

	return LTTRUE;
}

void CBlinkLightFX::TurnOn()
{
	m_bOn = LTTRUE;
	Show();
	m_fStartTime	= g_pLTClient->GetTime();
	m_bBlinkOn		= LTTRUE;
}

void CBlinkLightFX::TurnOff()
{
	m_bOn = LTFALSE;
	Hide();
	m_bBlinkOn = LTFALSE;
}

LTBOOL CBlinkLightFX::OnServerMessage(HMESSAGEREAD hMessage)
{
	if (!CSpecialFX::OnServerMessage(hMessage)) return LTFALSE;

	HSTRING hStr = m_pClientDE->ReadFromMessageHString(hMessage);
	char* pMsg = m_pClientDE->GetStringData(hStr);
	if (!pMsg) return LTFALSE;

	if (strcmp(pMsg, "ON") == 0)
	{
		TurnOn();
	}

	if (strcmp(pMsg, "OFF") == 0)
	{
		m_bOn = LTFALSE;
		Hide();
		m_bBlinkOn = LTFALSE;
	}

	if (strcmp(pMsg, "REMOVE") == 0)
	{
		CSpecialFX::WantRemove(LTTRUE);
	}

	return LTTRUE;
}

void CBlinkLightFX::Show()
{
	m_bHidden = LTFALSE;

	if (m_bScaleFX)
	{
		HOBJECT hObj = m_ScaleFX.GetObject();
		uint32 dwFlags = g_pLTClient->GetObjectFlags(hObj);
		g_pLTClient->SetObjectFlags(hObj, dwFlags | FLAG_VISIBLE);
	}

	if (m_bDLightFX)
	{
		HOBJECT hObj = m_DLightFX.GetObject();
		uint32 dwFlags = g_pLTClient->GetObjectFlags(hObj);
		g_pLTClient->SetObjectFlags(hObj, dwFlags | FLAG_VISIBLE);
	}
}

void CBlinkLightFX::Hide()
{
	m_bHidden = LTTRUE;

	if (m_bScaleFX)
	{
		HOBJECT hObj = m_ScaleFX.GetObject();
		uint32 dwFlags = g_pLTClient->GetObjectFlags(hObj);
		g_pLTClient->SetObjectFlags(hObj, dwFlags & ~FLAG_VISIBLE);
	}

	if (m_bDLightFX)
	{
		HOBJECT hObj = m_DLightFX.GetObject();
		uint32 dwFlags = g_pLTClient->GetObjectFlags(hObj);
		g_pLTClient->SetObjectFlags(hObj, dwFlags & ~FLAG_VISIBLE);
	}
}

void CBlinkLightFX::Blink()
{
	if (m_bOn)
	{
		if (m_bBlinkOn)
		{
			Hide();
			m_bBlinkOn = LTFALSE;
		}
		else
		{
			Show();
			m_bBlinkOn = LTTRUE;
		}

		m_fStartTime = g_pLTClient->GetTime();
	}
}
