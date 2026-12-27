// Die Hard's bomb special effect and its two parts, which NOLF does not have: a countdown
// clock that turns three digit wheels on the bomb's model, and a blinking light at one of
// its sockets. When the clock reaches zero it sends message 0x8a with the bomb's object to
// the server, whose CBomb sends the "LIFETIME %0.3f" message OnServerMessage parses.

#ifndef __DH_BOMB_FX_H__
#define __DH_BOMB_FX_H__

#include "SpecialFX.h"
#include "BaseScaleFX.h"
#include "DynamicLightFX.h"

// ----------------------------------------------------------------------- //
// The clock. The bomb's model has nodes "Minute", "Second10" and "Second1"; each is
// turned about x by a tenth of a turn per digit through a node control callback.

struct BOMBTIMERCREATESTRUCT : public SFXCREATESTRUCT
{
	BOMBTIMERCREATESTRUCT();

	LTFLOAT		fLifetime;
};

class CBombTimerFX : public CSpecialFX
{
	public :

		CBombTimerFX();
		~CBombTimerFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);
		virtual void AdjustNextUpdateTime(LTFLOAT fDelta);

		void SetLifetime(LTFLOAT fLifetime);
		void TurnOn();
		void TurnOff();

		static void NodeControlFn(HOBJECT hObj, HMODELNODE hNode, LTMatrix *pGlobalMat, void *pUserData);
		void NodeControl(HMODELNODE hNode, LTMatrix *pGlobalMat);

		void UpdateDigits();
		void Expire();

		uint8			m_nMinutes;
		uint8			m_nSeconds10;
		uint8			m_nSeconds1;
		uint32			m_dwDieHard38;	// Never touched
		LTFLOAT			m_fLifetime;	// At most 599 seconds
		LTFLOAT			m_fStartTime;
		LTFLOAT			m_fDieHard44;	// Only cleared and adjusted
		LTFLOAT			m_fDieHard48;	// Only cleared and adjusted
		HMODELNODE		m_hMinutes;
		HMODELNODE		m_hSeconds10;
		HMODELNODE		m_hSeconds1;
		LTMatrix		m_mMinutes;
		LTMatrix		m_mSeconds10;
		LTMatrix		m_mSeconds1;
		LTBOOL			m_bFrozen;	// Show m_fLifetime as it is
		LTBOOL			m_bOn;
};

// ----------------------------------------------------------------------- //
// The blinking light: a scale effect and a dynamic light from FXButeMgr placed at a socket
// of the server object, shown and hidden every half second while on.

struct BLINKLIGHTCREATESTRUCT : public SFXCREATESTRUCT
{
	BLINKLIGHTCREATESTRUCT();

	HSTRING		hSocket;
	LTBOOL		bScaleFX;
	uint8		nScaleFXId;
	LTBOOL		bDLightFX;
	uint8		nDLightFXId;
};

class CBlinkLightFX : public CSpecialFX
{
	public :

		CBlinkLightFX();
		~CBlinkLightFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);

		void CreateScaleFX();
		void CreateDLightFX();
		void TurnOn();
		void TurnOff();
		void Show();
		void Hide();
		void Blink();

		LTBOOL			m_bOn;
		LTBOOL			m_bFirstUpdate;
		LTBOOL			m_bDieHard3C;	// Cleared on the first update only
		LTBOOL			m_bHidden;
		LTFLOAT			m_fStartTime;	// Of the current blink
		LTFLOAT			m_fElapsed;
		HSTRING			m_hSocketName;
		HMODELSOCKET	m_hSocket;
		LTVector		m_vPos;
		LTRotation		m_rRot;
		uint32			m_dwDieHard70;	// Never touched
		CBaseScaleFX	m_ScaleFX;
		CDynamicLightFX	m_DLightFX;
		uint8			m_nScaleFXId;
		uint8			m_nDLightFXId;
		LTBOOL			m_bScaleFX;
		LTBOOL			m_bDLightFX;
		LTBOOL			m_bBlinkOn;
		uint32			m_dwDieHard20C;	// Never touched
};

// ----------------------------------------------------------------------- //
// The bomb

struct BOMBCREATESTRUCT : public SFXCREATESTRUCT
{
	BOMBCREATESTRUCT();

	HSTRING		hSocket;
	LTBOOL		bScaleFX;
	uint8		nScaleFXId;
	LTBOOL		bDLightFX;
	uint8		nDLightFXId;
	LTFLOAT		fLifetime;
};

class CBombFX : public CSpecialFX
{
	public :

		CBombFX();
		~CBombFX();

        virtual LTBOOL Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage);
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);
        virtual LTBOOL Update();
        virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);
		virtual void AdjustNextUpdateTime(LTFLOAT fDelta);

		void CreateTimer();
		void CreateLight();
		void TurnOn();
		void TurnOff();
		void Remove();

		LTBOOL			m_bOn;
		LTBOOL			m_bScaleFX;
		LTBOOL			m_bDLightFX;
		LTFLOAT			m_fDieHard40;	// Cleared, not read
		LTFLOAT			m_fLifetime;
		CBombTimerFX	m_Timer;
		CBlinkLightFX	m_Light;
		HSTRING			m_hSocket;
		uint8			m_nScaleFXId;
		uint8			m_nDLightFXId;
};

#endif // __DH_BOMB_FX_H__
