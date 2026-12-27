// CGameSpyClientMgr, CGameSpyServer and CGameSpyPlayer, whose implementation shipped only as a library.
// Init returns FALSE, and NOLF's Join screen then declines to open. Single player never reaches this code.

// The GameSpy headers name BOOL, TRUE and FALSE without including anything for them
#ifdef _WIN32
#include <windows.h>
#else
#include "lithtypes.h"
#endif

#include <string.h>

#include "GameSpyClientMgr.h"


// The string getters return char* and never NULL, because NOLF passes their results to strcpy unchecked
static char s_szEmpty[1] = { '\0' };


/****************************************************************************
    CGameSpyPlayer
****************************************************************************/

void CGameSpyPlayer::Clear()
{
    m_pGServer = NULL;
    m_nIndex   = 0;
    m_bInit    = FALSE;
}

void CGameSpyPlayer::Term()
{
    Clear();
}

BOOL CGameSpyPlayer::Init(GServer /*pGServer*/, int /*nIndex*/)
{
    return FALSE;
}

char* CGameSpyPlayer::GetName()                 { return s_szEmpty; }
int   CGameSpyPlayer::GetRace()                 { return 0; }
int   CGameSpyPlayer::GetFrags()                { return 0; }
int   CGameSpyPlayer::GetScore()                { return 0; }
int   CGameSpyPlayer::GetPing()                 { return 0; }

// The value getters answer the caller's default, as the real one does for a key the server did not report
char* CGameSpyPlayer::GetStringValue(char* /*sKey*/, char* sDefault)
{
    return sDefault ? sDefault : s_szEmpty;
}

int   CGameSpyPlayer::GetIntValue(char* /*sKey*/, int nDefault)      { return nDefault; }
float CGameSpyPlayer::GetFloatValue(char* /*sKey*/, float fDefault)  { return fDefault; }


/****************************************************************************
    CGameSpyServer
****************************************************************************/

void CGameSpyServer::Clear()
{
    m_pGServer     = NULL;
    m_bInit        = FALSE;
    m_nNumPlayers  = 0;
    m_nPlayerIndex = 0;
}

void CGameSpyServer::Term()
{
    Clear();
}

BOOL CGameSpyServer::Init(GServer /*pServer*/)
{
    return FALSE;
}

char* CGameSpyServer::GetName()                 { return s_szEmpty; }
char* CGameSpyServer::GetGameType()             { return s_szEmpty; }
char* CGameSpyServer::GetMap()                  { return s_szEmpty; }
char* CGameSpyServer::GetAddress()              { return s_szEmpty; }
BOOL  CGameSpyServer::GetDedicated()            { return FALSE; }
int   CGameSpyServer::GetPing()                 { return 0; }
int   CGameSpyServer::GetNumPlayers()           { return 0; }
int   CGameSpyServer::GetMaxPlayers()           { return 0; }
int   CGameSpyServer::UpdatePlayers()           { return 0; }

char* CGameSpyServer::GetStringValue(char* /*sKey*/, char* sDefault)
{
    return sDefault ? sDefault : s_szEmpty;
}

int   CGameSpyServer::GetIntValue(char* /*sKey*/, int nDefault)      { return nDefault; }
float CGameSpyServer::GetFloatValue(char* /*sKey*/, float fDefault)  { return fDefault; }

//! NULL, which ends NOLF's player loops
CGameSpyPlayer* CGameSpyServer::GetPlayer(int /*nIndex*/)   { return NULL; }
CGameSpyPlayer* CGameSpyServer::GetFirstPlayer()            { return NULL; }
CGameSpyPlayer* CGameSpyServer::GetNextPlayer()             { return NULL; }

void CGameSpyServer::SortPlayers(BOOL /*bAscending*/, int /*nKey*/)
{
}


/****************************************************************************
    CGameSpyClientMgr
****************************************************************************/

// CFolderJoin holds a CGameSpyClientMgr by value, which needs this constructor and the other two classes
CGameSpyClientMgr::CGameSpyClientMgr()
{
    Clear();
}

void CGameSpyClientMgr::Clear()
{
    m_bInitialized       = FALSE;
    m_bLANOnly           = FALSE;
    m_bForceCDKeyValid   = FALSE;
    m_nVersionCheckState = VERSIONCHECKSTATE_NONE;
    m_pServerList        = NULL;
    m_nGetServerIndex    = 0;
    m_nProgress          = 0;
    m_bNewServer         = FALSE;
    m_pAuthContext       = NULL;

    m_sGameName[0]  = '\0';
    m_sSecretKey[0] = '\0';
    m_sVersion[0]   = '\0';
}

