// Die Hard's bomb special effect, which NOLF does not have: a clock and a blinking light (BombFX.h)

#include "dhfx.h"
#include "stdafx.h"
#include "BombFX.h"

BOMBCREATESTRUCT::BOMBCREATESTRUCT()
{
	memset(this, 0, sizeof(BOMBCREATESTRUCT));
}

CBombFX::CBombFX() : CSpecialFX()
{
	m_bOn			= LTFALSE;
	m_bScaleFX		= LTFALSE;
	m_fDieHard40	= 0.0f;
	m_bDLightFX		= LTFALSE;
	m_nScaleFXId	= 0;
	m_nDLightFXId	= 0;
}

CBombFX::~CBombFX()
{
}

// The clock's and the light's Init(msg) are the same body
LTBOOL CBombFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
	return LTTRUE;
}

LTBOOL CBombFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	CSpecialFX::Init(psfxCreateStruct);

	BOMBCREATESTRUCT cs = *((BOMBCREATESTRUCT*)psfxCreateStruct);

	m_hSocket		= cs.hSocket;
	m_bDLightFX		= cs.bDLightFX;
	m_nDLightFXId	= cs.nDLightFXId;
	m_bScaleFX		= cs.bScaleFX;
	m_nScaleFXId	= cs.nScaleFXId;
	m_fLifetime		= cs.fLifetime;

	CreateTimer();
	CreateLight();

	return LTTRUE;
}

void CBombFX::CreateTimer()
{
	BOMBTIMERCREATESTRUCT cs;

	cs.fLifetime	= m_fLifetime;
	cs.hServerObj	= m_hServerObject;

	CSpecialFX* pFX = &m_Timer;
	pFX->Init(&cs);
}

void CBombFX::CreateLight()
{
	BLINKLIGHTCREATESTRUCT cs;

	cs.hSocket		= m_hSocket;
	cs.bScaleFX		= m_bScaleFX;
	cs.nScaleFXId	= m_nScaleFXId;
	cs.bDLightFX	= m_bDLightFX;
	cs.nDLightFXId	= m_nDLightFXId;
	cs.hServerObj	= m_hServerObject;

	CSpecialFX* pFX = &m_Light;
	pFX->Init(&cs);
}

LTBOOL CBombFX::Update()
{
	if (m_bWantRemove) return LTFALSE;

	CSpecialFX* pTimer = &m_Timer;
	pTimer->Update();

	CSpecialFX* pLight = &m_Light;
	pLight->Update();

	return LTTRUE;
}

void CBombFX::TurnOn()
{
	if (!m_bOn)
	{
		m_bOn = LTTRUE;
		m_Timer.TurnOn();
		m_Light.TurnOn();
	}
}

void CBombFX::TurnOff()
{
	if (m_bOn)
	{
		m_bOn = LTFALSE;
		m_Timer.TurnOff();
		m_Light.TurnOff();
	}
}

LTBOOL CBombFX::OnServerMessage(HMESSAGEREAD hMessage)
{
	if (!CSpecialFX::OnServerMessage(hMessage)) return LTFALSE;

	HSTRING hStr = m_pClientDE->ReadFromMessageHString(hMessage);
	char* pMsg = m_pClientDE->GetStringData(hStr);

	ConParse parse;
	parse.Init(pMsg);
	g_pLTClient->Common()->Parse(&parse);

	if (!pMsg) return LTFALSE;

	if (strcmp(pMsg, "ON") == 0)
	{
		TurnOn();
	}
	else if (strcmp(pMsg, "OFF") == 0)
	{
		TurnOff();
	}
	else if (strcmp(pMsg, "REMOVE") == 0)
	{
		Remove();
	}
	else if (_stricmp(parse.m_Args[0], "LIFETIME") == 0)
	{
		m_Timer.SetLifetime((LTFLOAT)atof(parse.m_Args[1]));
	}

	return LTTRUE;
}

void CBombFX::Remove()
{
	CSpecialFX* pTimer = &m_Timer;
	pTimer->WantRemove(LTTRUE);

	CSpecialFX* pLight = &m_Light;
	pLight->WantRemove(LTTRUE);

	CSpecialFX::WantRemove(LTTRUE);
}

void CBombFX::AdjustNextUpdateTime(LTFLOAT fDelta)
{
	CSpecialFX* pTimer = &m_Timer;
	pTimer->AdjustNextUpdateTime(fDelta);

	CSpecialFX* pLight = &m_Light;
	pLight->AdjustNextUpdateTime(fDelta);

	CSpecialFX::AdjustNextUpdateTime(fDelta);
}
