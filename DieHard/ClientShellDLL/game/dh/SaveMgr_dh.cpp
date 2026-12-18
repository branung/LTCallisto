// Die Hard's save slot manager: the seven slots the save and load menus list, the options file that keeps them,
// the path of a slot's game, and a table from each world to its display name

#pragma warning(disable: 4786)

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <map>
#if !defined(_WIN32)
#include <sys/stat.h>	// mkdir: GetSavePath's folder
#endif
#include <string>
#include "ltbasedefs.h"
#include "DHMenu.h"	// with LocaleMgr_dh.h, the layout record

CDHMenuMgr*	DieHard_GetMenuMgr();		// the menu manager, in ShellGlue.cpp
LTBOOL		DieHard_IsFrench();			// in ShellGlue.cpp

// The slot and the manager, shared with the client shell
#include "SaveMgr_dh.h"

// The table from a world to its display name (the layout record's strings).
std::map<std::string, std::string> g_DHWorldNames;

CDHSaveMgr* g_pDHSaveMgr;

CDHSaveMgr::CDHSaveMgr()
{
	m_n8 = 0;
	g_pDHSaveMgr = this;
}

// Fills the world name table from the layout record, then reads the options file
void CDHSaveMgr::Init()
{
	m_pCur = LTNULL;

	g_DHWorldNames["worlds/map1"]			= (const char*)g_pLocaleMgr->m_szMapMap1;
	g_DHWorldNames["worlds/32-1"]			= (const char*)g_pLocaleMgr->m_szMap321;
	g_DHWorldNames["worlds/elevator-1"]		= (const char*)g_pLocaleMgr->m_szMapElevator1;
	g_DHWorldNames["worlds/39-1"]			= (const char*)g_pLocaleMgr->m_szMap391;
	g_DHWorldNames["worlds/roof-1"]			= (const char*)g_pLocaleMgr->m_szMapRoof1;
	g_DHWorldNames["worlds/39-2"]			= (const char*)g_pLocaleMgr->m_szMap392;
	g_DHWorldNames["worlds/38-2"]			= (const char*)g_pLocaleMgr->m_szMap382;
	g_DHWorldNames["worlds/basement-1"]		= (const char*)g_pLocaleMgr->m_szMapBasement1;
	g_DHWorldNames["worlds/parkade-1"]		= (const char*)g_pLocaleMgr->m_szMapParkade1;
	g_DHWorldNames["worlds/basement-2"]		= (const char*)g_pLocaleMgr->m_szMapBasement2;
	g_DHWorldNames["worlds/subbasement-1"]	= (const char*)g_pLocaleMgr->m_szMapSubbasement1;
	g_DHWorldNames["worlds/sewer-1"]		= (const char*)g_pLocaleMgr->m_szMapSewer1;
	g_DHWorldNames["worlds/subbasement-2"]	= (const char*)g_pLocaleMgr->m_szMapSubbasement2;
	g_DHWorldNames["worlds/4-1"]			= (const char*)g_pLocaleMgr->m_szMap41;
	g_DHWorldNames["worlds/21-1"]			= (const char*)g_pLocaleMgr->m_szMap211;
	g_DHWorldNames["worlds/20-1"]			= (const char*)g_pLocaleMgr->m_szMap201;
	g_DHWorldNames["worlds/5-1"]			= (const char*)g_pLocaleMgr->m_szMap51;
	g_DHWorldNames["worlds/33-1"]			= (const char*)g_pLocaleMgr->m_szMap331;
	g_DHWorldNames["worlds/23-1"]			= (const char*)g_pLocaleMgr->m_szMap231;
	g_DHWorldNames["worlds/39-3"]			= (const char*)g_pLocaleMgr->m_szMap393;
	g_DHWorldNames["worlds/33-2"]			= (const char*)g_pLocaleMgr->m_szMap332;
	g_DHWorldNames["worlds/34-1"]			= (const char*)g_pLocaleMgr->m_szMap341;
	g_DHWorldNames["worlds/vault-1"]		= (const char*)g_pLocaleMgr->m_szMapVault1;
	g_DHWorldNames["worlds/34-2"]			= (const char*)g_pLocaleMgr->m_szMap342;
	g_DHWorldNames["worlds/35-1"]			= (const char*)g_pLocaleMgr->m_szMap351;
	g_DHWorldNames["worlds/subbasement-3"]	= (const char*)g_pLocaleMgr->m_szMapSubbasement3;
	g_DHWorldNames["worlds/elevator-3"]		= (const char*)g_pLocaleMgr->m_szMapElevator3;
	g_DHWorldNames["worlds/39-4"]			= (const char*)g_pLocaleMgr->m_szMap394;
	g_DHWorldNames["worlds/roof-2"]			= (const char*)g_pLocaleMgr->m_szMapRoof2;
	g_DHWorldNames["worlds/30-4"]			= (const char*)g_pLocaleMgr->m_szMap304;
	g_DHWorldNames["worlds/31-1"]			= (const char*)g_pLocaleMgr->m_szMap311;
	g_DHWorldNames["worlds/vault-2"]		= (const char*)g_pLocaleMgr->m_szMapVault2;

	LoadOptions();
}

