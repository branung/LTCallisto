// Die Hard's copy of NOLF's ScaleSprite.cpp, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : ScaleSprite.cpp
//
// PURPOSE : ScaleSprite class - implementation
//
// CREATED : 12/07/97
//
// ----------------------------------------------------------------------- //

#include "dhstdafx.h"	// DIEHARD: Die Hard's headers only
#include "ScaleSprite.h"
#include "iltserver.h"

static LTVector s_vDH_Offset41Top(0.0f, 41.0f, 0.0f);

BEGIN_CLASS(ScaleSprite)
	ADD_DESTRUCTIBLE_AGGREGATE(PF_GROUP1, 0)
    ADD_BOOLPROP_FLAG(StartOn, LTTRUE, 0)
	ADD_STRINGPROP_FLAG(Filename, "", PF_FILENAME)
	ADD_STRINGPROP_FLAG(DamagedFilename, "", PF_FILENAME)
	ADD_STRINGPROP_FLAG(DestroyedFilename, "", PF_FILENAME)
	ADD_VECTORPROP_VAL_FLAG(Dims, 20.0f, 20.0f, 1.0f, PF_DIMS | PF_LOCALDIMS)
	ADD_COLORPROP(Color, 255.0f, 255.0f, 255.0f)
	ADD_REALPROP(Alpha, 1.0f)
	ADD_REALPROP(ScaleX, 0.5f)
	ADD_REALPROP(ScaleY, 0.5f)
	PROP_DEFINEGROUP(AdditionalFlags, PF_GROUP2)
        ADD_BOOLPROP_FLAG(FlushWithWorld, LTFALSE, PF_GROUP2)
        ADD_BOOLPROP_FLAG(Rotatable, LTFALSE, PF_GROUP2)
        ADD_BOOLPROP_FLAG(Glow, LTTRUE, PF_GROUP2)
        ADD_BOOLPROP_FLAG(ZBias, LTTRUE, PF_GROUP2)
        ADD_BOOLPROP_FLAG(Additive, LTTRUE, PF_GROUP2)
        ADD_BOOLPROP_FLAG(Multiply, LTFALSE, PF_GROUP2)
	ADD_LENSFLARE_PROPERTIES(PF_GROUP3)
	ADD_REALPROP(YRotUpdate, 0.1f)	// DIEHARD: the two last PropDefs
	ADD_REALPROP(YRot, 0.0f)
END_CLASS_DEFAULT(ScaleSprite, GameBase, NULL, NULL)


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::ScaleSprite
//
//	PURPOSE:	Initialize
//
// ----------------------------------------------------------------------- //

