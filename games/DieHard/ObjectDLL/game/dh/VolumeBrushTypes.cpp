// Die Hard's copy of NOLF's VolumeBrushTypes.cpp, with changes marked DIEHARD:
// The property arrays except Ice's are generated in props_dh.cpp.

// ----------------------------------------------------------------------- //
//
// MODULE  : VolumeBrushTypes.cpp
//
// PURPOSE : VolumeBrushTypes implementation
//
// CREATED : 2/16/98
//
// ----------------------------------------------------------------------- //

#include "dhstdafx.h"	// DIEHARD: Die Hard's GameBase.h ahead of NOLF's
#include "VolumeBrushTypes.h"
#include "SFXMsgIds.h"

// DIEHARD: no LiquidFilterFn.

BEGIN_CLASS(Water)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "Spr\\spr0001.spr", PF_GROUP1 | PF_FILENAME)
    ADD_COLORPROP_FLAG(SurfaceColor1, 255.0f, 255.0f, 255.0f, PF_GROUP1)
    ADD_COLORPROP_FLAG(SurfaceColor2, 255.0f, 255.0f, 255.0f, PF_GROUP1)
	ADD_REALPROP_FLAG(Viscosity, 0.035f, 0)
	ADD_REALPROP_FLAG(Damage, 0.0f, PF_HIDDEN)
 	ADD_STRINGPROP_FLAG(DamageType, "UNSPECIFIED", PF_STATICLIST | PF_HIDDEN)
 	ADD_STRINGPROP_FLAG(SoundFilter, "Underwater", PF_STATICLIST)
	ADD_COLORPROP_FLAG(TintColor, 0.0f, 127.0f, 178.5f, 0)
END_CLASS_DEFAULT(Water, VolumeBrush, NULL, NULL)

// DIEHARD: new.
BEGIN_CLASS(ElevatorVB)
    ADD_BOOLPROP(UsedForAI, LTTRUE)
    ADD_BOOLPROP(UsedForPlayer, LTTRUE)
	ADD_STRINGPROP_FLAG(TrackObject, "", PF_OBJECTLINK)
	ADD_VECTORPROP(TrackOffset)
END_CLASS_DEFAULT(ElevatorVB, VolumeBrush, NULL, NULL)

// ReadProp's TrackObject buffer
static char s_szTrackObject[1024];

// FindNamedObject, from serverutilities_dh.cpp
LTRESULT FindNamedObject(const char* szName, HOBJECT & hObj, LTBOOL bMultipleOkay);

// What a property list item says as a bool (as the player's DH_SetProps).
static inline LTBOOL DH_PropItemBool(DHPropItem* pItem)
{
	switch (pItem->m_eType)
	{
		case 5: return pItem->m_nInt != 0;
		case 6: return pItem->m_fReal != 0.0f;
		case 7: return pItem->m_dwUint;
	}
	return LTFALSE;
}

void ElevatorVB::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	VolumeBrush::Save(hWrite, dwSaveFlags);

	// The block's size comes from its members, because the offsets move on x64
	hWrite->WriteRaw(&m_bf8 + 1, (uint8*)(&m_dw110) - (uint8*)(&m_bf8 + 1));
	hWrite->WriteObject(m_hTrackObject);
}

void ElevatorVB::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	VolumeBrush::Load(hRead, dwLoadFlags);

	// The block's size comes from its members, because the offsets move on x64
	hRead->ReadRawFL(&m_bf8 + 1, (uint8*)(&m_dw110) - (uint8*)(&m_bf8 + 1));
	hRead->ReadObjectFL(m_hTrackObject);
}

