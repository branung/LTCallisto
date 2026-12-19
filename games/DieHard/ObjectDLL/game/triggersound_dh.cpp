// Die Hard's TriggerSound: a sound object with a start, a loop and a stop sound. "On" plays
// the start sound (or the loop, when there is none), Update chains the loop after the start,
// "Off" kills both and plays the stop sound, and a OneTimeOnly object removes itself when its
// sounds are done. Every sound is attached to the object. ReadProp reads "StopSound" twice.

#include "gamebase_dh.h"
#include <string.h>

// Plays a sound described by a PlaySoundInfo
LTRESULT DH_PlaySound(PlaySoundInfo* pInfo, int bAlert);

// Die Hard's property reader
void SetPropSource(uint32 dwUserData);
void DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);
void DH_GetPropByte(const char* pName, uint8* pVal);

class TriggerSound : public GameBase
{
public:
	TriggerSound();
	virtual ~TriggerSound();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void		ReadProp(ObjectCreateStruct *pStruct);
	void		InitialUpdate();
	void		Update();
	void		StartSounds();
	void		StopSounds();
	HLTSOUND	PlayTheSound(HSTRING hstrSound, LTBOOL bLoop, LTBOOL bGetHandle, LTBOOL bTime);
	void		CacheFiles();

	HSTRING		m_hstrStartSound;
	HSTRING		m_hstrLoopSound;
	HSTRING		m_hstrStopSound;
	uint8		m_bSaveMark;	// The raw save block starts after it
	HLTSOUND	m_hsndStart;
	HLTSOUND	m_hsndLoop;
	LTFLOAT		m_fOuterRadius;
	LTFLOAT		m_fInnerRadius;
	LTFLOAT		m_fPitchShift;
	uint8		m_nVolume;
	LTBOOL		m_bAmbient;
	LTBOOL		m_bReverb;	// Read, never used
	uint8		m_nPriority;
	LTBOOL		m_bOn;
	LTBOOL		m_bOneTimeOnly;
	uint32		m_dw60;	// The raw save block ends here
};

BEGIN_CLASS(TriggerSound)
	ADD_STRINGPROP_FLAG(StartSound, "", PF_FILENAME)
	ADD_STRINGPROP_FLAG(LoopSound, "", PF_FILENAME)
	ADD_STRINGPROP_FLAG(StopSound, "", PF_FILENAME)
	ADD_LONGINTPROP(Priority, 0)
	ADD_REALPROP_FLAG(OuterRadius, 100.0f, PF_RADIUS)
	ADD_REALPROP_FLAG(InnerRadius, 10.0f, PF_RADIUS)
	ADD_REALPROP(PitchShift, 0.0f)
	ADD_LONGINTPROP(Volume, 100)
	ADD_BOOLPROP(Reverb, 0)
	ADD_BOOLPROP(Ambient, 1)
	ADD_BOOLPROP(On, 1)
	ADD_BOOLPROP(OneTimeOnly, 0)
END_CLASS_DEFAULT(TriggerSound, GameBase, NULL, NULL)

TriggerSound::TriggerSound() : GameBase()
{
	m_hstrStartSound	= LTNULL;
	m_fPitchShift		= 0.0f;
	m_bAmbient			= LTTRUE;
	m_bReverb			= LTTRUE;
	m_bOn				= LTTRUE;
	m_hstrLoopSound		= LTNULL;
	m_hstrStopSound		= LTNULL;
	m_nPriority			= 0;
	m_fOuterRadius		= 100.0f;
	m_fInnerRadius		= 10.0f;
	m_nVolume			= 100;
	m_bOneTimeOnly		= LTFALSE;
	m_hsndStart			= LTNULL;
	m_hsndLoop			= LTNULL;
}

TriggerSound::~TriggerSound()
{
	ILTServer* pServerDE = g_pLTServer;
	if (pServerDE)
	{
		if (m_hstrStartSound) pServerDE->FreeString(m_hstrStartSound);
		if (m_hstrLoopSound) pServerDE->FreeString(m_hstrLoopSound);
		if (m_hstrStopSound) pServerDE->FreeString(m_hstrStopSound);

		if (m_hsndStart)
		{
			pServerDE->KillSound(m_hsndStart);
			m_hsndStart = LTNULL;
		}

		if (m_hsndLoop)
		{
			pServerDE->KillSound(m_hsndLoop);
			m_hsndLoop = LTNULL;
		}
	}
}