// Empties every slot, named with the layout record's empty slot string, and writes the options file
int CDHSaveMgr::Reset()
{
	for (int i = 0; i < DHSAVE_NUM_SLOTS; i++)
	{
		m_aSlots[i].m_bUsed = 0;
		m_aSlots[i].m_szWorld[0] = '\0';
		strcpy(m_aSlots[i].m_szName, (char*)g_pLocaleMgr->m_szNotUsed);
		m_aSlots[i].m_nIndex = i;
	}

	m_n8 = 0;
	return SaveOptions();
}

#if !defined(_WIN32)
// Linux: <module directory>/save/saveload.opt, because a Linux path has no backslash to split at.
// It makes GetSavePath's folder too.
static void DH_SaveOptPath(char* szPath)
{
	GetModuleFileName(NULL, szPath, _MAX_PATH);
	char* pSlash = strrchr(szPath, '/');
	if (pSlash) *pSlash = '\0';
	strcat(szPath, "/save");
	mkdir(szPath, 0755);
	strcat(szPath, "/saveload.opt");
}
#endif

// Reads the slots from "\save\saveload.opt" beside the module, or resets them
// when there is no such file
int CDHSaveMgr::LoadOptions()
{
	char szPath[_MAX_PATH];
#if defined(_WIN32)
	GetModuleFileName(NULL, szPath, _MAX_PATH);
	char* pSlash = strrchr(szPath, '\\');
	if (pSlash) *pSlash = '\0';
	strcpy(szPath + strlen(szPath), "\\save\\saveload.opt");
#else
	DH_SaveOptPath(szPath);
#endif

	FILE* pFile = fopen(szPath, "rb");
	if (!pFile)
	{
		return Reset();
	}

	fread(&m_n4, 1, 0xeb0, pFile);
	fclose(pFile);

	for (int i = 0; i < DHSAVE_NUM_SLOTS; i++)
	{
		m_aSlots[i].m_nIndex = i;
	}

	return LTTRUE;
}

// Writes the slots to "\save\saveload.opt"
int CDHSaveMgr::SaveOptions()
{
	char szPath[_MAX_PATH];
#if defined(_WIN32)
	GetModuleFileName(NULL, szPath, _MAX_PATH);
	char* pSlash = strrchr(szPath, '\\');
	if (pSlash) *pSlash = '\0';
	strcpy(szPath + strlen(szPath), "\\save\\saveload.opt");
#else
	DH_SaveOptPath(szPath);
#endif

	for (int i = 0; i < DHSAVE_NUM_SLOTS; i++)
	{
		m_aSlots[i].m_nIndex = i;
	}

	FILE* pFile = fopen(szPath, "wb");
	if (!pFile)
	{
		return LTFALSE;
	}

	fwrite(&m_n4, 1, 0xeb0, pFile);
	fclose(pFile);
	return LTTRUE;
}

DHSAVESLOT* CDHSaveMgr::GetSlot(int nSlot)
{
	m_aSlots[nSlot].m_nIndex = nSlot;
	if (nSlot == 6) return &m_aSlots[6];
	if (nSlot == 5) return &m_aSlots[5];
	return &m_aSlots[nSlot];
}

