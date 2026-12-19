// The player's CB radio, weapon 13, a client object NOLF does not have.
// While it is up it holds weapon 13 in the player's hand and keeps the weapon it replaced to give back.
// The server opens it with message 0x20 (Open) and closes it the same way (Close); message 0x10
// switches it between two states that also set the menu and the cursor (EndCBRadio, StartCBRadio);
// command 0x18 opens it from the keyboard while the player has weapon 13.

#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmessage.h"

extern ILTClient* g_pLTClient;


// The views of the shell this unit calls
#include "GameClientShell_dh.h"

#include "DHMenu.h"

#include "InterfaceMgr_dh.h"

#include "GameClientShell_dh.h"

extern CGameClientShell* g_pGameClientShell;

void	DieHard_ClipCursorTop();
void	DieHard_ResetCursor();

#include "Radio_dh.h"

CDHRadio::CDHRadio()
{
	Reset();
}

void CDHRadio::Reset()
{
	m_nOldWeapon	= -1;
	m_bOn			= LTFALSE;
	m_bCBRadio			= LTFALSE;
	m_bRadioUp			= 0;
	m_bLockPos			= 0;
	m_b14			= LTFALSE;
}

void CDHRadio::OpenFromKey()
{
	CWeaponModel* pWeaponModel = &g_pGameClientShell->m_WeaponModel;

	if (m_bHaveWeapon && !m_bOn && !m_bCBRadio && !m_bRadioUp)
	{
		m_b14 = LTTRUE;
		g_pGameClientShell->EndZoom();
		m_nOldWeapon = pWeaponModel->GetRequestedWeaponId();
		pWeaponModel->ChangeWeapon(13, LTFALSE, LTFALSE);

		HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xf4);
		g_pLTClient->WriteToMessageByte(hMessage, 1);
		g_pLTClient->EndMessage(hMessage);

		m_bRadioUp = 1;
		m_bOn = LTTRUE;
	}
}

void CDHRadio::Open(int a, int b, int c, uint32 d)
{
	CWeaponModel* pWeaponModel = &g_pGameClientShell->m_WeaponModel;

	if (!m_bOn || m_b14)
	{
		m_bOn	= LTTRUE;
		m_bRadioUp	= m_bHaveWeapon ? a : 0;
		m_bLockPos	= b;
		m_bCanSkip	= c;
		m_dwThread	= d;

		if (m_bRadioUp)
		{
			int nWeapon = pWeaponModel->GetRequestedWeaponId();
			if (nWeapon != 13)
			{
				pWeaponModel->ChangeWeapon(13, LTTRUE, LTFALSE);
				m_nOldWeapon = nWeapon;
			}
		}
	}
}

void CDHRadio::Close()
{
	CWeaponModel* pWeaponModel = &g_pGameClientShell->m_WeaponModel;

	m_bOn	= LTFALSE;
	m_bLockPos	= 0;
	m_bRadioUp	= 0;
	m_bCBRadio	= LTFALSE;
	m_b14	= LTFALSE;

	pWeaponModel->ChangeWeapon((uint8)m_nOldWeapon, LTTRUE, LTFALSE);
}

void CDHRadio::EndCBRadio()
{
	CWeaponModel* pWeaponModel = &g_pGameClientShell->m_WeaponModel;
	CInterfaceMgr* pInterfaceMgr = &g_pGameClientShell->m_InterfaceMgr;

	m_bRadioUp	= 0;
	m_bCBRadio	= LTFALSE;
	m_bOn	= LTFALSE;

	pWeaponModel->ChangeWeapon((uint8)m_nOldWeapon, LTTRUE, LTFALSE);
	DieHard_ResetCursor();

	pInterfaceMgr->m_MenuMgr.SetMenu(1);
	if (pInterfaceMgr->m_MenuMgr.IsVisible())
	{
		pInterfaceMgr->m_MenuMgr.Toggle(0);
	}

	m_b14 = LTFALSE;
}

void CDHRadio::StartCBRadio()
{
	CWeaponModel* pWeaponModel = &g_pGameClientShell->m_WeaponModel;

	if (pWeaponModel->GetRequestedWeaponId() != 13)
	{
		m_nOldWeapon = pWeaponModel->GetRequestedWeaponId();
		pWeaponModel->ChangeWeapon(13, LTTRUE, LTFALSE);
	}

	DieHard_ClipCursorTop();

	m_bCanSkip	= 0;
	m_bRadioUp	= 1;
	m_bCBRadio	= LTTRUE;
}

int CDHRadio::IsRadioUp()
{
	return m_bRadioUp;
}

LTBOOL CDHRadio::IsPosLocked()
{
	return m_bOn ? m_bLockPos : m_bCBRadio;
}

LTBOOL CDHRadio::CanChangeWeapon()
{
	return LTTRUE;
}

void CDHRadio::Save(HMESSAGEWRITE hWrite)
{
	hWrite->WriteRaw(this, sizeof(*this));
}

void CDHRadio::Load(HMESSAGEREAD hRead)
{
	hRead->ReadRawFL(this, sizeof(*this));
}

void CDHRadio::SkipConversation()
{
	if (m_bCanSkip && m_bOn)
	{
		HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0xd2);
		if (hMessage)
		{
			g_pLTClient->WriteToMessageByte(hMessage, 0x12);
			g_pLTClient->WriteToMessageByte(hMessage, 1);
			g_pLTClient->WriteToMessageDWord(hMessage, m_dwThread);
			g_pLTClient->EndMessage2(hMessage, 0x80);
		}
	}
}

int CDHRadio::IsActive()
{
	return m_bCBRadio | m_bOn;
}

// The weapon 13 switch's setter, which the player stats call
void CDHRadio::SetHaveWeapon(uint32 bHaveWeapon)
{
	m_bHaveWeapon = bHaveWeapon;
}

// An empty member the frame calls last
void CDHRadio::EndFrame()
{
}