uint32 TriggerSound::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_PRECREATE:
		{
			if (fData == PRECREATE_WORLDFILE)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}

			if (fData == PRECREATE_NORMAL)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}
		}
		break;

		case MID_INITIALUPDATE:
		{
			if (fData != INITIALUPDATE_SAVEGAME)
			{
				InitialUpdate();
			}

			CacheFiles();
		}
		break;

		case MID_UPDATE:
		{
			Update();
		}
		break;

		default : break;
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

void TriggerSound::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("StartSound", &m_hstrStartSound);
	DH_GetPropHString("LoopSound", &m_hstrLoopSound);
	DH_GetPropHString("StopSound", &m_hstrStopSound);
	DH_GetPropHString("StopSound", &m_hstrStopSound);
	DH_GetPropByte("Priority", &m_nPriority);
	DH_GetPropReal("OuterRadius", &m_fOuterRadius);
	DH_GetPropReal("InnerRadius", &m_fInnerRadius);
	DH_GetPropReal("PitchShift", &m_fPitchShift);
	DH_GetPropByte("Volume", &m_nVolume);
	DH_GetPropBool("Reverb", &m_bReverb);
	DH_GetPropBool("Ambient", &m_bAmbient);
	DH_GetPropBool("OneTimeOnly", &m_bOneTimeOnly);
	DH_GetPropBool("On", &m_bOn);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

void TriggerSound::InitialUpdate()
{
	g_pLTServer->SetNextUpdate(m_hObject, 0.0f);

	if (m_bOn)
	{
		StartSounds();
	}
}

void TriggerSound::Update()
{
	LTBOOL bDone;
	LTFLOAT fNextUpdate = 0.0f;

	if (m_hsndStart)
	{
		if (!m_hsndLoop && m_hstrLoopSound)
		{
			m_hsndLoop = PlayTheSound(m_hstrLoopSound, LTTRUE, LTTRUE, LTFALSE);

			LTFLOAT fDuration = 0.0f;
			g_pLTServer->GetSoundDuration(m_hsndLoop, &fDuration);
			fNextUpdate = fDuration;
		}

		bDone = LTFALSE;
		g_pLTServer->IsSoundDone(m_hsndStart, &bDone);
		if (bDone)
		{
			g_pLTServer->KillSound(m_hsndStart);
			m_hsndStart = LTNULL;

			if (m_bOneTimeOnly && !m_hsndLoop)
			{
				g_pLTServer->RemoveObject(m_hObject);
			}
		}
		else
		{
			fNextUpdate = 0.01f;
		}
	}
	else if (m_hsndLoop)
	{
		bDone = LTFALSE;
		g_pLTServer->IsSoundDone(m_hsndLoop, &bDone);
		if (bDone)
		{
			g_pLTServer->KillSound(m_hsndLoop);
			m_hsndLoop = LTNULL;

			if (m_bOneTimeOnly)
			{
				g_pLTServer->RemoveObject(m_hObject);
			}
		}
	}

	g_pLTServer->SetNextUpdate(m_hObject, fNextUpdate);
}

