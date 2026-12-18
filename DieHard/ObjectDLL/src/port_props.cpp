// Die Hard's property reader. Every reader asks the property source first, if one is set (a
// script's or a spawner's own list, port_proplist.cpp), and otherwise the engine's
// GetPropGeneric. A property the list holds is answered from the list and never from the
// engine. A reader answers whether it found the property, and several units declare one with
// a void return, which the linker binds to the same body below. The source arrives as the low
// half of the list's address, which DHPort_FindPropList turns back into the list.

#include "dh_port.h"
#include "proplist_dh.h"

#include <stdlib.h>
#include <string.h>

class DHPropItem;
class DHPropList;
DHPropList *DHPort_FindPropList(uint32 dwLow);
int DH_GetDifficulty();

// The list's own lookup, whose items have DHPropValue's layout
class DHPropList
{
public:
	int GetCount();
	DHPropItem* GetItem(int i);
	DHPropItem* Find(const char* szName);
};

namespace
{
	DHPropList *s_pSource = LTNULL;

	const DHPropValue *FromSource(const char *pName)
	{
		return s_pSource ? (const DHPropValue *)s_pSource->Find(pName) : LTNULL;
	}

	bool Generic(const char *pName, GenericProp &gp)
	{
		memset(&gp, 0, sizeof(gp));
		return g_pLTServer->GetPropGeneric(pName, &gp) == LT_OK;
	}

	// A value as text. Integers are formatted
	// into one shared buffer; a float or a vector has no text.
	const char *Text(const DHPropValue *pV)
	{
		static char s_szBuf[64];
		switch (pV->m_eType)
		{
			case 5: _itoa(pV->m_nInt, s_szBuf, 10); return s_szBuf;
			case 7: _ultoa(pV->m_dwUint, s_szBuf, 10); return s_szBuf;
		}
		if (pV->m_szString)
			return pV->m_szString;
		strcpy(s_szBuf, "bad_code_or_script_string");
		return s_szBuf;
	}

	// The integer reading two readers share
	int Integer(const DHPropValue *pV)
	{
		switch (pV->m_eType)
		{
			case 5: return pV->m_nInt;
			case 6: return (int)pV->m_fReal;
			case 7: return (int)pV->m_dwUint;
		}
		return 0;
	}

	// The truth reading two readers share
	LTBOOL Truth(const DHPropValue *pV)
	{
		switch (pV->m_eType)
		{
			case 5: return pV->m_nInt != 0;
			case 6: return pV->m_fReal != 0.0f;
			case 7: return pV->m_dwUint;
		}
		return LTFALSE;
	}
}

void SetPropSource(uint32 dwSource)
{
	s_pSource = dwSource ? DHPort_FindPropList(dwSource) : LTNULL;
	if (dwSource && !s_pSource && g_pLTServer)
		g_pLTServer->CPrint("DIEHARD PORT: a property source names no live list (%08x)", dwSource);
}

// Found in the source, or by the engine
LTBOOL DH_PropExists(const char *pName)
{
	if (FromSource(pName))
		return LTTRUE;
	GenericProp gp;
	return Generic(pName, gp) ? LTTRUE : LTFALSE;
}

// An empty string counts as absent and clears the buffer
LTBOOL GetPropString(const char *pName, char *pBuf)
{
	const char *pText = LTNULL;
	GenericProp gp;
	if (const DHPropValue *pV = FromSource(pName))
		pText = Text(pV);
	else if (Generic(pName, gp))
		pText = gp.m_String;
	else
		return LTFALSE;

	if (!pText[0])
	{
		pBuf[0] = 0;
		return LTFALSE;
	}
	strcpy(pBuf, pText);
	return LTTRUE;
}

// The long, answering whether it is nonzero
LTBOOL DH_GetPropLongValue(const char *pName, int *pVal)
{
	GenericProp gp;
	if (const DHPropValue *pV = FromSource(pName))
		*pVal = Integer(pV);
	else if (Generic(pName, gp))
		*pVal = gp.m_Long;
	else
		return LTFALSE;
	return *pVal != 0;
}
void DH_GetPropLong(const char *pName, int *pVal) { DH_GetPropLongValue(pName, pVal); }

// A nonempty string becomes an HSTRING, else NULL
LTBOOL DH_GetPropHString(const char *pName, HSTRING *phStr)
{
	const char *pText = LTNULL;
	GenericProp gp;
	if (const DHPropValue *pV = FromSource(pName))
		pText = Text(pV);
	else if (Generic(pName, gp))
		pText = gp.m_String;

	if (pText && pText[0])
	{
		*phStr = g_pLTServer->CreateString(const_cast<char *>(pText));
		return LTTRUE;
	}
	*phStr = LTNULL;
	return LTFALSE;
}

