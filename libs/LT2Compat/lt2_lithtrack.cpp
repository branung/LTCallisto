// ---------------------------------------------------------------------------
// lt2_lithtrack.cpp: LithTrackMgr for AVP2's client shell. It does what LT2 does
// outside edit mode and refuses the editor; lt2/LithTrackMgr.h says why.
// ---------------------------------------------------------------------------

#include "lt2/LithTrackMgr.h"

#include <string.h>
#ifndef _WIN32
#include <strings.h>
#define LT2_TRACK_STRICMP strcasecmp
#else
#define LT2_TRACK_STRICMP _stricmp
#endif

LithTrackMgr *g_pTrackMgr = LTNULL;

static const char s_szInvalid[] = "LithTrackMgr :: Invalid parameters!";
static const char s_szUsage[]   = "TrackEdit [On/Off]";

// LT2's TrackEditFn: forwards only with a manager and at least one argument.
static void TrackEditFn(int argc, const char **argv)
{
    if (g_pTrackMgr && argc > 0)
        g_pTrackMgr->TrackCommands(argc, argv);
}

// LT2's constructor also calls Init(NULL), which returns at once without an interface.
LithTrackMgr::LithTrackMgr()
    : m_pInterface(LTNULL), m_bEditMode(LTFALSE), m_hCamera(LTNULL)
{
}

LithTrackMgr::~LithTrackMgr()
{
    Term();
}

LTBOOL LithTrackMgr::Init(ILTClient *pInterface)
{
    if (!pInterface)
        return LTFALSE;

    m_pInterface = pInterface;
    m_bEditMode  = LTFALSE;
    m_pInterface->RegisterConsoleProgram("TrackEdit", TrackEditFn);
    return LTTRUE;
}

void LithTrackMgr::Term()
{
    if (m_pInterface)
        m_pInterface->UnregisterConsoleProgram("TrackEdit");
    m_pInterface = LTNULL;
    m_bEditMode  = LTFALSE;
}

LTBOOL LithTrackMgr::Update()
{
    // Outside edit mode, LT2's update changes nothing.
    return LTTRUE;
}

LTBOOL LithTrackMgr::Draw()
{
    // LT2 returns FALSE outside edit mode, so the shell draws its own interface.
    return LTFALSE;
}

void LithTrackMgr::Send_To_Console(const char *szStr, LTBOOL bInvalid)
{
    if (!m_pInterface || !szStr)
        return;
    if (bInvalid)
        m_pInterface->CPrint(s_szInvalid);
    m_pInterface->CPrint(szStr);
}

// LT2's TrackCommands, with "On" refused because the editor is not ported.
// The editor's own words are accepted only while editing, so here they get the line for invalid parameters.
void LithTrackMgr::TrackCommands(int argc, const char **argv)
{
    if (argc <= 0 || !argv || !argv[0])
    {
        Send_To_Console(s_szUsage, LTTRUE);
        return;
    }

    // Ignoring case, as LT2 compares
    if (LT2_TRACK_STRICMP(argv[0], "?") == 0)
    {
        Send_To_Console(s_szUsage);
    }
    else if (LT2_TRACK_STRICMP(argv[0], "On") == 0)
    {
        Send_To_Console("LithTrackMgr :: the track editor is not available in this build");
        Send_To_Console(s_szUsage);
    }
    else if (LT2_TRACK_STRICMP(argv[0], "Off") == 0)
    {
        // LT2 clears the mode and ends device tracking even when editing was never on.
        m_bEditMode = LTFALSE;
        if (m_pInterface)
            m_pInterface->EndDeviceTrack();
    }
    else
    {
        Send_To_Console(s_szUsage, LTTRUE);
    }
}