LTBOOL ElevatorVB::DH_SetProps(DHPropList* pPropList)
{
	int nCount = pPropList->GetCount();

	for (int i = 0; i < nCount; i++)
	{
		DHPropItem* pItem = pPropList->GetItem(i);
		if (!pItem) continue;

		char* szName = pItem->m_szName;

		if (_stricmp(szName, "TrackObject") == 0)
		{
			FindNamedObject(pItem->GetString(), m_hTrackObject, LTFALSE);
		}
		else if (_stricmp(szName, "TrackOffset") == 0)
		{
			m_vTrackOffset = pItem->m_vVec;
		}
		else if (_stricmp(szName, "UsedForAI") == 0)
		{
			m_dwUsedFlags &= ~1;
			m_dwUsedFlags |= (DH_PropItemBool(pItem) != 0);
		}
		else if (_stricmp(szName, "UsedForPlayer") == 0)
		{
			m_dwUsedFlags &= ~2;
			m_dwUsedFlags |= DH_PropItemBool(pItem) ? 2 : 0;
		}
	}

	return GameBase::DH_SetProps(pPropList);
}

LTBOOL ElevatorVB::GetStandPos(HOBJECT hObj, IntersectInfo* pInfo)
{
	if (!m_hTrackObject || !(m_dwUsedFlags & 1)) return LTFALSE;

	LTVector vTrackPos;
	g_pLTServer->GetObjectPos(m_hTrackObject, &vTrackPos);

	LTVector vPos;
	g_pLTServer->GetObjectPos(hObj, &vPos);

	LTVector vDims;
	g_pLTServer->GetObjectDims(hObj, &vDims);

	LTFLOAT fY = vTrackPos.y + m_vTrackOffset.y;
	LTFLOAT fFeet = vPos.y - vDims.y;
	LTFLOAT fDist = (LTFLOAT)fabs(fY - fFeet);
	if (fDist < 50.0f)
	{
		pInfo->m_hObject = m_hTrackObject;
		pInfo->m_Point.x = vPos.x;
		pInfo->m_Point.y = fY + 0.1f;
		pInfo->m_Point.z = vPos.z;
		return LTTRUE;
	}

	return LTFALSE;
}

void ElevatorVB::ReadProp(ObjectCreateStruct *pStruct)
{
	if (!pStruct) return;

	VolumeBrush::ReadProp(pStruct);

	m_dwUsedFlags = 0xffffffff;

	LTBOOL bVal = LTFALSE;
	g_pLTServer->GetPropBool("UsedForAI", &bVal);
	if (!bVal) m_dwUsedFlags &= ~1;

	g_pLTServer->GetPropBool("UsedForPlayer", &bVal);
	if (!bVal) m_dwUsedFlags &= ~2;

	g_pLTServer->GetPropString("TrackObject", s_szTrackObject, sizeof(s_szTrackObject));
	if (s_szTrackObject[0])
	{
		FindNamedObject(s_szTrackObject, m_hTrackObject, LTFALSE);
	}

	g_pLTServer->GetPropVector("TrackOffset", &m_vTrackOffset);
}

BEGIN_CLASS(Ice)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 255.0f, 255.0f, 255.0f, PF_GROUP1)
    ADD_COLORPROP_FLAG(SurfaceColor2, 255.0f, 255.0f, 255.0f, PF_GROUP1)
	ADD_REALPROP_FLAG(Friction, 0.0f, 0)
	ADD_REALPROP_FLAG(Damage, 0.0f, PF_HIDDEN)
 	ADD_STRINGPROP_FLAG(DamageType, "UNSPECIFIED", PF_STATICLIST | PF_HIDDEN)
END_CLASS_DEFAULT(Ice, VolumeBrush, NULL, NULL)

BEGIN_CLASS(CorrosiveFluid)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "Spr\\spr0001.spr", PF_GROUP1 | PF_FILENAME)
    ADD_COLORPROP_FLAG(SurfaceColor1, 255.0f, 255.0f, 255.0f, PF_GROUP1)
    ADD_COLORPROP_FLAG(SurfaceColor2, 255.0f, 255.0f, 255.0f, PF_GROUP1)
	ADD_REALPROP_FLAG(Viscosity, 0.035f, 0)
	ADD_REALPROP_FLAG(Damage, 5.0f, 0)
 	ADD_STRINGPROP_FLAG(DamageType, "BURN", PF_STATICLIST | PF_HIDDEN)
 	ADD_STRINGPROP_FLAG(SoundFilter, "Underwater", PF_STATICLIST)
	ADD_COLORPROP_FLAG(TintColor, 76.5f, 102.0f, 0.0f, 0)
