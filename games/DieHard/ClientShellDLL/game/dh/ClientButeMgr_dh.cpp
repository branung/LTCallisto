// Die Hard's CClientButeMgr (Attributes\ClientButes.txt), a copy of NOLF's ClientButeMgr.cpp
// edited where Die Hard differs (DIEHARD marks). Die Hard builds it on its own CGameButeMgr,
// whose Init takes the file alone, and adds a fourth count, [WON] ServerAddr<n>.

#include <windows.h>
#include <stdio.h>
#include "ltbasedefs.h"
#include "mfcs_string.h"
#include "DHButeMgr.h"

#define CBMGR_CHEATS_TAG				"Cheats"
#define CBMGR_CHEATS_ATTRIBUTE_NAME		"Cheat"

#define CBMGR_INTERFACE_TAG				"Interface"

#define CBMGR_WORLD_TAG					"World"
#define CBMGR_WORLD_SINGLE_PATH			"SinglePath"
#define CBMGR_WORLD_MULTI_PATH			"MultiPath"

// DIEHARD: the server addresses
#define CBMGR_WON_TAG					"WON"
#define CBMGR_WON_SERVER_ADDR			"ServerAddr"

#include "ClientButeMgr_dh.h"

static char s_aAttName[100];

CClientButeMgr* g_pClientButeMgr = LTNULL;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CClientButeMgr::CClientButeMgr()
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CClientButeMgr::CClientButeMgr()
{
	m_nNumCheatAttributes	= 0;
	m_nNumServerAddrs		= 0;
	m_nNumSingleWorldPaths	= 0;
	m_nNumMultiWorldPaths	= 0;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CClientButeMgr::~CClientButeMgr()
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CClientButeMgr::~CClientButeMgr()
{
	Term();
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CClientButeMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

LTBOOL CClientButeMgr::Init(const char* szAttributeFile)
{
    if (g_pClientButeMgr || !szAttributeFile) return LTFALSE;
    if (!Parse(szAttributeFile)) return LTFALSE;


	// Set up global pointer...

	g_pClientButeMgr = this;


	// Determine how many cheat attributes there are...

	m_nNumCheatAttributes = 0;
	sprintf(s_aAttName, "%s%d", CBMGR_CHEATS_ATTRIBUTE_NAME, m_nNumCheatAttributes);

	while (m_buteMgr.Exist(CBMGR_CHEATS_TAG, s_aAttName))
	{
		m_nNumCheatAttributes++;
		sprintf(s_aAttName, "%s%d", CBMGR_CHEATS_ATTRIBUTE_NAME, m_nNumCheatAttributes);
	}

	// DIEHARD: the server addresses
	m_nNumServerAddrs = 0;
	sprintf(s_aAttName,"%s%d",CBMGR_WON_SERVER_ADDR, m_nNumServerAddrs);
	while (m_buteMgr.Exist(CBMGR_WON_TAG, s_aAttName))
	{
		m_nNumServerAddrs++;
		sprintf(s_aAttName,"%s%d",CBMGR_WON_SERVER_ADDR, m_nNumServerAddrs);
	}

	m_nNumSingleWorldPaths = 0;
	sprintf(s_aAttName,"%s%d",CBMGR_WORLD_SINGLE_PATH, m_nNumSingleWorldPaths);
	while (m_buteMgr.Exist(CBMGR_WORLD_TAG, s_aAttName))
	{
		m_nNumSingleWorldPaths++;
		sprintf(s_aAttName,"%s%d",CBMGR_WORLD_SINGLE_PATH, m_nNumSingleWorldPaths);
	}

	m_nNumMultiWorldPaths = 0;
	sprintf(s_aAttName,"%s%d",CBMGR_WORLD_MULTI_PATH, m_nNumMultiWorldPaths);
	while (m_buteMgr.Exist(CBMGR_WORLD_TAG, s_aAttName))
	{
		m_nNumMultiWorldPaths++;
		sprintf(s_aAttName,"%s%d",CBMGR_WORLD_MULTI_PATH, m_nNumMultiWorldPaths);
	}


    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CClientButeMgr::Term()
//
//	PURPOSE:	Clean up.
//
// ----------------------------------------------------------------------- //

void CClientButeMgr::Term()
{
    g_pClientButeMgr = LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CClientButeMgr::GetInterfaceAttributeString()
//
//	PURPOSE:	Get a interface attribute as a string
//
// ----------------------------------------------------------------------- //

CString CClientButeMgr::GetInterfaceAttributeString(char* pAttribute)
{
	CString str;
	if (!pAttribute) return str;

	return m_buteMgr.GetString(CBMGR_INTERFACE_TAG, pAttribute);
}
