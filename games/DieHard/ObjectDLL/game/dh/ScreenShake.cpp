// Die Hard's copy of NOLF's ScreenShake.cpp, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : ScreenShake.cpp
//
// PURPOSE : ScreenShake class - implementation
//
// CREATED : 1/25/99
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard's headers only, so ServerSoundMgr.h is Die Hard's CServerSoundMgr.
// The class is declared below.
#include "dhbute.h"
#include "dhstdafx.h"
#include "ServerSoundMgr.h"
#include "iltserver.h"

// DIEHARD: NOLF's MsgIDs.h value, which Die Hard's Update sends too
#define MID_SHAKE_SCREEN			217
// Globals.h's
#define MAX_OBJECT_ARRAY_SIZE		32
LTBOOL IsPlayer(HOBJECT hObject);

const int c_nINFINITE_SHAKES = -1;
const LTFLOAT c_fENTIRE_LEVEL = -1.0f;

// DIEHARD: Die Hard's property reader
void SetPropSource(uint32 dwUserData);
void DH_GetPropHString(const char* pName, HSTRING* phStr);
void DH_GetPropLong(const char* pName, int* pVal);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
LTBOOL DH_GetPropVector(const char* pName, LTVector* pVal);

// DIEHARD: the player's client, read by name through CCharacter and CPlayerObj
#include "character_dh.h"
#include "playerobj_dh.h"
class DHShakePlayerObj : public CPlayerObj
{
public:
	HCLIENT GetClient() const { return m_hClient; }
};

// DIEHARD: Die Hard's ScreenShake derives from GameBase, not BaseClass.
// A byte marks the start of the raw save block, and trigger text comes through GameBase's TriggerMsg.
class ScreenShake : public GameBase
{
	public :

		ScreenShake();
		virtual ~ScreenShake();

	protected :

        virtual uint32  EngineMessageFn(uint32 messageID, void *pData, LTFLOAT lData);
        virtual uint32  ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
		{
			return GameBase::ObjectMessageFn(hSender, messageID, hRead);
		}
		virtual void	TriggerMsg(HOBJECT hSender, const char* szMsg);
        virtual void    Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void    Load(HMESSAGEREAD hRead, uint32 dwSaveFlags);

	private :

        LTBOOL   ReadProp(ObjectCreateStruct *pData);
        LTBOOL   InitialUpdate()
		{
			g_pLTServer->SetNextUpdate(m_hObject, 0.0f);

			return LTTRUE;
		}

		void	Update();
		void	CacheFiles();

		uint8		m_bSaveMark;
		HSTRING		m_hstrSound;
        LTFLOAT      m_fSoundRadius;
        LTVector     m_vAmount;
		int			m_nNumShakes;
        LTFLOAT      m_fAreaOfEffect;
        LTFLOAT      m_fFrequency;
		uint32		m_dw48;				// the raw save block ends here
};


BEGIN_CLASS(ScreenShake)
	ADD_VECTORPROP_VAL(Amount, 1.0f, 1.0f, 1.0f)
	ADD_LONGINTPROP(NumShakes, c_nINFINITE_SHAKES)
	ADD_REALPROP(Frequency, 1.0f)
	ADD_REALPROP_FLAG(AreaOfEffect, c_fENTIRE_LEVEL, PF_RADIUS)
	ADD_STRINGPROP_FLAG(ShakeSound, "", PF_FILENAME)
	ADD_REALPROP_FLAG(SoundRadius, 500.0f, PF_RADIUS)
END_CLASS_DEFAULT(ScreenShake, GameBase, NULL, NULL)


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::ScreenShake()
//
//	PURPOSE:	Initialize object
//
// ----------------------------------------------------------------------- //

