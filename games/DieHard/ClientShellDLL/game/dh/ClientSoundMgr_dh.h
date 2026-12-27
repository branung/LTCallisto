// Die Hard's client sound manager (ClientSoundMgr_dh.cpp)

#ifndef __CLIENTSOUNDMGR_DH_H__
#define __CLIENTSOUNDMGR_DH_H__

#include "SoundMgr_dh.h"
class CClientSoundMgr;
extern CClientSoundMgr* g_pClientSoundMgr;

class CClientSoundMgr : public CGameSoundMgr
{
	public :

		CClientSoundMgr();
		~CClientSoundMgr();

		// Virtual, after the base's slots
        virtual LTBOOL Init(ILTCSBase *pInterface, const char* szAttributeFile);
		virtual void Term();

        HLTSOUND    PlayInterfaceSound(char *pName, uint32 dwFlags=0);
        HLTSOUND    PlaySoundLocal(char *pName, SoundPriority ePriority,
            uint32 dwFlags=0, uint8 nVolume=SMGR_DEFAULT_VOLUME, float fPitchShift=1.0f);
		// For the shell and the stamina sound, which call it by pointer
		HLTSOUND	PlaySound(PlaySoundInfo* pPlaySoundInfo) { return PlaySound(*pPlaySoundInfo); }

	protected :

		HLTSOUND PlaySound(PlaySoundInfo & playSoundInfo);
		LTVector GetObjectPos(HOBJECT hObj);
};

#endif // __CLIENTSOUNDMGR_DH_H__