END_CLASS_DEFAULT(CorrosiveFluid, VolumeBrush, NULL, NULL)

BEGIN_CLASS(FreezingWater)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "Spr\\spr0001.spr", PF_GROUP1 | PF_FILENAME)
    ADD_COLORPROP_FLAG(SurfaceColor1, 255.0f, 255.0f, 255.0f, PF_GROUP1)
    ADD_COLORPROP_FLAG(SurfaceColor2, 255.0f, 255.0f, 255.0f, PF_GROUP1)
	ADD_REALPROP_FLAG(Viscosity, 0.035f, 0)
	ADD_REALPROP_FLAG(Damage, 10.0f, 0)
 	ADD_STRINGPROP_FLAG(DamageType, "FREEZE", PF_STATICLIST | PF_HIDDEN)
 	ADD_STRINGPROP_FLAG(SoundFilter, "Underwater", PF_STATICLIST)
	ADD_COLORPROP_FLAG(TintColor, 0.0f, 127.0f, 178.5f, 0)
    ADD_COLORPROP_FLAG(LightAdd, 25.5f, 25.5f, 25.5f, 0)
END_CLASS_DEFAULT(FreezingWater, VolumeBrush, NULL, NULL)

BEGIN_CLASS(PoisonGas)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_VECTORPROP_VAL_FLAG(Current, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 5.0f, 0)
 	ADD_STRINGPROP_FLAG(DamageType, "POISON", PF_STATICLIST | PF_HIDDEN)
	ADD_COLORPROP_FLAG(TintColor, 255.0f, 255.0f, 76.7f, 0)
END_CLASS_DEFAULT(PoisonGas, VolumeBrush, NULL, NULL)

BEGIN_CLASS(Electricity)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_VECTORPROP_VAL_FLAG(Current, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 20.0f, 0)
 	ADD_STRINGPROP_FLAG(DamageType, "ELECTROCUTE", PF_STATICLIST | PF_HIDDEN)
    ADD_COLORPROP_FLAG(LightAdd, 25.5f, 25.5f, 25.5f, 0)
END_CLASS_DEFAULT(Electricity, VolumeBrush, NULL, NULL)

BEGIN_CLASS(EndlessFall)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 100000000.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(DamageType, "ENDLESS FALL", PF_STATICLIST | PF_HIDDEN)
END_CLASS_DEFAULT(EndlessFall, VolumeBrush, NULL, NULL)

BEGIN_CLASS(Wind)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 0.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(DamageType, "UNSPECIFIED", PF_STATICLIST | PF_HIDDEN)
	ADD_REALPROP_FLAG(Friction, 0.0f, 0)
END_CLASS_DEFAULT(Wind, VolumeBrush, NULL, NULL)

BEGIN_CLASS(ColdAir)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 5.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(DamageType, "FREEZE", PF_STATICLIST | PF_HIDDEN)
END_CLASS_DEFAULT(ColdAir, VolumeBrush, NULL, NULL)

