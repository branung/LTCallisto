// Die Hard's Steam, shared by the units that call it

#ifndef __STEAM_DH_H__
#define __STEAM_DH_H__

#include "GameBase.h"
#include "SharedFXStructs_dh.h"
#include "Timer_dh.h"

class Steam : public GameBase
{
	public :

		Steam();
		~Steam();

	protected :

        uint32  EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
        uint32  ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
		{
			return GameBase::ObjectMessageFn(hSender, messageID, hRead);
		}
		virtual void	TriggerMsg(HOBJECT hSender, const char* szMsg);
        virtual void    Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void    Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	private :

		friend class CPlayerObj;	// TurnOn and TurnOff (playerobj_dh.cpp, the extinguisher)
		void	Update();
		void	InitialUpdate();

		void	ReadProps(ObjectCreateStruct* pStruct);

        void    DoDamage(LTFLOAT fDamageAmount);

		void	CreateSFXMsg();
		void	TurnOn();
		void	TurnOff();

		STEAMCREATESTRUCT m_SteamStruct;
		uint8	 m_bSaveMark;

        LTBOOL   m_bOn;
        LTFLOAT  m_fDamage;
        LTFLOAT  m_fLifetime;
        LTBOOL   m_bStartActive;
		CTimer	 m_Timer;
		LTFLOAT	 m_fNextDamageTime;
		uint32	 m_dwbc;		 // the raw save block ends here
};

#endif
