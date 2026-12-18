// Die Hard's KeyData, the KeyFramer's copy of a Key. It takes the include guard of NOLF's KeyData.h.
// The differences from NOLF: the five strings come first, Save and Load write a raw block and then
// the strings and take the message only, and CacheFiles is gone.

#ifndef __KEY_DATA_H__
#define __KEY_DATA_H__

#include "Key.h"

#define POSITION_KEY	(1<<0)		// Use position info
#define SOUND_KEY		(1<<1)		// Play sound
#define MESSAGE_KEY		(1<<2)		// Message key (send message to another object)
#define BPRINT_KEY		(1<<3)		// BPrint a message

class KeyData
{
	public :

		KeyData();
		~KeyData();

        LTBOOL Copy(Key* pKey);

		HSTRING		m_hstrName;
		HSTRING		m_hstrSoundName;
		HSTRING		m_hstrMessageTarget;
		HSTRING		m_hstrMessageName;
		HSTRING		m_hstrBPrintMessage;
		uint8		m_nSaveMarker;			// Save and Load write the raw block after it
        LTRotation   m_rRot;
        LTVector     m_vPos;
        LTVector     m_vPitchYawRoll;
        uint32      m_nKeyType;
        LTFLOAT      m_fDistToLastKey;
        LTFLOAT      m_fTimeStamp;
        LTFLOAT      m_fRealTime;
        LTFLOAT      m_fSoundRadius;
		BOOL		m_bPrevValid;
        LTVector     m_BezierPrevCtrl;
		BOOL		m_bNextValid;
        LTVector     m_BezierNextCtrl;
		uint32		m_LightFrames;
		uint32		m_dw78;

        void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
};

#endif // __KEY_DATA_H__
