// The client shell's screen fade, which NOLF does not have: a fade of the light scale, started by a special effect message.
// After its delay the light scale goes linearly from the start level to the end level, and when the fade ends with its flag set it returns to white.

#include <windows.h>
#include "ltbasedefs.h"
#include "iltclient.h"

extern ILTClient* g_pLTClient;

// The special effect message's payload
#include "GameClientShell_dh.h"

// The light scale object
#include "LightScale_dh.h"

#include "GameClientShell_dh.h"

CWeaponModel* DieHard_GetWeaponModel();	// in ShellGlue.cpp

// The shell, as far as this unit reaches it
#include "GameClientShell_dh.h"

extern CGameClientShell* g_pGameClientShell;

#include "ScreenFade_dh.h"

CDHScreenFade::CDHScreenFade()
{
	m_vStartColor.Init(0.0f, 0.0f, 0.0f);
	m_vEndColor.Init(1.0f, 1.0f, 1.0f);
	m_f10 = 1.0f;
	m_f18 = 1.5f;
	m_n3c = 0;
	m_n40 = 0;
	m_n44 = 0;
	m_f14 = 0.0f;
	m_n48 = 0;
	m_n50 = 0;
	m_f1c = 0.0f;
	m_n00 = 0;
	m_n04 = 0;
	m_f08 = 0.0f;
	m_f0c = 0.0f;
	m_f20 = 0.0f;
}

CDHScreenFade::~CDHScreenFade()
{
}

LTBOOL CDHScreenFade::Setup(DHSFX2F* pData)
{
	Reset();

	m_f18 = pData->m_f00;
	m_f0c = pData->m_f04;
	m_f10 = pData->m_f08;
	m_f14 = pData->m_f0c;
	m_n3c = pData->m_n10;
	m_n40 = pData->m_n14;
	m_n4c = pData->m_n18;

	return LTTRUE;
}

void CDHScreenFade::Term()
{
	Clear();
}

void CDHScreenFade::Start(DHSFX2F* pData)
{
	if (!Setup(pData)) return;

	if (m_n3c)
	{
		m_n44 = LTTRUE;
		g_pGameClientShell->m_2f990.SetScale(m_vStartColor);
		g_pGameClientShell->m_2f990.m_n20 = LTTRUE;
	}

	if (m_n40)
	{
		m_n48 = LTTRUE;
	}

	m_f08 = g_pLTClient->GetTime();
}

void CDHScreenFade::Update()
{
	LTFLOAT fTime = g_pLTClient->GetTime();

	m_f1c = m_f14 - m_f10;

	UpdateFade();

	if ((m_n44 && m_n00) || (fTime - m_f20 > m_f0c && !m_n3c))
	{
		if (m_n50)
		{
			g_pGameClientShell->m_2f990.SetColor(m_vEndColor.x, m_vEndColor.y, m_vEndColor.z, 0);
			m_n50 = LTFALSE;
			m_n00 = LTFALSE;
			Reset();
		}
	}
}

void CDHScreenFade::Clear()
{
	m_f08 = 0.0f;
	m_n44 = LTFALSE;
	m_n48 = LTFALSE;
	m_n3c = LTFALSE;
	m_n50 = LTFALSE;
	m_n40 = LTFALSE;
	m_n04 = LTFALSE;
}

void CDHScreenFade::UpdateFade()
{
	if (!m_n48 && !m_n44)
	{
		m_n04 = LTFALSE;
		return;
	}

	LTFLOAT fTime = g_pLTClient->GetTime();

	if (m_n44 && !m_n00)
	{
		if (fTime - m_f08 <= m_f0c) return;

		m_n00 = LTTRUE;
		m_f08 = g_pLTClient->GetTime();
	}

	LTVector vColor;
	LTFLOAT fElapsed = fTime - m_f08;
	if (fElapsed > m_f18)
	{
		m_n50 = LTTRUE;
		m_f20 = g_pLTClient->GetTime();

		vColor.Init(m_f14, m_f14, m_f14);

		if (m_n3c && DieHard_GetWeaponModel()->m_bDisabled && !g_pGameClientShell->m_568.m_bHoldCamera &&
			!g_pGameClientShell->m_InterfaceMgr.m_bLetterBox)
		{
			m_n04 = LTFALSE;
		}

		if (m_f14 == 0.0f)
		{
			m_n04 = LTTRUE;
		}

		Clear();
	}
	else
	{
		LTFLOAT fLevel = fElapsed / m_f18 * m_f1c + m_f10;
		vColor.Init(fLevel, fLevel, fLevel);
	}

	g_pGameClientShell->m_2f990.SetColor(vColor.x, vColor.y, vColor.z, 0);

	if (vColor.x <= 0.1f && vColor.y <= 0.1f && vColor.z <= 0.1f)
	{
		g_pGameClientShell->m_2f990.m_n20 = LTTRUE;
	}
	else
	{
		g_pGameClientShell->m_2f990.m_n20 = LTFALSE;
	}
}

LTBOOL CDHScreenFade::IsFading()
{
	if (m_n48 || m_n44) return LTTRUE;
	return LTFALSE;
}

LTBOOL CDHScreenFade::IsActive()
{
	if (m_n48 || m_n44 || (m_n3c && !m_n50) || (m_n40 && m_n50) || m_n04) return LTTRUE;
	return LTFALSE;
}

void CDHScreenFade::Reset()
{
	m_vStartColor.Init(0.0f, 0.0f, 0.0f);
	m_vEndColor.Init(1.0f, 1.0f, 1.0f);
	m_f10 = 1.0f;
	m_f18 = 1.5f;
	m_n3c = 0;
	m_n40 = 0;
	m_n44 = 0;
	m_f14 = 0.0f;
	m_n48 = 0;
	m_n50 = 0;
	m_f1c = 0.0f;
	m_n00 = 0;
	m_f08 = 0.0f;
	m_f0c = 0.0f;
	m_f20 = 0.0f;
}
