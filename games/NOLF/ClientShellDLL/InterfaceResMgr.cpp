// InterfaceResMgr.cpp: implementation of the CInterfaceResMgr class.
//
//////////////////////////////////////////////////////////////////////

#include "Stdafx.h"
#include "ClientRes.h"
#include "GameClientShell.h"
#include "InterfaceResMgr.h"
#include "ClientButeMgr.h"
#include "LayoutMgr.h"
#include "VarTrack.h"

// UIUpscale 1 scales the 640x480 interface to fill the screen, keeping its aspect.
// 0 keeps NOLF's centered 640x480 island with the layout's shade color around it.
static VarTrack g_vtUIUpscale;

// UISmoothFonts 1 blends the menus' bitmap fonts onto the screen as LT2 did, at the screen's resolution.
// 0 draws them color keyed: hard edges, and white where the menus ask for black.
static VarTrack g_vtUISmoothFonts;


CInterfaceResMgr*   g_pInterfaceResMgr = LTNULL;

namespace
{
	char g_szFontName[128];
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CInterfaceResMgr::CInterfaceResMgr()
{
	g_pInterfaceResMgr = this;

	m_hSurfLoading	 = NULL;
	m_hSurfCursor = NULL;
	m_hTransColor = SETRGB(255,0,255);

    m_pTitleFont = LTNULL;
    m_pLargeFont = LTNULL;
    m_pMediumFont = LTNULL;
    m_pSmallFont = LTNULL;
    m_pHelpFont = LTNULL;

    m_pMsgForeFont = LTNULL;
    m_pHUDForeFont = LTNULL;
    m_pAirFont = LTNULL;
    m_pChooserFont = LTNULL;

	m_Offset.x =  -1;
	m_Offset.y =  -1;

	m_dwScreenWidth = -1;
	m_dwScreenHeight = -1;

	m_bUpscaleAtHUDScale = LTFALSE;
	m_fXRatio = 1.0f;
	m_fZRatio = 1.0f;
	m_fWideRatio = 1.0f;
	m_bUpscaled = LTFALSE;
	m_rcIsland.left = m_rcIsland.top = 0; m_rcIsland.right = 640; m_rcIsland.bottom = 480;
	m_fIslandScaleX = m_fIslandScaleY = 1.0f;
	m_fYRatio = 1.0f;

}

CInterfaceResMgr::~CInterfaceResMgr()
{
    g_pInterfaceResMgr = LTNULL;
}

//////////////////////////////////////////////////////////////////////
// Function name	: CInterfaceResMgr::Init
// Description	    :
// Return type      : LTBOOL
// Argument         : CLTClient* pClientDE
// Argument         : CGameClientShell* pClientShell
//////////////////////////////////////////////////////////////////////
LTBOOL CInterfaceResMgr::Init(CLTClient* pClientDE, CGameClientShell* pClientShell)
{
	if (!pClientDE)
	{
        return LTFALSE;
	}

    HSTRING hString;

	// Set the English flag
    hString = g_pLTClient->FormatString(IDS_GAME_LANGUAGE);
    if (hString && _mbsicmp((const unsigned char*)"english", (const unsigned char*)g_pLTClient->GetStringData(hString)) != 0)
    {
        m_bEnglish=LTFALSE;
	}
	else
    {
        m_bEnglish=LTTRUE;
	}
    g_pLTClient->FreeString(hString);
    hString=LTNULL;

	// Load the virtual key codes for yes responses
    hString=g_pLTClient->FormatString(IDS_MENU_VKEY_YES);
	if (hString)
	{
        m_nYesVKeyCode=atoi(g_pLTClient->GetStringData(hString));
        g_pLTClient->FreeString(hString);
        hString=LTNULL;
	}

	// Load the virtual key codes for no responses
    hString=g_pLTClient->FormatString(IDS_MENU_VKEY_NO);
	if (hString)
	{
        m_nNoVKeyCode=atoi(g_pLTClient->GetStringData(hString));
        g_pLTClient->FreeString(hString);
        hString=LTNULL;
	}

	// Init the InterfaceSurfMgr class
    m_InterfaceSurfMgr.Init(g_pLTClient);

	if (!g_vtUIUpscale.IsInitted())
		g_vtUIUpscale.Init(g_pLTClient, "UIUpscale", LTNULL, 1.0f);
	if (!g_vtUISmoothFonts.IsInitted())
		g_vtUISmoothFonts.Init(g_pLTClient, "UISmoothFonts", LTNULL, 1.0f);

	// set resolution dependant variables
	ScreenDimsChanged();


	// Initialize the fonts
    if (!InitFonts())
	{
        return LTFALSE;
	}

    return LTTRUE;
}

//////////////////////////////////////////////////////////////////////
// Function name	: CInterfaceResMgr::Term
// Description	    :
// Return type		: void
//////////////////////////////////////////////////////////////////////

void CInterfaceResMgr::Term()
{
	Clean();

	// Terminate the InterfaceSurfMgr class
	m_InterfaceSurfMgr.Term();

	if (m_hSurfCursor)
	{
        g_pLTClient->DeleteSurface(m_hSurfCursor);
		m_hSurfCursor = NULL;
	}

	if ( m_pHelpFont )
	{
		m_pHelpFont->Term();
		debug_delete(m_pHelpFont);
        m_pHelpFont=LTNULL;
	}
	if ( m_pSmallFont )
	{
		m_pSmallFont->Term();
		debug_delete(m_pSmallFont);
        m_pSmallFont=LTNULL;
	}
	if ( m_pMediumFont )
	{
		m_pMediumFont->Term();
		debug_delete(m_pMediumFont);
        m_pMediumFont=LTNULL;
	}
	if ( m_pLargeFont )
	{
		m_pLargeFont->Term();
		debug_delete(m_pLargeFont);
        m_pLargeFont=LTNULL;
	}
	if ( m_pTitleFont )
	{
		m_pTitleFont->Term();
		debug_delete(m_pTitleFont);
        m_pTitleFont=LTNULL;
	}
	if ( m_pMsgForeFont )
	{
		m_pMsgForeFont->Term();
		debug_delete(m_pMsgForeFont);
        m_pMsgForeFont=LTNULL;
	}
	if ( m_pHUDForeFont )
	{
		m_pHUDForeFont->Term();
		debug_delete(m_pHUDForeFont);
        m_pHUDForeFont=LTNULL;
	}
	if ( m_pAirFont )
	{
		m_pAirFont->Term();
		debug_delete(m_pAirFont);
        m_pAirFont=LTNULL;
	}
	if ( m_pChooserFont )
	{
		m_pChooserFont->Term();
		debug_delete(m_pChooserFont);
        m_pChooserFont=LTNULL;
	}

}

//////////////////////////////////////////////////////////////////////
// Function name	: CInterfaceResMgr::Setup
// Description	    :
// Return type      : LTBOOL
//////////////////////////////////////////////////////////////////////

LTBOOL CInterfaceResMgr::Setup()
{
	//preload common surfaces

    return LTTRUE;
}

//////////////////////////////////////////////////////////////////////
// Function name	: CInterfaceResMgr::Clean
// Description	    :
// Return type		: void
//////////////////////////////////////////////////////////////////////

void CInterfaceResMgr::Clean()
{
    if (g_pLTClient)
	{
		if (m_hSurfLoading)
		{
            g_pLTClient->DeleteSurface(m_hSurfLoading);
			m_hSurfLoading = NULL;
		}

		// free shared surfaces
		m_InterfaceSurfMgr.FreeAllSurfaces();


	}
}

//////////////////////////////////////////////////////////////////////
// Function name	: CInterfaceResMgr::DrawFolder
// Description	    :
// Return type		: void
//////////////////////////////////////////////////////////////////////
void CInterfaceResMgr::DrawFolder()
{
    _ASSERT(g_pLTClient);
    if (!g_pLTClient) return;

	if (m_Offset.x < 0)
		ScreenDimsChanged();

	// The screen surface
    HSURFACE hScreen = g_pLTClient->GetScreenSurface();

	// Render the current folder
	g_pInterfaceMgr->GetFolderMgr()->Render(hScreen);

	return;
}

void CInterfaceResMgr::DrawLoadScreen()
{
    _ASSERT(g_pLTClient);
    if (!g_pLTClient) return;

	// The screen surface
    HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	HSURFACE hLoad   = GetSurfaceLoading();
    uint32 dwScreenWidth=0;
    uint32 dwScreenHeight=0;
    uint32 dwLoadWidth=0;
    uint32 dwLoadHeight=0;

	_ASSERT(hLoad && hScreen);
	if (!hLoad || !hScreen) return;

	// Get the dims of the screen and the working surface
	dwScreenWidth = m_dwScreenWidth;
	dwScreenHeight = m_dwScreenHeight;
    g_pLTClient->GetSurfaceDims(hLoad, &dwLoadWidth, &dwLoadHeight);

	// Center the image and blit it to the screen
	int nLeft=(dwScreenWidth/2)-(dwLoadWidth/2);
	int nTop=(dwScreenHeight/2)-(dwLoadHeight/2);
    g_pLTClient->DrawSurfaceToSurfaceTransparent(hScreen, hLoad, NULL, nLeft, nTop,m_hTransColor);


	return;
}

void CInterfaceResMgr::DrawMessage(CLTGUIFont* pFont, int nMessageId)
{
    _ASSERT(g_pLTClient && pFont);
    if (!g_pLTClient || !pFont) return;

	// The screen surface
    HSURFACE hScreen = g_pLTClient->GetScreenSurface();
	HSURFACE hBlank  = CreateSurfaceBlank();
	uint32 dwScreenWidth=0;
    uint32 dwScreenHeight=0;
    uint32 dwWidth=0;
    uint32 dwHeight=0;

	_ASSERT(hBlank);
	if (!hBlank) return;

	// Get the string...
    HSTRING hStr = g_pLTClient->FormatString(nMessageId);

	_ASSERT(hStr);
	if (!hStr)
	{
        g_pLTClient->DeleteSurface(hBlank);
		return;
	}

	// Get the dims of the screen and the working surface
	dwScreenWidth = m_dwScreenWidth;
	dwScreenHeight = m_dwScreenHeight;
    g_pLTClient->GetSurfaceDims(hBlank, &dwWidth, &dwHeight);


	// Center the image and blit it to the screen
	int nLeft=(dwScreenWidth/2)-(dwWidth/2);
	int nTop=(dwScreenHeight/2)-(dwHeight/2);
    g_pLTClient->DrawSurfaceToSurfaceTransparent(hScreen, hBlank, NULL, nLeft, nTop, m_hTransColor);

    g_pLTClient->DeleteSurface(hBlank);

	// Center the string on the surface...
    LTIntPt size = pFont->GetTextExtents(hStr);
	pFont->Draw(hStr, hScreen, dwScreenWidth/2, (dwScreenHeight - size.y)/2, LTF_JUSTIFY_CENTER,kWhite);
    g_pLTClient->FreeString(hStr);

	return;
}

LTBOOL CInterfaceResMgr::InitFonts()
{


	m_pSmallFont = debug_new(CLTGUIFont);
	m_pMediumFont = debug_new(CLTGUIFont);
	m_pLargeFont = debug_new(CLTGUIFont);
	m_pHelpFont = debug_new(CLTGUIFont);
	m_pTitleFont = debug_new(CLTGUIFont);
	m_pMsgForeFont = debug_new(CLTGUIFont);
	m_pHUDForeFont = debug_new(CLTGUIFont);
	m_pAirFont = debug_new(CLTGUIFont);
	m_pChooserFont = debug_new(CLTGUIFont);

	// Initialize the bitmap fonts if we are in english
	if (IsEnglish())
	{
        // ************* help font
		g_pLayoutMgr->GetHelpFont(g_szFontName,sizeof(g_szFontName));
		if (!SetupFont(m_pHelpFont))
		{
			debug_delete(m_pHelpFont);
            m_pHelpFont=LTNULL;
            return LTFALSE;
		}
        // *********** small font
		g_pLayoutMgr->GetSmallFontBase(g_szFontName,sizeof(g_szFontName));
        if (!SetupFont(m_pSmallFont))
		{
			debug_delete(m_pSmallFont);
            m_pSmallFont=LTNULL;
            return LTFALSE;
		}

        // *********** medium font
		g_pLayoutMgr->GetMediumFontBase(g_szFontName,sizeof(g_szFontName));
        if (!SetupFont(m_pMediumFont))
		{
			debug_delete(m_pMediumFont);
            m_pMediumFont=LTNULL;
            return LTFALSE;
		}

        // *********** Large font
		g_pLayoutMgr->GetLargeFontBase(g_szFontName,sizeof(g_szFontName));
        if (!SetupFont(m_pLargeFont))
		{
			debug_delete(m_pLargeFont);
            m_pLargeFont=LTNULL;
            return LTFALSE;
		}


        // ************* Title font
		g_pLayoutMgr->GetTitleFont(g_szFontName,sizeof(g_szFontName));
		if (!SetupFont(m_pTitleFont))
		{
			if (!SetupFont(m_pTitleFont,LTFALSE))
			{
				debug_delete(m_pTitleFont);
				m_pTitleFont=LTNULL;
				return LTFALSE;
			}
		}


        // ************* Foreground HUD (i.e. white) HUD font
		g_pLayoutMgr->GetMsgForeFont(g_szFontName,sizeof(g_szFontName));
        if (!SetupFont(m_pMsgForeFont))
		{
			debug_delete(m_pMsgForeFont);
            m_pMsgForeFont=LTNULL;
            return LTFALSE;
		}


        uint32 dwFlags = LTF_INCLUDE_SYMBOLS_1 | LTF_INCLUDE_NUMBERS | LTF_INCLUDE_SYMBOLS_2;
        // ************* Foreground HUD (i.e. white) HUD font
		g_pLayoutMgr->GetHUDForeFont(g_szFontName,sizeof(g_szFontName));
        if (!SetupFont(m_pHUDForeFont,LTTRUE,dwFlags))
		{
			debug_delete(m_pHUDForeFont);
            m_pHUDForeFont=LTNULL;
            return LTFALSE;
		}

        // ************* Air font
		g_pLayoutMgr->GetAirFont(g_szFontName,sizeof(g_szFontName));
        if (!SetupFont(m_pAirFont,LTFALSE,dwFlags))
		{
			debug_delete(m_pAirFont);
            m_pAirFont=LTNULL;
            return LTFALSE;
		}

        // ************* Weapon Chooser font
		g_pLayoutMgr->GetChooserFont(g_szFontName,sizeof(g_szFontName));
		if (!SetupFont(m_pChooserFont,LTFALSE))
		{
			debug_delete(m_pChooserFont);
            m_pChooserFont=LTNULL;
            return LTFALSE;
		}
	}
	else
	{
        // TODO: put these into string table for localization
		// Initialize the engine fonts for non-english resource files
		if (!InitEngineFont(m_pSmallFont, IDS_SMALL_FONT_NAME, IDS_SMALL_FONT_WIDTH, IDS_SMALL_FONT_HEIGHT, LTFALSE))
            return LTFALSE;
		if (!InitEngineFont(m_pHelpFont, IDS_SMALL_FONT_NAME, IDS_SMALL_FONT_WIDTH, IDS_SMALL_FONT_HEIGHT, LTFALSE))
            return LTFALSE;
		if (!InitEngineFont(m_pMediumFont, IDS_MEDIUM_FONT_NAME, IDS_MEDIUM_FONT_WIDTH, IDS_MEDIUM_FONT_HEIGHT, LTTRUE))
            return LTFALSE;
		if (!InitEngineFont(m_pLargeFont, IDS_LARGE_FONT_NAME, IDS_LARGE_FONT_WIDTH, IDS_LARGE_FONT_HEIGHT, LTTRUE))
            return LTFALSE;
		if (!InitEngineFont(m_pTitleFont, IDS_TITLE_FONT_NAME, IDS_TITLE_FONT_WIDTH, IDS_TITLE_FONT_HEIGHT, LTTRUE))
            return LTFALSE;
		if (!InitEngineFont(m_pMsgForeFont, IDS_MEDIUM_FONT_NAME, IDS_MEDIUM_FONT_WIDTH, IDS_MEDIUM_FONT_HEIGHT, LTTRUE))
            return LTFALSE;
		if (!InitEngineFont(m_pHUDForeFont, IDS_LARGE_FONT_NAME, IDS_LARGE_FONT_WIDTH, IDS_LARGE_FONT_HEIGHT, LTTRUE))
            return LTFALSE;
		if (!InitEngineFont(m_pAirFont, IDS_LARGE_FONT_NAME, IDS_LARGE_FONT_WIDTH, IDS_LARGE_FONT_HEIGHT, LTTRUE))
            return LTFALSE;
		if (!InitEngineFont(m_pChooserFont, IDS_SMALL_FONT_NAME, IDS_SMALL_FONT_WIDTH, IDS_SMALL_FONT_HEIGHT, LTFALSE))
            return LTFALSE;

	}

    // TODO: reimplement this stuff
	// Set the wrapping method
//  HSTRING hString=g_pLTClient->FormatString(IDS_FONT_WRAP_USE_SPACES);
//  if (_mbsicmp((const unsigned char*)g_pLTClient->GetStringData(hString), (const unsigned char*)"1") == 0)
//	{
        CLTGUIFont::SetWrapMethod(LTTRUE);
//	}
//	else
//	{
//      CLTGUIFont::SetWrapMethod(LTFALSE);
//	}

    return LTTRUE;

}

// *******************************************************************

// Initialize an engine font from string IDs that represent the name, width, and height
LTBOOL CInterfaceResMgr::InitEngineFont(CLTGUIFont *pFont, int nNameID, int nWidthID, int nHeightID, LTBOOL bBold)
{
	if (!pFont)
	{
        return LTFALSE;
	}

	// Get the font name, width, and height
    HSTRING hName=g_pLTClient->FormatString(nNameID);
    HSTRING hWidth=g_pLTClient->FormatString(nWidthID);
    HSTRING hHeight=g_pLTClient->FormatString(nHeightID);

	LITHFONTCREATESTRUCT lfCS;
	char szFontName[256] = "";
    strncpy(szFontName,g_pLTClient->GetStringData(hName),sizeof(szFontName));

	lfCS.szFontName	= szFontName;
    lfCS.nWidth     = atoi(g_pLTClient->GetStringData(hWidth));
    lfCS.nHeight    = atoi(g_pLTClient->GetStringData(hHeight));
    lfCS.bItalic    = LTFALSE;
    lfCS.bBold      = bBold;
    lfCS.bUnderline = LTFALSE;

	// Initialize the font
    LTBOOL bResult;

    bResult=pFont->Init(g_pLTClient, &lfCS);

	if (!bResult)
	{
		char szString[1024];
        sprintf(szString, "Cannot initialize font: %s", g_pLTClient->GetStringData(hName));
        g_pLTClient->CPrint(szString);
	}

	// Free the strings
    g_pLTClient->FreeString(hName);
    g_pLTClient->FreeString(hWidth);
    g_pLTClient->FreeString(hHeight);

	return bResult;
}

LTBOOL CInterfaceResMgr::InitEngineFont(CLTGUIFont *pFont, char *lpszName, int nWidth, int nHeight, LTBOOL bBold)
{
	if (!pFont)
	{
        return LTFALSE;
	}

	LITHFONTCREATESTRUCT lfCS;
	char szFontName[256] = "";
	strncpy(szFontName,lpszName,sizeof(szFontName));

	lfCS.szFontName	= szFontName;
	lfCS.nWidth		= nWidth;
	lfCS.nHeight	= nHeight;
    lfCS.bItalic    = LTFALSE;
    lfCS.bBold      = bBold;
    lfCS.bUnderline = LTFALSE;

	// Initialize the font
    LTBOOL bResult;
    bResult=pFont->Init(g_pLTClient, &lfCS);

	if (!bResult)
	{
        g_pLTClient->CPrint("Cannot initialize font: %s", lpszName);
	}


	return bResult;
}

#define USABLE_HEIGHT_I 480
#define USABLE_HEIGHT_F 480.0f

// The UI scale's range and step, the same as in the other games
static const LTFLOAT kfHUDScaleMin = 1.0f;
static const LTFLOAT kfHUDScaleMax = 3.0f;
static const LTFLOAT kfHUDScaleStep = 0.25f;

LTBOOL CInterfaceResMgr::IsHUDScaleManual()
{
	return GetConsoleInt("HUDScaleManual", 0) != 0;
}

// The largest step at which a 640x480 picture fits the screen
LTFLOAT CInterfaceResMgr::GetAutoHUDScale()
{
	if (!g_pLTClient) return kfHUDScaleMin;

	RMode mode;
	memset(&mode, 0, sizeof(mode));
	g_pLTClient->GetRenderMode(&mode);

	const LTFLOAT fX = (LTFLOAT)mode.m_Width / 640.0f;
	const LTFLOAT fY = (LTFLOAT)mode.m_Height / USABLE_HEIGHT_F;
	LTFLOAT fScale = (fX < fY) ? fX : fY;
	fScale = (LTFLOAT)(int)(fScale / kfHUDScaleStep) * kfHUDScaleStep;
	return LTCLAMP(fScale, kfHUDScaleMin, kfHUDScaleMax);
}

LTFLOAT CInterfaceResMgr::GetHUDScale()
{
	if (!IsHUDScaleManual())
		return GetAutoHUDScale();
	const LTFLOAT fScale = GetConsoleFloat("HUDScale", kfHUDScaleMin);
	return LTCLAMP(fScale, kfHUDScaleMin, kfHUDScaleMax);
}

int CInterfaceResMgr::LayoutX(int nX)
{
	if (m_fXRatio < 1.0f && nX >= 320)
		return nX - (640 - (int)m_dwScreenWidth);
	return (int)((LTFLOAT)nX * m_fXRatio);
}

int CInterfaceResMgr::LayoutY(int nY)
{
	if (m_fYRatio < 1.0f && nY >= 320)
		return nY - (USABLE_HEIGHT_I - (int)m_dwScreenHeight);
	return (int)((LTFLOAT)nY * m_fYRatio);
}

void CInterfaceResMgr::ScreenDimsChanged()
{
    if (!g_pLTClient) return;

	RMode currentMode;
    g_pLTClient->GetRenderMode(&currentMode);

	m_Offset.x = (int)(currentMode.m_Width - 640) / 2;
	m_Offset.y = (int)(currentMode.m_Height - USABLE_HEIGHT_I) / 2;

	m_fXRatio = (float)currentMode.m_Width / 640.0f;
	m_fYRatio = (float)currentMode.m_Height / USABLE_HEIGHT_F;

	// 3D interface objects recede by a resolution ratio to keep their pixel size.
	// Under Hor+ widescreen that is the Y ratio, because the horizontal FOV widens with the aspect.
	m_fZRatio = m_fXRatio;
	m_fWideRatio = 1.0f;
	{
		HCONSOLEVAR hWide = g_pLTClient->GetConsoleVar("WidescreenFOV");
		const float fAspect = (currentMode.m_Height > 0)
			? (float)currentMode.m_Width / (float)currentMode.m_Height : 0.0f;
		if (hWide && g_pLTClient->GetVarValueFloat(hWide) != 0.0f &&
		    fAspect > (4.0f / 3.0f) + 0.001f)
		{
			m_fZRatio = m_fYRatio;
			m_fWideRatio = fAspect / (4.0f / 3.0f);
		}
	}

	m_dwScreenWidth = currentMode.m_Width;
	m_dwScreenHeight = currentMode.m_Height;

	// The upscaled interface lays out at 640x480 while a folder is up, and the engine scales its 2D onto the island.
	// The interface camera renders into the same rectangle. The HUD is laid out for the whole screen at the UI scale.
	m_rcIsland.left = m_rcIsland.top = 0;
	m_rcIsland.right = (int)currentMode.m_Width;
	m_rcIsland.bottom = (int)currentMode.m_Height;
	m_fIslandScaleX = m_fIslandScaleY = 1.0f;
	char szCmd[128];
	if (m_bUpscaled && g_vtUIUpscale.GetFloat() > 0.0f &&
	    currentMode.m_Width > 0 && currentMode.m_Height > 0)
	{
		const float fSX = (float)currentMode.m_Width / 640.0f;
		const float fSY = (float)currentMode.m_Height / USABLE_HEIGHT_F;
		float fS = (fSX < fSY) ? fSX : fSY;
		if (m_bUpscaleAtHUDScale && IsHUDScaleManual() && GetHUDScale() < fS)
			fS = GetHUDScale();
		const int nW = (int)(640.0f * fS + 0.5f);
		const int nH = (int)(USABLE_HEIGHT_F * fS + 0.5f);
		m_rcIsland.left = ((int)currentMode.m_Width - nW) / 2;
		m_rcIsland.top = ((int)currentMode.m_Height - nH) / 2;
		m_rcIsland.right = m_rcIsland.left + nW;
		m_rcIsland.bottom = m_rcIsland.top + nH;
		m_fIslandScaleX = (float)nW / 640.0f;
		m_fIslandScaleY = (float)nH / USABLE_HEIGHT_F;

		m_Offset.x = m_Offset.y = 0;
		m_fXRatio = m_fYRatio = m_fZRatio = 1.0f;
		m_dwScreenWidth = 640;
		m_dwScreenHeight = USABLE_HEIGHT_I;

		// The scaled blit only scales on the optimized surface path, which OptimizeSurfaces turns on
		g_pLTClient->RunConsoleString("OptimizeSurfaces 1");
		sprintf(szCmd, "UI2DScaleX %f", m_fIslandScaleX);   g_pLTClient->RunConsoleString(szCmd);
		sprintf(szCmd, "UI2DScaleY %f", m_fIslandScaleY);   g_pLTClient->RunConsoleString(szCmd);
		sprintf(szCmd, "UI2DOffsetX %d", m_rcIsland.left);  g_pLTClient->RunConsoleString(szCmd);
		sprintf(szCmd, "UI2DOffsetY %d", m_rcIsland.top);   g_pLTClient->RunConsoleString(szCmd);
		// The margins get the layout's shade color, as NOLF paints them
		sprintf(szCmd, "UI2DMarginColor %d", (int)(g_pLayoutMgr ? g_pLayoutMgr->GetShadeColor() : 0));
		g_pLTClient->RunConsoleString(szCmd);
	}
	else if (!m_bUpscaled && GetHUDScale() > 1.0f && currentMode.m_Width > 0 && currentMode.m_Height > 0)
	{
		// The HUD is laid out for a smaller screen of the same shape, and the engine scales its 2D up to the real one.
		// An even size keeps the crosshair on the center of the view.
		const float fS = GetHUDScale();
		const int nW = ((int)((float)currentMode.m_Width / fS + 0.5f) + 1) & ~1;
		const int nH = ((int)((float)currentMode.m_Height / fS + 0.5f) + 1) & ~1;
		m_fIslandScaleX = (float)currentMode.m_Width / (float)nW;
		m_fIslandScaleY = (float)currentMode.m_Height / (float)nH;

		m_Offset.x = (nW - 640) / 2;
		m_Offset.y = (nH - USABLE_HEIGHT_I) / 2;
		m_fXRatio = (float)nW / 640.0f;
		m_fYRatio = (float)nH / USABLE_HEIGHT_F;
		m_dwScreenWidth = nW;
		m_dwScreenHeight = nH;

		g_pLTClient->RunConsoleString("OptimizeSurfaces 1");
		sprintf(szCmd, "UI2DScaleX %f", m_fIslandScaleX);   g_pLTClient->RunConsoleString(szCmd);
		sprintf(szCmd, "UI2DScaleY %f", m_fIslandScaleY);   g_pLTClient->RunConsoleString(szCmd);
		g_pLTClient->RunConsoleString("UI2DOffsetX 0");
		g_pLTClient->RunConsoleString("UI2DOffsetY 0");
		// The world is behind the HUD, so nothing is painted around it
		g_pLTClient->RunConsoleString("UI2DMarginColor -1");
	}
	else
	{
		g_pLTClient->RunConsoleString("UI2DScaleX 0");
		g_pLTClient->RunConsoleString("UI2DScaleY 0");
	}

	// Without a scale the island is the whole screen at a scale of 1, which suits the unscaled 2D
	if (g_vtUISmoothFonts.GetFloat() > 0.0f)
		CLTGUIFont::SetSmoothScale(m_fIslandScaleX, m_fIslandScaleY, m_rcIsland.left, m_rcIsland.top);
	else
		CLTGUIFont::SetSmoothScale(0.0f, 0.0f, 0, 0);
}

// Maps a screen mouse position into interface space while the interface is upscaled
void CInterfaceResMgr::ScreenToInterface(int &x, int &y)
{
	if (m_fIslandScaleX <= 0.0f || m_fIslandScaleY <= 0.0f)
		return;
	x = (int)((float)(x - m_rcIsland.left) / m_fIslandScaleX);
	y = (int)((float)(y - m_rcIsland.top) / m_fIslandScaleY);
}


HSURFACE CInterfaceResMgr::GetSurfaceLoading()
{
	// The loading image
	if (!m_hSurfLoading)
        m_hSurfLoading = g_pLTClient->CreateSurfaceFromBitmap("menu\\art\\loading.pcx");
	_ASSERT(m_hSurfLoading);
	return m_hSurfLoading;
};

HSURFACE CInterfaceResMgr::CreateSurfaceBlank()
{
    return g_pLTClient->CreateSurfaceFromBitmap("menu\\art\\blanktag.pcx");
};


HSURFACE CInterfaceResMgr::GetSurfaceCursor()
{
	if (!m_hSurfCursor)
        m_hSurfCursor = g_pLTClient->CreateSurfaceFromBitmap("interface\\cursor0.pcx");
	_ASSERT(m_hSurfCursor);
	return m_hSurfCursor;
};


const char *CInterfaceResMgr::GetSoundSelect()
{
	if (m_csSoundSelect.IsEmpty())
	{
		m_csSoundSelect = g_pClientButeMgr->GetInterfaceAttributeString("SelectSound");
	}
	_ASSERT(!m_csSoundSelect.IsEmpty());
	return m_csSoundSelect;
};

const char *CInterfaceResMgr::GetSoundUnselectable()
{
	if (m_csSoundUnselectable.IsEmpty())
	{
		m_csSoundUnselectable = g_pClientButeMgr->GetInterfaceAttributeString("UnselectableSound");
	}
	_ASSERT(!m_csSoundUnselectable.IsEmpty());
	return m_csSoundUnselectable;
};

const char *CInterfaceResMgr::GetSoundChange()
{
	if (m_csSoundChange.IsEmpty())
	{
		m_csSoundChange = g_pClientButeMgr->GetInterfaceAttributeString("SelectChangeSound");
	}
	_ASSERT(!m_csSoundChange.IsEmpty());
	return m_csSoundChange;
};

const char *CInterfaceResMgr::GetSoundPageChange()
{
	if (m_csSoundPageChange.IsEmpty())
	{
		m_csSoundPageChange = g_pClientButeMgr->GetInterfaceAttributeString("PageChangeSound");
	}
	_ASSERT(!m_csSoundPageChange.IsEmpty());
	return m_csSoundPageChange;
};

const char *CInterfaceResMgr::GetSoundArrowUp()
{
	if (m_csSoundArrowUp.IsEmpty())
	{
		m_csSoundArrowUp = g_pClientButeMgr->GetInterfaceAttributeString("ArrowUpSound");
	}
	_ASSERT(!m_csSoundArrowUp.IsEmpty());
	return m_csSoundArrowUp;
};

const char *CInterfaceResMgr::GetSoundArrowDown()
{
	if (m_csSoundArrowDown.IsEmpty())
	{
		m_csSoundArrowDown = g_pClientButeMgr->GetInterfaceAttributeString("ArrowDownSound");
	}
	_ASSERT(!m_csSoundArrowDown.IsEmpty());
	return m_csSoundArrowDown;
};

const char *CInterfaceResMgr::GetSoundArrowLeft()
{
	if (m_csSoundArrowLeft.IsEmpty())
	{
		m_csSoundArrowLeft = g_pClientButeMgr->GetInterfaceAttributeString("ArrowLeftSound");
	}
	_ASSERT(!m_csSoundArrowLeft.IsEmpty());
	return m_csSoundArrowLeft;
};

const char *CInterfaceResMgr::GetSoundArrowRight()
{
	if (m_csSoundArrowRight.IsEmpty())
	{
		m_csSoundArrowRight = g_pClientButeMgr->GetInterfaceAttributeString("ArrowRightSound");
	}
	_ASSERT(!m_csSoundArrowRight.IsEmpty());
	return m_csSoundArrowRight;
};



const char *CInterfaceResMgr::GetObjectiveAddedSound()
{
	if (m_csSoundObjAdd.IsEmpty())
	{
		m_csSoundObjAdd = g_pClientButeMgr->GetInterfaceAttributeString("ObjAddSound");
	}
	_ASSERT(!m_csSoundObjAdd.IsEmpty());
	return m_csSoundObjAdd;
};

const char *CInterfaceResMgr::GetObjectiveRemovedSound()
{
	if (m_csSoundObjRemove.IsEmpty())
	{
		m_csSoundObjRemove = g_pClientButeMgr->GetInterfaceAttributeString("ObjRemoveSound");
	}
	_ASSERT(!m_csSoundObjRemove.IsEmpty());
	return m_csSoundObjRemove;
};

const char *CInterfaceResMgr::GetObjectiveCompletedSound()
{
	if (m_csSoundObjComplete.IsEmpty())
	{
		m_csSoundObjComplete = g_pClientButeMgr->GetInterfaceAttributeString("ObjCompleteSound");
	}
	_ASSERT(!m_csSoundObjComplete.IsEmpty());
	return m_csSoundObjComplete;
};


// Creates a surface just large enough for the string.
// You can make the surface a little larger with extraPixelsX and extraPixelsY.
HSURFACE CInterfaceResMgr::CreateSurfaceFromString(CLTGUIFont *pFont, HSTRING hString, HLTCOLOR hBackColor,
												int extraPixelsX, int extraPixelsY, int nWidth)
{
    LTIntPt sz;
	if (nWidth > 0)
		sz = pFont->GetTextExtentsFormat(hString,nWidth);
	else
		sz = pFont->GetTextExtents(hString);

    LTRect rect;
	rect.left = 0;
	rect.top = 0;
	rect.right = sz.x+extraPixelsX;
	rect.bottom = sz.y+extraPixelsY;

    HSURFACE hSurf  = g_pLTClient->CreateSurface(sz.x+extraPixelsX,sz.y+extraPixelsY);
    g_pLTClient->FillRect(hSurf,&rect,hBackColor);
	if (nWidth > 0)
		pFont->DrawFormat(hString, hSurf,extraPixelsX/2,extraPixelsY/2,nWidth,kWhite);
	else
		pFont->Draw(hString, hSurf,extraPixelsX/2,extraPixelsY/2,LTF_JUSTIFY_LEFT,kWhite);

	return hSurf;

}

HSURFACE CInterfaceResMgr::CreateSurfaceFromString(CLTGUIFont *pFont, int nStringId, HLTCOLOR hBackColor,
												int extraPixelsX, int extraPixelsY, int nWidth)
{
    HSTRING hString = g_pLTClient->FormatString(nStringId);
	return CreateSurfaceFromString(pFont, hString, hBackColor, extraPixelsX, extraPixelsY, nWidth);
    g_pLTClient->FreeString(hString);
}

HSURFACE CInterfaceResMgr::CreateSurfaceFromString(CLTGUIFont *pFont, char *lpszString, HLTCOLOR hBackColor,
												int extraPixelsX, int extraPixelsY, int nWidth)
{
    HSTRING hString = g_pLTClient->CreateString(lpszString);
	return CreateSurfaceFromString(pFont, hString, hBackColor, extraPixelsX, extraPixelsY, nWidth);
    g_pLTClient->FreeString(hString);
}



LTBOOL CInterfaceResMgr::SetupFont(CLTGUIFont *pFont, LTBOOL bBlend, uint32 dwFlags)
{

	LITHFONTCREATESTRUCT lithFont;
	lithFont.szFontBitmap = g_szFontName;
	lithFont.nGroupFlags = dwFlags;
	if (bBlend)
	{
		lithFont.bChromaKey = LTFALSE;
		lithFont.hTransColor = kBlack;
	}
	else
	{
		lithFont.bChromaKey = LTTRUE;
		lithFont.hTransColor = SETRGB(255,0,255);
	}
    if ( !pFont->Init(g_pLTClient, &lithFont) )
	{
		char szString[512];
		sprintf(szString, "Cannot load font: %s", g_szFontName);
        g_pLTClient->CPrint(szString);

        return LTFALSE;
	}

    return LTTRUE;
}