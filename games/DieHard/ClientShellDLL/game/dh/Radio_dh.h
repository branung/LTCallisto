// The client's radio object (weapon 13) and the conversation it carries (Radio_dh.cpp)

#ifndef __RADIO_DH_H__
#define __RADIO_DH_H__

#include "ltbasedefs.h"
#include "iltmessage.h"

class CDHRadio
{
public:
	CDHRadio();
	void	Reset();
	void	OpenFromKey();
	void	Open(int a, int b, int c, uint32 d);
	void	Close();
	void	EndCBRadio();
	void	StartCBRadio();
	int		IsRadioUp();
	LTBOOL	IsPosLocked();
	LTBOOL	CanChangeWeapon();
	void	SetHaveWeapon(uint32 bHaveWeapon);	// m_bHaveWeapon's setter
	void	EndFrame();	// Empty; the end of the frame
	void	Save(HMESSAGEWRITE hWrite);
	void	Load(HMESSAGEREAD hRead);
	void	SkipConversation();
	int		IsActive();

	LTBOOL	m_bOn;	// A conversation is up (Open)
	LTBOOL	m_bCBRadio;	// "cbradio Start" until "End"
	int		m_bRadioUp;	// Weapon 13 is in hand
	int		m_bLockPos;	// The conversation's "lockpos"
	LTBOOL	m_bHaveWeapon;	// The player has weapon 13
	LTBOOL	m_b14;	// Opened from the keyboard (OpenFromKey)
	int		m_bCanSkip;	// The conversation's "canskip"
	int		m_nOldWeapon;	// The weapon weapon 13 replaced
	uint32	m_dwThread;	// Its script thread, sent back to skip
};

#endif