void TriggerSound::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (_stricmp(szMsg, "On") == 0)
	{
		StartSounds();
	}
	else if (_stricmp(szMsg, "Off") == 0)
	{
		StopSounds();
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

void TriggerSound::StartSounds()
{
	if (m_hsndStart || m_hsndLoop) return;

	if (m_hstrStartSound)
	{
		m_hsndStart = PlayTheSound(m_hstrStartSound, LTFALSE, LTTRUE, LTTRUE);

		LTFLOAT fDuration = 0.0f;
		g_pLTServer->GetSoundDuration(m_hsndStart, &fDuration);
		LTFLOAT fNext = fDuration;
		g_pLTServer->SetNextUpdate(m_hObject, fNext);
	}
	else if (m_hstrLoopSound)
	{
		m_hsndLoop = PlayTheSound(m_hstrLoopSound, LTTRUE, LTTRUE, LTFALSE);

		LTFLOAT fDuration = 0.0f;
		g_pLTServer->GetSoundDuration(m_hsndLoop, &fDuration);
		LTFLOAT fNext = fDuration;
		g_pLTServer->SetNextUpdate(m_hObject, fNext);
	}
}

void TriggerSound::StopSounds()
{
	if (!m_hsndStart && !m_hsndLoop) return;

	if (m_hsndStart)
	{
		g_pLTServer->KillSound(m_hsndStart);
		m_hsndStart = LTNULL;
	}

	if (m_hsndLoop)
	{
		g_pLTServer->KillSound(m_hsndLoop);
		m_hsndLoop = LTNULL;
	}

	if (m_hstrStopSound)
	{
		PlayTheSound(m_hstrStopSound, LTFALSE, LTFALSE, LTFALSE);
	}
}

HLTSOUND TriggerSound::PlayTheSound(HSTRING hstrSound, LTBOOL bLoop, LTBOOL bGetHandle, LTBOOL bTime)
{
	if (!hstrSound) return LTNULL;

	PlaySoundInfo playSoundInfo;
	PLAYSOUNDINFO_INIT(playSoundInfo);

	playSoundInfo.m_dwFlags = PLAYSOUND_ATTACHED;
	if (bLoop)
	{
		playSoundInfo.m_dwFlags = PLAYSOUND_ATTACHED | PLAYSOUND_LOOP;
	}

	if (bGetHandle)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_GETHANDLE;
	}

	if (bTime)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_TIME | PLAYSOUND_TIMESYNC;
	}

	strncpy(playSoundInfo.m_szSoundName, g_pLTServer->GetStringData(hstrSound), _MAX_PATH);

	playSoundInfo.m_nPriority		= m_nPriority;
	playSoundInfo.m_fOuterRadius	= m_fOuterRadius;
	playSoundInfo.m_fInnerRadius	= m_fInnerRadius;

	if (m_fPitchShift > 0.0f)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_CTRL_PITCH;
		playSoundInfo.m_fPitchShift = m_fPitchShift;
	}

	if (m_nVolume < 100)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_CTRL_VOL;
		playSoundInfo.m_nVolume = m_nVolume;
	}
	else
	{
		playSoundInfo.m_nVolume = 100;
	}

	playSoundInfo.m_hObject = m_hObject;

	if (m_bAmbient)
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_AMBIENT;
	}
	else
	{
		playSoundInfo.m_dwFlags |= PLAYSOUND_3D;
	}

	DH_PlaySound(&playSoundInfo, 0);

	return playSoundInfo.m_hSound;
}

void TriggerSound::CacheFiles()
{
	ILTServer* pServerDE = g_pLTServer;
	if (!pServerDE) return;

	if (m_hstrStartSound)
	{
		char* pFile = pServerDE->GetStringData(m_hstrStartSound);
		if (pFile)
		{
			pServerDE->CacheFile(FT_SOUND, pFile);
		}
	}

	if (m_hstrLoopSound)
	{
		char* pFile = pServerDE->GetStringData(m_hstrLoopSound);
		if (pFile)
		{
			pServerDE->CacheFile(FT_SOUND, pFile);
		}
	}

	if (m_hstrStopSound)
	{
		char* pFile = pServerDE->GetStringData(m_hstrStopSound);
		if (pFile)
		{
			pServerDE->CacheFile(FT_SOUND, pFile);
		}
	}
}

void TriggerSound::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// By its members, because the offsets differ on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)(&m_dw60) - (uint8*)(&m_bSaveMark + 1));
	hWrite->WriteHString(m_hstrStartSound);
	hWrite->WriteHString(m_hstrLoopSound);
	hWrite->WriteHString(m_hstrStopSound);
}

void TriggerSound::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// By its members, because the offsets differ on x64
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)(&m_dw60) - (uint8*)(&m_bSaveMark + 1));
	hRead->ReadHStringFL(m_hstrStartSound);
	hRead->ReadHStringFL(m_hstrLoopSound);
	hRead->ReadHStringFL(m_hstrStopSound);

	// The handles saved raw are stale: restart whichever sound was playing.
	LTFLOAT fNextUpdate = 0.0f;

	if (m_hsndStart)
	{
		m_hsndStart = PlayTheSound(m_hstrStartSound, LTFALSE, LTTRUE, LTTRUE);

		LTFLOAT fDuration = 0.0f;
		g_pLTServer->GetSoundDuration(m_hsndStart, &fDuration);
		fNextUpdate = fDuration;
	}

	if (m_hsndLoop)
	{
		m_hsndLoop = PlayTheSound(m_hstrLoopSound, LTTRUE, LTTRUE, LTTRUE);

		LTFLOAT fDuration = 0.0f;
		g_pLTServer->GetSoundDuration(m_hsndLoop, &fDuration);
		if (fNextUpdate > fDuration)
		{
			fNextUpdate = fDuration;
		}
	}

	g_pLTServer->SetNextUpdate(m_hObject, fNextUpdate);
}