BEGIN_CLASS(Filter)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 0.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(DamageType, "UNSPECIFIED", PF_STATICLIST | PF_HIDDEN)
	ADD_REALPROP_FLAG(Friction, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Viscosity, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Visible, 0, PF_HIDDEN)
	ADD_VECTORPROP_VAL_FLAG(Current, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	ADD_COLORPROP_FLAG(TintColor, 255.0f, 255.0f, 255.0f, PF_HIDDEN)
    ADD_COLORPROP_FLAG(LightAdd, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	PROP_DEFINEGROUP(SurfaceStuff, PF_GROUP1 | PF_HIDDEN)
	PROP_DEFINEGROUP(FogStuff, PF_GROUP2 | PF_HIDDEN)
END_CLASS_DEFAULT(Filter, VolumeBrush, NULL, NULL)

BEGIN_CLASS(SafteyNet)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 0.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(DamageType, "UNSPECIFIED", PF_STATICLIST | PF_HIDDEN)
	ADD_REALPROP_FLAG(Friction, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Viscosity, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Visible, 0, PF_HIDDEN)
	ADD_VECTORPROP_VAL_FLAG(Current, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	ADD_COLORPROP_FLAG(TintColor, 255.0f, 255.0f, 255.0f, PF_HIDDEN)
    ADD_COLORPROP_FLAG(LightAdd, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	PROP_DEFINEGROUP(SurfaceStuff, PF_GROUP1 | PF_HIDDEN)
	PROP_DEFINEGROUP(FogStuff, PF_GROUP2 | PF_HIDDEN)
END_CLASS_DEFAULT(SafteyNet, VolumeBrush, NULL, NULL)

BEGIN_CLASS(Ladder)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_VECTORPROP_VAL_FLAG(Current, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Viscosity, 0.4f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 0.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(DamageType, "UNSPECIFIED", PF_STATICLIST | PF_HIDDEN)
	ADD_CHROMAKEY_FLAG(FALSE, 0)
END_CLASS_DEFAULT(Ladder, VolumeBrush, NULL, NULL)

// DIEHARD: Ladder::UpdatePhysics is empty

BEGIN_CLASS(Weather)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_BOOLPROP_FLAG(ShowSurface, LTFALSE, PF_GROUP1 | PF_HIDDEN)
    ADD_STRINGPROP_FLAG(SpriteSurfaceName, "", PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor1, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_COLORPROP_FLAG(SurfaceColor2, 0.0f, 0.0f, 0.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMin, 15.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleMax, 25.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(XScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
    ADD_REALPROP_FLAG(YScaleDuration, 10.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceHeight, 5.0f, PF_GROUP1 | PF_HIDDEN)
	ADD_REALPROP_FLAG(SurfaceAlpha, 0.7f, PF_GROUP1 | PF_HIDDEN)
	ADD_LONGINTPROP_FLAG(NumSurfacePolies, 160, PF_GROUP1 | PF_HIDDEN)
	ADD_VECTORPROP_VAL_FLAG(Current, 0.0f, 0.0f, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Viscosity, 0.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Friction, 1.0f, PF_HIDDEN)
	ADD_REALPROP_FLAG(Damage, 0.0f, PF_HIDDEN)
	ADD_STRINGPROP_FLAG(DamageType, "UNSPECIFIED", PF_STATICLIST | PF_HIDDEN)
	ADD_REALPROP_FLAG(FogFarZ, 1500.0f, PF_GROUP2)
	ADD_REALPROP_FLAG(FogNearZ, -500.0f, PF_GROUP2)
	ADD_COLORPROP_FLAG(FogColor, 192.0f, 192.0f, 192.0f, PF_GROUP2)
	ADD_REALPROP_FLAG(MaxViewDistance, 1000.0f, 0)
	PROP_DEFINEGROUP(RainProperties, PF_GROUP3)
        ADD_BOOLPROP_FLAG(LightRain, LTFALSE, PF_GROUP3)
        ADD_BOOLPROP_FLAG(NormalRain, LTTRUE, PF_GROUP3)
        ADD_BOOLPROP_FLAG(HeavyRain, LTFALSE, PF_GROUP3)
	PROP_DEFINEGROUP(SnowProperties, PF_GROUP4)
        ADD_BOOLPROP_FLAG(LightSnow, LTFALSE, PF_GROUP4)
        ADD_BOOLPROP_FLAG(NormalSnow, LTTRUE, PF_GROUP4)
        ADD_BOOLPROP_FLAG(HeavySnow, LTFALSE, PF_GROUP4)
END_CLASS_DEFAULT(Weather, VolumeBrush, NULL, NULL)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Weather::ReadProp
//
//	PURPOSE:	Set property value
//
// ----------------------------------------------------------------------- //

void Weather::ReadProp(ObjectCreateStruct *pStruct)
{
	if (!pStruct) return;

	VolumeBrush::ReadProp(pStruct);

	m_dwWeatherFlags = 0;

    LTBOOL bVal = LTFALSE;
    g_pLTServer->GetPropBool("LightRain", &bVal);
	if (bVal) m_dwWeatherFlags |= WFLAG_LIGHT_RAIN;

    g_pLTServer->GetPropBool("NormalRain", &bVal);
	if (bVal) m_dwWeatherFlags |= WFLAG_NORMAL_RAIN;

    g_pLTServer->GetPropBool("HeavyRain", &bVal);
	if (bVal) m_dwWeatherFlags |= WFLAG_HEAVY_RAIN;

    g_pLTServer->GetPropBool("LightSnow", &bVal);
	if (bVal) m_dwWeatherFlags |= WFLAG_LIGHT_SNOW;

    g_pLTServer->GetPropBool("NormalSnow", &bVal);
	if (bVal) m_dwWeatherFlags |= WFLAG_NORMAL_SNOW;

    g_pLTServer->GetPropBool("HeavySnow", &bVal);
	if (bVal) m_dwWeatherFlags |= WFLAG_HEAVY_SNOW;

    g_pLTServer->GetPropReal("MaxViewDistance", &m_fViewDist);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	Weather::CreateSpecialFXMsg()
//
//	PURPOSE:	Add Weather specific data to the special fx message
//
// ----------------------------------------------------------------------- //

void Weather::WriteSFXMsg(HMESSAGEWRITE hMessage)
{
	m_nSfxMsgId = 0x1b;	// DIEHARD: SFX_WEATHER_ID is 0x1b

	VolumeBrush::WriteSFXMsg(hMessage);

	// Add weather specific data to the special fx message...

    g_pLTServer->WriteToMessageDWord(hMessage, m_dwWeatherFlags);
    g_pLTServer->WriteToMessageFloat(hMessage, m_fViewDist);
}


// DIEHARD: GameBase's virtuals, and one raw block more
void Weather::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	VolumeBrush::Save(hWrite, dwSaveFlags);
	// The block's size comes from its members, because the offsets move on x64
	hWrite->WriteRaw(&m_bf8 + 1, (uint8*)(&m_dw104) - (uint8*)(&m_bf8 + 1));
}

void Weather::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	VolumeBrush::Load(hRead, dwLoadFlags);
	// The block's size comes from its members, because the offsets move on x64
	hRead->ReadRawFL(&m_bf8 + 1, (uint8*)(&m_dw104) - (uint8*)(&m_bf8 + 1));
}

void DHPort_ReadVolume(void* pObject, DHPortVolumeCopy* pOut)
{
	VolumeBrush* pVolume = (VolumeBrush*)pObject;
	pOut->m_dwUsedFlags		= pVolume->DHPort_UsedFlags();
	pOut->m_vCurrent		= pVolume->GetCurrent();
	pOut->m_fViscosity		= pVolume->GetViscosity();
	pOut->m_fFriction		= pVolume->GetFriction();
	pOut->m_fGravity		= pVolume->GetGravity();
	pOut->m_eContainerCode	= (int)pVolume->GetCode();
	pOut->m_bHidden			= pVolume->GetHidden();
	pOut->m_vFogColor		= pVolume->DHPort_LadderDir();
	pOut->m_hDH108			= LTNULL;
	pOut->m_vDHfc.Init();
	if (pOut->m_eContainerCode == 0xf)
	{
		pOut->m_hDH108	= ((ElevatorVB*)pVolume)->DHPort_TrackObject();
		pOut->m_vDHfc	= ((ElevatorVB*)pVolume)->DHPort_TrackOffset();
	}
}
