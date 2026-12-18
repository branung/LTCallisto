// The client's game sound manager, the client sound manager's base, which SoundMgr_dh.cpp implements

#ifndef __SOUNDMGR_DH_H__
#define __SOUNDMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "SoundTypes.h"
#include "DHButeMgr.h"
#undef PlaySound	// mmsystem.h's PlaySoundA

#define SMGR_DEFAULT_VOLUME					100
#define SMGR_DEFAULT_INNERRADIUSPERCENT		0.1f	// DIEHARD: 0.1, as the server's

class CGameSoundMgr : public CGameButeMgr
{
	public :

        virtual LTBOOL Init(const char* szAttributeFile);	// DIEHARD: the file only
		LTBOOL		Init(ILTCSBase* pInterface, const char* szAttributeFile);

        HLTSOUND    PlaySoundFromObject(HOBJECT hObject, char *pName, LTFLOAT fRadius,
            SoundPriority ePriority, uint32 dwFlags=0, uint8 nVolume=SMGR_DEFAULT_VOLUME, float fPitchShift=1.0f);

        HLTSOUND    PlaySoundFromPos(LTVector & vPos, char *pName, LTFLOAT fRadius,
            SoundPriority ePriority, uint32 dwFlags=0, uint8 nVolume=SMGR_DEFAULT_VOLUME, float fPitchShift=1.0f);

	protected :

        CGameSoundMgr();
        virtual ~CGameSoundMgr();

		virtual	HLTSOUND PlaySound(PlaySoundInfo & playSoundInfo) = 0;
		virtual	LTVector GetObjectPos(HOBJECT hObj) = 0;

		ILTCSBase*	m_pInterface;
        LTFLOAT		m_fInnerRadiusPercent;
};

#endif // __SOUNDMGR_DH_H__