// A vector in the list is one value per difficulty: the
// component the game's difficulty names.
LTBOOL DH_GetPropRealValue(const char *pName, LTFLOAT *pVal)
{
	GenericProp gp;
	if (const DHPropValue *pV = FromSource(pName))
	{
		switch (pV->m_eType)
		{
			case 1: *pVal = (&pV->m_vVec.x)[DH_GetDifficulty()]; break;
			case 5: *pVal = (LTFLOAT)pV->m_nInt; break;
			case 6: *pVal = pV->m_fReal; break;
			case 7: *pVal = (LTFLOAT)pV->m_dwUint; break;
			default: *pVal = 0.0f; break;
		}
		return LTTRUE;
	}
	if (!Generic(pName, gp))
		return LTFALSE;
	*pVal = gp.m_Float;
	return LTTRUE;
}
// LTBOOL, as every caller declares it, because MSVC mangles the return type
LTBOOL DH_GetPropReal(const char *pName, LTFLOAT *pVal) { return DH_GetPropRealValue(pName, pVal); }

LTBOOL DH_GetPropVector(const char *pName, LTVector *pVal)
{
	GenericProp gp;
	if (const DHPropValue *pV = FromSource(pName))
		*pVal = pV->m_vVec;
	else if (Generic(pName, gp))
		*pVal = gp.m_Vec;
	else
		return LTFALSE;
	return LTTRUE;
}

// The bool, answered as well, and nothing written when absent
LTBOOL DH_GetPropBool(const char *pName, LTBOOL *pVal)
{
	GenericProp gp;
	if (const DHPropValue *pV = FromSource(pName))
		*pVal = Truth(pV);
	else if (Generic(pName, gp))
		*pVal = gp.m_Bool ? LTTRUE : LTFALSE;
	else
		return LTFALSE;
	return *pVal;
}

// A list value's rotation is its four rotation dwords
void DH_GetPropRotation(const char *pName, LTRotation *pVal)
{
	GenericProp gp;
	if (const DHPropValue *pV = FromSource(pName))
		memcpy(pVal, pV->m_dw2c, sizeof(pV->m_dw2c));
	else if (Generic(pName, gp))
		*pVal = gp.m_Rotation;
}

// Reads the long as DH_GetPropLongValue does. Both callers pass a uint8*, and retail's
// four byte store overwrote the three bytes after the field, so here only the byte is
// written. LTBOOL, because MSVC bound a void declared camera call to a stub.
LTBOOL DH_GetPropByte(const char *pName, uint8 *pVal)
{
	int nVal = 0;
	LTBOOL bFound = DH_GetPropLongValue(pName, &nVal);
	*pVal = (uint8)nVal;
	return bFound;
}

// Set means found and nonzero
LTBOOL DH_PropIsSet(const char *pName)
{
	if (const DHPropValue *pV = FromSource(pName))
		return Truth(pV);
	GenericProp gp;
	if (!Generic(pName, gp))
		return LTFALSE;
	return gp.m_Bool ? LTTRUE : LTFALSE;
}

// The other names and return types Die Hard's units declare for these, bound
// to the bodies above. x64 has one calling convention, so a void declared
// caller of an LTBOOL body is sound.
#ifdef _MSC_VER
#pragma comment(linker, "/ALTERNATENAME:?DH_SetPropSource@@YAXI@Z=?SetPropSource@@YAXI@Z")
#pragma comment(linker, "/ALTERNATENAME:?DH_GetPropString@@YAIPEBDPEAD@Z=?GetPropString@@YAIPEBDPEAD@Z")
#pragma comment(linker, "/ALTERNATENAME:?DH_GetPropHString@@YAXPEBDPEAPEAUHSTRING_t@@@Z=?DH_GetPropHString@@YAIPEBDPEAPEAUHSTRING_t@@@Z")
#pragma comment(linker, "/ALTERNATENAME:?DH_GetPropBool@@YAXPEBDPEAI@Z=?DH_GetPropBool@@YAIPEBDPEAI@Z")
#pragma comment(linker, "/ALTERNATENAME:?DH_GetPropByte@@YAXPEBDPEAE@Z=?DH_GetPropByte@@YAIPEBDPEAE@Z")
#elif defined(__APPLE__)
// Mach-O has no alias attribute, so the same two aliases are ld64 -alias
// options in CMakeLists.txt
#else
// GCC mangles no return type, so the two DH_GetPropHString and the two
// DH_GetPropBool are already one name; the other two are aliases.
void DH_SetPropSource(uint32) __attribute__((alias("_Z13SetPropSourcej")));
LTBOOL DH_GetPropString(const char *, char *) __attribute__((alias("_Z13GetPropStringPKcPc")));
#endif