ScreenShake::ScreenShake() : GameBase(OT_NORMAL)
{
	VEC_SET(m_vAmount, 1.0f, 1.0f, 1.0f);
	m_nNumShakes	= c_nINFINITE_SHAKES;
	m_fAreaOfEffect = c_fENTIRE_LEVEL;
	m_fFrequency	= 1.0f;
    m_hstrSound     = LTNULL;
	m_fSoundRadius	= 500.0f;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::~ScreenShake()
//
//	PURPOSE:	Deallocate object
//
// ----------------------------------------------------------------------- //

ScreenShake::~ScreenShake()
{
	if (m_hstrSound)
	{
        g_pLTServer->FreeString(m_hstrSound);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: properties on any PRECREATE but a savegame. Save and Load are GameBase's.
uint32 ScreenShake::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_UPDATE:
		{
			Update();
		}
		break;

		case MID_PRECREATE:
		{
			if (fData != PRECREATE_SAVEGAME)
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

		default : break;
	}


	return GameBase::EngineMessageFn(messageID, pData, fData);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::Update()
//
//	PURPOSE:	Update the object
//
// ----------------------------------------------------------------------- //

void ScreenShake::Update()
{
	if (--m_nNumShakes > 0)
	{
        g_pLTServer->SetNextUpdate(m_hObject, m_fFrequency);
	}

    LTVector vMyPos;
    g_pLTServer->GetObjectPos(m_hObject, &vMyPos);

	// Play sound...

	if (m_hstrSound)
	{
        char* pSound = g_pLTServer->GetStringData(m_hstrSound);
		g_pServerSoundMgr->PlaySoundFromPos(vMyPos, pSound, m_fSoundRadius, SOUNDPRIORITY_MISC_LOW);
	}

	// Time to shake.  Get all the players in the area of effect...

	ObjArray <HOBJECT, MAX_OBJECT_ARRAY_SIZE> objArray;
    g_pLTServer->FindNamedObjects("player", objArray);
	int numObjects = objArray.NumObjects();

	if (!numObjects) return;

	for (int i = 0; i < numObjects; i++)
	{
		HOBJECT hObject = objArray.GetObject(i);

		if (hObject && IsPlayer(hObject))
		{
			// Make sure object is in area of effect...

            LTVector vPlayerPos;
            g_pLTServer->GetObjectPos(hObject, &vPlayerPos);

			if (m_fAreaOfEffect == c_fENTIRE_LEVEL ||
				VEC_DIST(vPlayerPos, vMyPos) <= m_fAreaOfEffect)
			{
                DHShakePlayerObj* pPlayer = (DHShakePlayerObj*)g_pLTServer->HandleToObject(hObject);
				if (pPlayer)
				{
					HCLIENT hClient = pPlayer->GetClient();
					if (hClient)
					{
                        HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(hClient, MID_SHAKE_SCREEN);
                        g_pLTServer->WriteToMessageVector(hMessage, &m_vAmount);
                        g_pLTServer->EndMessage(hMessage);
					}
				}
			}
		}
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::ReadProp
//
//	PURPOSE:	Set property value
//
// ----------------------------------------------------------------------- //

// DIEHARD: through Die Hard's property reader
LTBOOL ScreenShake::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	DH_GetPropHString("ShakeSound", &m_hstrSound);
	DH_GetPropVector("Amount", &m_vAmount);
	DH_GetPropLong("NumShakes", &m_nNumShakes);
	DH_GetPropReal("Frequency", &m_fFrequency);
	DH_GetPropReal("AreaOfEffect", &m_fAreaOfEffect);
	DH_GetPropReal("SoundRadius", &m_fSoundRadius);

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::TriggerMsg
//
//	PURPOSE:	Handle trigger messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: NOLF's ObjectMessageFn MID_TRIGGER case, through GameBase's TriggerMsg
void ScreenShake::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (_stricmp(szMsg, "ON") == 0)
	{
        g_pLTServer->SetNextUpdate(m_hObject, 0.001f);
	}
	else if (_stricmp(szMsg, "OFF") == 0)
	{
        g_pLTServer->SetNextUpdate(m_hObject, 0.0f);
	}

	GameBase::TriggerMsg(hSender, szMsg);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::Save
//
//	PURPOSE:	Save the object
//
// ----------------------------------------------------------------------- //

// DIEHARD: the members raw, then the sound name
void ScreenShake::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// The block's size comes from its members, because the offsets move on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)&m_dw48 - (&m_bSaveMark + 1));
	hWrite->WriteHString(m_hstrSound);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::Load
//
//	PURPOSE:	Load the object
//
// ----------------------------------------------------------------------- //

void ScreenShake::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)&m_dw48 - (&m_bSaveMark + 1));
	hRead->ReadHStringFL(m_hstrSound);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScreenShake::CacheFiles
//
//	PURPOSE:	Cache resources used by the object
//
// ----------------------------------------------------------------------- //

void ScreenShake::CacheFiles()
{
    ILTServer* pServerDE = g_pLTServer;
	if (!pServerDE) return;

    char* pFile = LTNULL;
	if (m_hstrSound)
	{
		pFile = pServerDE->GetStringData(m_hstrSound);
		if (pFile)
		{
			pServerDE->CacheFile(FT_SOUND, pFile);
		}
	}
}