// FALSE, so CFolderJoin::Init fails and the Join screen does not open
BOOL CGameSpyClientMgr::Init(const char* sGameName, const char* sSecretKey, const char* sVersion)
{
    Clear();

    if (sGameName)  { strncpy(m_sGameName,  sGameName,  GSCM_MAX_STRING - 1); m_sGameName[GSCM_MAX_STRING - 1]  = '\0'; }
    if (sSecretKey) { strncpy(m_sSecretKey, sSecretKey, GSCM_MAX_STRING - 1); m_sSecretKey[GSCM_MAX_STRING - 1] = '\0'; }
    if (sVersion)   { strncpy(m_sVersion,   sVersion,   GSCM_MAX_STRING - 1); m_sVersion[GSCM_MAX_STRING - 1]   = '\0'; }

    return FALSE;
}

void CGameSpyClientMgr::Term()
{
    Clear();
}

//! sl_idle, because any other state leaves the Join screen waiting for a refresh that never finishes
int CGameSpyClientMgr::GetState()
{
    return (int)sl_idle;
}

int  CGameSpyClientMgr::GetNumServers()         { return 0; }
BOOL CGameSpyClientMgr::ExistNewServer()        { return FALSE; }

void CGameSpyClientMgr::ClearServers()          {}
void CGameSpyClientMgr::Update()                {}
void CGameSpyClientMgr::KillGetServersOp()      {}

BOOL CGameSpyClientMgr::RefreshServers(BOOL /*bAsync*/)     { return FALSE; }
BOOL CGameSpyClientMgr::RefreshLANServers()                 { return FALSE; }

CGameSpyServer* CGameSpyClientMgr::GetServer(int /*nIndex*/)            { return NULL; }
CGameSpyServer* CGameSpyClientMgr::GetServerFromHandle(void* /*pH*/)    { return NULL; }
CGameSpyServer* CGameSpyClientMgr::GetFirstServer()                     { return NULL; }
CGameSpyServer* CGameSpyClientMgr::GetNextServer()                      { return NULL; }

void CGameSpyClientMgr::SortServersByName(BOOL /*bAscending*/)      {}
void CGameSpyClientMgr::SortServersByPing(BOOL /*bAscending*/)      {}
void CGameSpyClientMgr::SortServersByPlayers(BOOL /*bAscending*/)   {}
void CGameSpyClientMgr::SortServersByMap(BOOL /*bAscending*/)       {}
void CGameSpyClientMgr::SortServersByGameType(BOOL /*bAscending*/)  {}

void CGameSpyClientMgr::SortServers(BOOL /*bAscending*/, char* /*sSortKey*/,
                                    GCompareMode /*eCompareMode*/)
{
}

void CGameSpyClientMgr::HandleCallback(GServerList /*pServerList*/, int /*nMsg*/,
                                       void* /*pParam1*/, void* /*pParam2*/)
{
}

// Nothing in NOLF calls the CD key group. It is defined so the classes are complete.
BOOL CGameSpyClientMgr::GetCDKey(char* szCDKey)
{
    if (szCDKey) szCDKey[0] = '\0';
    return FALSE;
}

BOOL CGameSpyClientMgr::SetupCDKey(char* /*szCDKey*/)   { return FALSE; }
BOOL CGameSpyClientMgr::IsCDKeyValid()                  { return FALSE; }
BOOL CGameSpyClientMgr::SetupUserIdentity()             { return FALSE; }
BOOL CGameSpyClientMgr::SetupDirServers()               { return FALSE; }
BOOL CGameSpyClientMgr::SetupVersionCheck()             { return FALSE; }

BOOL CGameSpyClientMgr::SetupMOTD(char* szSysMsg, char* szGameMsg, int nMaxLength)
{
    if (szSysMsg  && nMaxLength > 0) szSysMsg[0]  = '\0';
    if (szGameMsg && nMaxLength > 0) szGameMsg[0] = '\0';
    return FALSE;
}

BOOL CGameSpyClientMgr::SetupAuthentication(char* szFailedMsg, int nMaxLength)
{
    if (szFailedMsg && nMaxLength > 0) szFailedMsg[0] = '\0';
    return FALSE;
}

BOOL CGameSpyClientMgr::AddDirServer(const char* /*sHostAndPortString*/)
{
    return FALSE;
}

BOOL CGameSpyClientMgr::CreateServerList()                              { return FALSE; }
void CGameSpyClientMgr::FreeServerList()                                {}
CGameSpyServer* CGameSpyClientMgr::CreateGameSpyServer(GServer /*p*/)   { return NULL; }