// Saves into the current slot and names it with the world's display name and the time.
// Then writes the options file and rebuilds the save and load menus.
int CDHSaveMgr::Save(char* szWorld, char* szUnused)
{
	m_n8 = 1;
	GetLocalTime(&m_pCur->m_Time);
	strcpy(m_pCur->m_szWorld, szWorld);

	bool bAM = true;
	int nHour = m_pCur->m_Time.wHour;
	if (!DieHard_IsFrench() && nHour >= 12)
	{
		bAM = false;
		if (nHour > 12) nHour -= 12;
	}

	std::map<std::string, std::string>::iterator it = g_DHWorldNames.find(m_pCur->m_szWorld);
	if (it == g_DHWorldNames.end())
	{
		if (DieHard_IsFrench())
		{
			sprintf(m_pCur->m_szName, "%s %s %d:%02d", m_pCur->m_szWorld,
				(char*)g_pLocaleMgr->m_szAt, nHour, m_pCur->m_Time.wMinute);
		}
		else
		{
			sprintf(m_pCur->m_szName, "%s %s %d:%02d%s", m_pCur->m_szWorld,
				(char*)g_pLocaleMgr->m_szAt, nHour, m_pCur->m_Time.wMinute,
				bAM ? (char*)g_pLocaleMgr->m_szAm : (char*)g_pLocaleMgr->m_szPm);
		}
	}
	else
	{
		if (DieHard_IsFrench())
		{
			sprintf(m_pCur->m_szName, "%s %s %d:%02d", (*it).second.c_str(),
				(char*)g_pLocaleMgr->m_szAt, nHour, m_pCur->m_Time.wMinute);
		}
		else
		{
			sprintf(m_pCur->m_szName, "%s %s %d:%02d%s", (*it).second.c_str(),
				(char*)g_pLocaleMgr->m_szAt, nHour, m_pCur->m_Time.wMinute,
				bAM ? (char*)g_pLocaleMgr->m_szAm : (char*)g_pLocaleMgr->m_szPm);
		}
	}

	int nRet = SaveOptions();
	((CDHMenuMgr*)DieHard_GetMenuMgr())->BuildSaveLoadMenus();
	return nRet;
}

// Slot 6, marked 2
int CDHSaveMgr::QuickSave(char* szWorld)
{
	m_pCur = &m_aSlots[6];
	m_pCur->m_bUsed = 2;
	return Save(szWorld, LTNULL);
}

// Slot 5, marked 1
int CDHSaveMgr::AutoSave(char* szWorld, char* szName)
{
	m_pCur = &m_aSlots[5];
	m_pCur->m_bUsed = 1;
	return Save(szWorld, szName);
}

// A slot the player chose, marked 3
int CDHSaveMgr::SaveToSlot(char* szWorld, int nSlot, char* szName)
{
	m_pCur = &m_aSlots[nSlot];
	m_pCur->m_bUsed = 3;
	return Save(szWorld, szName);
}

// "<module directory>\save\save<n>.npg" into szPath
char* CDHSaveMgr::GetSavePath(char* szPath, int nSlot)
{
	GetModuleFileName(NULL, szPath, _MAX_PATH);
	char* pSlash = strrchr(szPath, '\\');
#if !defined(_WIN32)
	// Linux paths use '/', so the backslash search finds nothing
	if (!pSlash) pSlash = strrchr(szPath, '/');
#endif
	if (pSlash) *pSlash = '\0';
	// Lithtech.exe is not in the game folder, so the save folder is made here.
	// Without one, nothing is saved or restored.
	{
		char szDir[_MAX_PATH];
#if defined(_WIN32)
		sprintf(szDir, "%s\\save", szPath);
		CreateDirectoryA(szDir, NULL);
#else
		snprintf(szDir, sizeof(szDir), "%s/save", szPath);
		mkdir(szDir, 0755);
#endif
	}
#if defined(_WIN32)
	sprintf(szPath + strlen(szPath), "\\save\\save%d.npg", nSlot);
#else
	sprintf(szPath + strlen(szPath), "/save/save%d.npg", nSlot);
#endif
	return szPath;
}

// Makes slot 6 current, and when it holds a game, rebuilds the menus
int CDHSaveMgr::SelectQuickSlot()
{
	m_pCur = &m_aSlots[6];
	if (!m_pCur->m_bUsed) return LTFALSE;
	((CDHMenuMgr*)DieHard_GetMenuMgr())->BuildSaveLoadMenus();
	return LTTRUE;
}

// The same for slot 5
int CDHSaveMgr::SelectAutoSaveSlot()
{
	m_pCur = &m_aSlots[5];
	if (!m_pCur->m_bUsed) return LTFALSE;
	((CDHMenuMgr*)DieHard_GetMenuMgr())->BuildSaveLoadMenus();
	return LTTRUE;
}

// The same for any slot
int CDHSaveMgr::SelectSlot(int nSlot)
{
	m_pCur = &m_aSlots[nSlot];
	m_pCur->m_nIndex = nSlot;
	if (!m_pCur->m_bUsed) return LTFALSE;
	((CDHMenuMgr*)DieHard_GetMenuMgr())->BuildSaveLoadMenus();
	return LTTRUE;
}

// A member the shell's OnEngineTerm calls, which answers TRUE
LTBOOL CDHSaveMgr::Term()
{
	return LTTRUE;
}
