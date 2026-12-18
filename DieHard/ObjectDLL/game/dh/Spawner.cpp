// Die Hard's copy of NOLF's Spawner.cpp, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : Spawner.cpp
//
// PURPOSE : Spawner class - implementation
//
// CREATED : 12/31/97
//
// ----------------------------------------------------------------------- //

#include "stdafx.h"
// DIEHARD: Die Hard's Spawner is declared below, with an inline constructor and InitialUpdate
#define __SPAWNER_H__
#include "ltengineobjects.h"

BaseClass *SpawnObject( char *pszSpawn, const LTVector& vPos, const LTRotation& rRot );

class Spawner : public BaseClass
{
	public :

		Spawner() : BaseClass(OT_NORMAL)
		{
			m_hstrDefaultSpawn = LTNULL;
			m_hstrSpawnSound = LTNULL;
			m_fSoundRadius = 500.0f;
		}
		virtual ~Spawner();

	protected :

        virtual uint32      EngineMessageFn(uint32 messageID, void *pData, LTFLOAT lData);
        virtual uint32      ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

	private :

        LTBOOL   ReadProp(ObjectCreateStruct *pData);
        LTBOOL   InitialUpdate()
		{
		    g_pLTServer->SetNextUpdate(m_hObject, (LTFLOAT)0.0f);
		    return LTTRUE;
		}
		void	CacheFiles();

		HSTRING		m_hstrDefaultSpawn;
		HSTRING		m_hstrSpawnSound;
        LTFLOAT      m_fSoundRadius;
};
#include "iltserver.h"
#include "MsgIds.h"
#include "SoundMgr.h"
#include "ObjectMsgs.h"
// What NOLF's stdafx.h declares on Windows, because elsewhere stdafx.h is MFCStub's
#include "ServerSoundMgr.h"

// DIEHARD: classes are looked up through Die Hard's own helper
HCLASS DH_GetClass(char* szClass);

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	SpawnObject
//
//	PURPOSE:	Spawns an object
//
// ----------------------------------------------------------------------- //

BaseClass *SpawnObject(char *pszSpawn, const LTVector& vPos, const LTRotation& rRot)
{
    if (!g_pLTServer || !pszSpawn) return LTNULL;

	// Pull the class name out of the spawn string...
	char* pszClassName = strtok(pszSpawn, " ");
    if (!pszClassName) return LTNULL;

    HCLASS hClass = DH_GetClass(pszClassName);
    if (!hClass) return LTNULL;

	ObjectCreateStruct theStruct;
	INIT_OBJECTCREATESTRUCT(theStruct);

	VEC_COPY(theStruct.m_Pos, vPos);
    theStruct.m_Rotation = rRot;

	// Set the string to be the rest of the string...
	char* pszProps = strtok(NULL, "");

	// Allocate an object...
    return (BaseClass *)g_pLTServer->CreateObjectProps(hClass, &theStruct, pszProps);
}

BEGIN_CLASS(Spawner)
	ADD_STRINGPROP( DefaultSpawn, "" )
	ADD_STRINGPROP( SpawnSound, "" )
	ADD_REALPROP( SoundRadius, 500.0f )
END_CLASS_DEFAULT(Spawner, BaseClass, NULL, NULL)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::Spawner
//
//	PURPOSE:	Initialize
//
// ----------------------------------------------------------------------- //


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::~Spawner
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

Spawner::~Spawner()
{
	if( m_hstrDefaultSpawn )
        g_pLTServer->FreeString( m_hstrDefaultSpawn );

	if( m_hstrSpawnSound )
        g_pLTServer->FreeString( m_hstrSpawnSound );
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: no PostPropRead and no save or load
uint32 Spawner::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_PRECREATE:
		{
			if (fData == PRECREATE_WORLDFILE)
			{
				ReadProp((ObjectCreateStruct*)pData);
			}
			break;
		}

		case MID_INITIALUPDATE:
		{
			InitialUpdate();
			CacheFiles();
			break;
		}

		default : break;
	}

	return BaseClass::EngineMessageFn(messageID, pData, fData);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::InitialUpdate
//
//	PURPOSE:	Do initial updating
//
// ----------------------------------------------------------------------- //


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::ReadProp
//
//	PURPOSE:	Reads properties from level info
//
// ----------------------------------------------------------------------- //

LTBOOL Spawner::ReadProp(ObjectCreateStruct *pStruct)
{
	GenericProp genProp;

    if ( g_pLTServer->GetPropGeneric( "DefaultSpawn", &genProp ) == LT_OK )
		if ( genProp.m_String[0] )
            m_hstrDefaultSpawn = g_pLTServer->CreateString( genProp.m_String );

    if ( g_pLTServer->GetPropGeneric( "SpawnSound", &genProp ) == LT_OK )
		if ( genProp.m_String[0] )
            m_hstrSpawnSound = g_pLTServer->CreateString( genProp.m_String );

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::PostPropRead
//
//	PURPOSE:	Modifies properties after reading from level info.
//
// ----------------------------------------------------------------------- //


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::ObjectMessageFn
//
//	PURPOSE:	Handle object-to-object messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: the trigger text arrives as an HSTRING, freed once copied
uint32 Spawner::ObjectMessageFn( HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead )
{
    LTVector vPos;
    LTRotation rRot;
	char szSpawn[501];

	switch( messageID )
	{
		case MID_TRIGGER:
		{
			szSpawn[0] = '\0';
			HSTRING hMsg = g_pLTServer->ReadFromMessageHString(hRead);
			if (!hMsg) break;

			const char* szMsg = g_pLTServer->GetStringData(hMsg);
			if (_stricmp(szMsg, "default") == 0)
			{
                szMsg = g_pLTServer->GetStringData(m_hstrDefaultSpawn);
			}

			strncpy( szSpawn, szMsg, 500 );
			g_pLTServer->FreeString(hMsg);

            g_pLTServer->GetObjectPos( m_hObject, &vPos );
            g_pLTServer->GetObjectRotation( m_hObject, &rRot );

			// Play spawn sound...

			if ( m_hstrSpawnSound )
			{
                char* pSound = g_pLTServer->GetStringData(m_hstrSpawnSound);
                g_pServerSoundMgr->PlaySoundFromPos(vPos, pSound, m_fSoundRadius, SOUNDPRIORITY_MISC_LOW);
            }

			SpawnObject( szSpawn, vPos, rRot );
			break;
		}

		default : break;
	}

	return BaseClass::ObjectMessageFn(hSender, messageID, hRead);
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Spawner::CacheFiles
//
//	PURPOSE:	Cache resources associated with this object
//
// ----------------------------------------------------------------------- //

void Spawner::CacheFiles()
{
    ILTServer* pServerDE = GetServerDE();
	if (!pServerDE) return;

    char* pFile = LTNULL;
	if (m_hstrSpawnSound)
	{
		pFile = pServerDE->GetStringData(m_hstrSpawnSound);
		if (pFile)
		{
			pServerDE->CacheFile(FT_SOUND, pFile);
		}
	}
}