ScaleSprite::ScaleSprite() : GameBase(OT_SPRITE)
{
	VEC_SET(m_vScale, 1.0f, 1.0f, 1.0f);
	VEC_SET(m_vColor, 1.0f, 1.0f, 1.0f);
	m_fAlpha				= 1.0f;
    m_bFlushWithWorld       = LTFALSE;
    m_bRotatable            = LTFALSE;
    m_bStartOn              = LTTRUE;
	m_dwAdditionalFlags		= 0;
    m_hstrDamagedFile       = LTNULL;
    m_hstrDestroyedFile     = LTNULL;
	m_fYRotUpdate				= 0.1f;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::~ScaleSprite
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

ScaleSprite::~ScaleSprite()
{
	if (m_hstrDestroyedFile)
	{
        g_pLTServer->FreeString(m_hstrDestroyedFile);
	}

	if (m_hstrDamagedFile)
	{
        g_pLTServer->FreeString(m_hstrDamagedFile);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

// DIEHARD: handles only PRECREATE, UPDATE and INITIALUPDATE, because Save and Load moved.
// It reads properties on any PRECREATE but a savegame.
uint32 ScaleSprite::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
    uint32 dwRet;

	switch(messageID)
	{
		case MID_PRECREATE:
		{
			dwRet = GameBase::EngineMessageFn(messageID, pData, fData);
			if (fData != PRECREATE_SAVEGAME)
			{
				ReadProp((ObjectCreateStruct *)pData);
				PostPropRead((ObjectCreateStruct *)pData);
			}
			return dwRet;
		}
		break;

		case MID_UPDATE:
		{
			Update();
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
//	ROUTINE:	ScaleSprite::ObjectMessageFn
//
//	PURPOSE:	Handle object-to-object messages
//
// ----------------------------------------------------------------------- //

// A plain forwarder to GameBase
uint32 ScaleSprite::ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
{
	return GameBase::ObjectMessageFn(hSender, messageID, hRead);
}

// DIEHARD: Die Hard hands a trigger's text to GameBase's virtual TriggerMsg.
// Its visible user flag is bit 16, where NOLF's USRFLG_VISIBLE is bit 0.
void ScaleSprite::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	if (stricmp(szMsg, "DESTROY") == 0)
	{
		SetDestroyed();
	}
	else if (stricmp(szMsg, "DAMAGE") == 0)
	{
		SetDamaged();
	}
	else if (stricmp(szMsg, "ON") == 0)
	{
		if (m_hObject)
		{
            uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
            g_pLTServer->SetObjectFlags(m_hObject, dwFlags | FLAG_VISIBLE);

            uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
            g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags | 0x10000);
		}
	}
	else if (stricmp(szMsg, "OFF") == 0)
	{
		if (m_hObject)
		{
            uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);
            g_pLTServer->SetObjectFlags(m_hObject, dwFlags & ~FLAG_VISIBLE);

            uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
            g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags & ~0x10000);
		}
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::ReadProp()
//
//	PURPOSE:	Update Properties
//
// ----------------------------------------------------------------------- //

// DIEHARD: Die Hard reads properties through its own helpers instead of GetPropGeneric.
// It takes the sprite's file and scale from the create struct, and adds YRot and YRotUpdate.
void SetPropSource(uint32 dwSource);
LTBOOL GetPropString(const char* pName, char* pBuf);
void DH_GetPropHString(const char* pName, HSTRING* phStr);
LTBOOL DH_GetPropReal(const char* pName, LTFLOAT* pVal);
LTBOOL DH_GetPropVector(const char* pName, LTVector* pVal);
void DH_GetPropBool(const char* pName, LTBOOL* pVal);
LTBOOL DH_PropIsSet(const char* pName);

void ScaleSprite::ReadProp(ObjectCreateStruct *pStruct)
{
	if (pStruct->m_UserData) SetPropSource(pStruct->m_UserData);

	::GetLensFlareProperties(m_LensInfo);

	m_dwAdditionalFlags = 0;
	m_vScale = pStruct->m_Scale;

	GetPropString("Filename", pStruct->m_Filename);
	DH_GetPropHString("DamagedFilename", &m_hstrDamagedFile);
	DH_GetPropHString("DestroyedFilename", &m_hstrDestroyedFile);
	DH_GetPropReal("ScaleX", &m_vScale.x);
	DH_GetPropReal("ScaleY", &m_vScale.y);
	DH_GetPropReal("Alpha", &m_fAlpha);

	if (DH_GetPropVector("Color", &m_vColor))
	{
		VEC_MULSCALAR(m_vColor, m_vColor, 1.0f/255.0f);
	}

	DH_GetPropBool("Rotatable", &m_bRotatable);
	DH_GetPropBool("StartOn", &m_bStartOn);
	DH_GetPropBool("FlushWithWorld", &m_bFlushWithWorld);
	DH_GetPropReal("YRotUpdate", &m_fYRotUpdate);
	DH_GetPropBool("YRot", &m_bYRot);

	if (DH_PropIsSet("Glow"))
	{
		m_dwAdditionalFlags |= FLAG_GLOWSPRITE;
	}

	if (DH_PropIsSet("ZBias"))
	{
		m_dwAdditionalFlags |= FLAG_SPRITEBIAS;
	}

	if (DH_PropIsSet("Additive"))
	{
		pStruct->m_Flags2 |= FLAG2_ADDITIVE;
		pStruct->m_Flags  |= FLAG_FOGDISABLE;
	}

	if (DH_PropIsSet("Multiply"))
	{
		pStruct->m_Flags2 |= FLAG2_MULTIPLY;
		pStruct->m_Flags  |= FLAG_FOGDISABLE;
	}

	if (pStruct->m_UserData) SetPropSource(0);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::PostPropRead()
//
//	PURPOSE:	Finalize some data.
//
// ----------------------------------------------------------------------- //

void ScaleSprite::PostPropRead(ObjectCreateStruct *pStruct)
{
	if (pStruct)
	{
		pStruct->m_SkinName[0] = '\0';
		pStruct->m_NextUpdate = 0.1f;
		pStruct->m_Scale = m_vScale;

		pStruct->m_Flags |= (m_bStartOn != 0);	// DIEHARD: FLAG_VISIBLE from StartOn

		// Make sure the sprite is rotateable...

		if (m_bRotatable || m_bFlushWithWorld || m_bYRot)
		{
			pStruct->m_Flags |= FLAG_ROTATEABLESPRITE;
		}

		pStruct->m_Flags |= m_dwAdditionalFlags;
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::InitialUpdate
//
//	PURPOSE:	Do initial updating
//
// ----------------------------------------------------------------------- //

LTBOOL ScaleSprite::InitialUpdate()
{
    if (!m_hObject) return LTFALSE;

	// DIEHARD: shows a started sprite, and the first update is a fixed 0.001s
	if (m_bStartOn)
	{
		uint32 dwUsrFlags = g_pLTServer->GetObjectUserFlags(m_hObject);
		g_pLTServer->SetObjectUserFlags(m_hObject, dwUsrFlags | 0x10000);
	}

	SetNextUpdate(0.001f);

    g_pLTServer->SetObjectColor(m_hObject, m_vColor.x, m_vColor.y, m_vColor.z, m_fAlpha);

	if (m_LensInfo.bCreateSprite)
	{
		::BuildLensFlareSFXMessage(m_LensInfo, this);
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::Update
//
//	PURPOSE:	Do one update
//
// ----------------------------------------------------------------------- //

// DIEHARD: Update leaves turning a started sprite on to InitialUpdate.
// It aligns only a FlushWithWorld sprite, and otherwise spins a sprite that has a spin set.
// The player's view yaw
extern LTFLOAT g_fDHPlayerYaw;

LTBOOL ScaleSprite::Update()
{
    LTRotation rRot;

	if (m_bFlushWithWorld)
	{
		SetNextUpdate(0.0f);

	    LTVector vPos, vDir, vU, vR, vF;
	    g_pLTServer->GetObjectPos(m_hObject, &vPos);
	    g_pLTServer->GetObjectRotation(m_hObject, &rRot);
	    g_pLTServer->GetRotationVectors(&rRot, &vU, &vR, &vF);

		// Align the sprite to the surface directly behind the sprite
		// (i.e., opposite the forward vector)...

		VEC_NORM(vF);
		VEC_MULSCALAR(vDir, vF, -1.0f);


		// Determine where on the surface to place the sprite...

		IntersectInfo iInfo;
		IntersectQuery qInfo;

		VEC_COPY(qInfo.m_From, vPos);
		VEC_COPY(qInfo.m_Direction, vDir);
		qInfo.m_Flags	 = IGNORE_NONSOLID | INTERSECT_OBJECTS | INTERSECT_HPOLY;
        qInfo.m_FilterFn = LTNULL;

        if (g_pLTServer->CastRay(&qInfo, &iInfo))
		{
            LTVector vTemp;
			VEC_COPY(vPos, iInfo.m_Point);
			VEC_COPY(vDir, iInfo.m_Plane.m_Normal);

			// Place the sprite just above the surface...

			VEC_MULSCALAR(vTemp, vDir, 1.0f);
			VEC_ADD(vPos, vPos, vTemp);

            g_pLTServer->SetObjectPos(m_hObject, &vPos);
		}
	}
	else if (m_bYRot)
	{
		g_pLTServer->SetupEuler(&rRot, 0.0f, g_fDHPlayerYaw, 0.0f);
		g_pLTServer->SetObjectRotation(m_hObject, &rRot);
		SetNextUpdate(m_fYRotUpdate);
	}
	else
	{
		SetNextUpdate(0.0f);
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::SetDestroyed
//
//	PURPOSE:	Set to destroyed sprite
//
// ----------------------------------------------------------------------- //

void ScaleSprite::SetDestroyed()
{
	if (m_hstrDestroyedFile)
	{
        g_pLTServer->SetObjectFilenames(m_hObject, g_pLTServer->GetStringData(m_hstrDestroyedFile), "");
	}
	else
	{
        g_pLTServer->RemoveObject(m_hObject);
	}
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::SetDamaged
//
//	PURPOSE:	Set to damaged sprite
//
// ----------------------------------------------------------------------- //

void ScaleSprite::SetDamaged()
{
	if (!m_hstrDamagedFile) return;

    g_pLTServer->SetObjectFilenames(m_hObject, g_pLTServer->GetStringData(m_hstrDamagedFile), "");
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	ScaleSprite::CacheFiles
//
//	PURPOSE:	Cache resources associated with this object
//
// ----------------------------------------------------------------------- //

void ScaleSprite::CacheFiles()
{
    char* pFile = LTNULL;
	if (m_hstrDamagedFile)
	{
        pFile = g_pLTServer->GetStringData(m_hstrDamagedFile);
		if (pFile)
		{
            g_pLTServer->CacheFile(FT_SPRITE, pFile);
		}
	}

	if (m_hstrDestroyedFile)
	{
        pFile = g_pLTServer->GetStringData(m_hstrDestroyedFile);
		if (pFile)
		{
            g_pLTServer->CacheFile(FT_SPRITE, pFile);
		}
	}
}

// DIEHARD: Save and Load are GameBase's, then a raw block after the marker byte and the two file names
void ScaleSprite::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	GameBase::Save(hWrite, dwSaveFlags);
	// The block's size comes from its members, because the offsets move on x64
	hWrite->WriteRaw(&m_bSaveMark + 1, (uint8*)(&m_dwDH_a8) - (uint8*)(&m_bSaveMark + 1));
	hWrite->WriteHString(m_hstrDamagedFile);
	hWrite->WriteHString(m_hstrDestroyedFile);
}

void ScaleSprite::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	GameBase::Load(hRead, dwLoadFlags);
	// The block's size comes from its members, because the offsets move on x64
	hRead->ReadRawFL(&m_bSaveMark + 1, (uint8*)(&m_dwDH_a8) - (uint8*)(&m_bSaveMark + 1));
	hRead->ReadHStringFL(m_hstrDamagedFile);
	hRead->ReadHStringFL(m_hstrDestroyedFile);
}

// DIEHARD: a property list item's value as a truth value, inline at each use
inline LTBOOL DH_SpritePropBool(DHPropItem* pItem)
{
	switch (pItem->m_eType)
	{
		case 5: return pItem->m_nInt != 0;
		case 6: return pItem->m_fReal != 0.0f;
		case 7: return pItem->m_dwUint;
	}
	return LTFALSE;
}

// DIEHARD: the script's named properties. The ones used at creation are ignored.
// YRot and YRotUpdate set the spin, and Glow and ZBias set object flags 0x20 and 4 and never clear them.
// Color, Alpha, ScaleX and ScaleY change the sprite at once.
LTBOOL ScaleSprite::DH_SetProps(DHPropList* pPropList)
{
	int nCount = pPropList->GetCount();
	for (int i=0; i < nCount; i++)
	{
		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;
		const char* szName = pItem->m_szName;

		if (!_stricmp(szName, "Filename") ||
			!_stricmp(szName, "Rotatable") ||
			!_stricmp(szName, "FlushWithWorld") ||
			!_stricmp(szName, "Additive") ||
			!_stricmp(szName, "Multiply") ||
			!_stricmp(szName, "DamagedFilename") ||
			!_stricmp(szName, "DestroyedFilename"))
		{
			continue;
		}

		if (!_stricmp(szName, "YRot"))
		{
			m_bYRot = DH_SpritePropBool(pItem);
			continue;
		}

		if (!_stricmp(szName, "YRotUpdate"))
		{
			m_fYRotUpdate = pItem->GetReal();
			continue;
		}

		if (!_stricmp(szName, "Glow"))
		{
			LTBOOL bGlow = DH_SpritePropBool(pItem);
			g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) | (bGlow ? 0x20 : 0));
			continue;
		}

		if (!_stricmp(szName, "ZBias"))
		{
			LTBOOL bZBias = DH_SpritePropBool(pItem);
			g_pLTServer->SetObjectFlags(m_hObject, g_pLTServer->GetObjectFlags(m_hObject) | (bZBias ? 4 : 0));
			continue;
		}

		if (!_stricmp(szName, "Color"))
		{
			m_vColor = pItem->m_vVec;
			g_pLTServer->SetObjectColor(m_hObject, m_vColor.x, m_vColor.y, m_vColor.z, m_fAlpha);
			continue;
		}

		if (!_stricmp(szName, "Alpha"))
		{
			m_fAlpha = pItem->GetReal();
			g_pLTServer->SetObjectColor(m_hObject, m_vColor.x, m_vColor.y, m_vColor.z, m_fAlpha);
			continue;
		}

		if (!_stricmp(szName, "ScaleX"))
		{
			m_vScale.x = pItem->GetReal();
			g_pLTServer->ScaleObject(m_hObject, &m_vScale);
			continue;
		}

		if (!_stricmp(szName, "ScaleY"))
		{
			m_vScale.y = pItem->GetReal();
			g_pLTServer->ScaleObject(m_hObject, &m_vScale);
		}
	}

	return GameBase::DH_SetProps(pPropList);
}

// DIEHARD: called by the fire, sets the alpha and the color with it
void ScaleSprite::DH_SetAlpha(LTFLOAT fAlpha)
{
	m_fAlpha = fAlpha;
	g_pLTServer->SetObjectColor(m_hObject, m_vColor.x, m_vColor.y, m_vColor.z, fAlpha);
}
