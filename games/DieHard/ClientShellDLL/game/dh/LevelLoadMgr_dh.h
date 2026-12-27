// Die Hard's loading screen and its records, the classes LevelLoadMgr_dh.cpp implements

#ifndef __LEVELLOADMGR_DH_H__
#define __LEVELLOADMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHArray.h"
#include "DHButeMgr.h"
class CLevelLoadMgr;
extern CLevelLoadMgr* g_pLevelLoadMgr;

#define LL_MAX_SCREENSHOTS	5
#define LL_MAX_ELEMENTS		255

// An [Elements] entry: el<n> = <x y graphic>
struct LLELEMENT
{
	int		x;
	int		y;
	int		nGraphic;
};

// A [LevelLoad<n>] record
struct LEVELLOAD
{
	char*	szName;								// name
	char*	aszScreenshots[LL_MAX_SCREENSHOTS];	// screenshot, screenshot2..5
	char*	szMusic;							// music
	int		anElements[LL_MAX_ELEMENTS];		// elements
	int		nNumElements;
	int		nSize;								// size
	int		nStart;								// start
	int		nEnd;								// end
	int		nNumScreenshots;
	int		bStartsCine;						// starts_cine
};

class CLevelLoadButeMgr : public CGameButeMgr
{
public:
	CLevelLoadButeMgr();
	virtual ~CLevelLoadButeMgr() {}

	virtual LTBOOL	Init(const char* szAttributeFile);

	LEVELLOAD*	GetLevelLoad(char* szName);
	LEVELLOAD*	GetLevelLoad(int nIndex);
	LLELEMENT*	GetElement(int nIndex);
	char**		GetGraphic(int nIndex);

	LTBOOL		InitScreen();
	LTBOOL		TermScreen();
	void		LoadGraphic(int nElement);
	void		FreeGraphic(int nElement);
	void		LoadSurfaces();
	void		FreeSurfaces();
	LTBOOL		Start(char* szLevel);
	void		SetProgress(int nProgress);
	void		SetText(char* szText);
	LTBOOL		IsActive();
	void		DrawElement(int nElement);
	void		Draw();

	char*					m_szBackground;
	LTVector				m_vScreenshotPos;
	LTVector				m_vLoadbarPos;
	LTVector				m_vLoadbarSize;
	CDHArray<char*>			m_Graphics;
	CDHArray<LLELEMENT>		m_Elements;
	CDHArray<LEVELLOAD>		m_LevelLoads;
	int						m_nNumLevelLoads;
	int						m_nNumGraphics;
	int						m_nNumElements;
	LTBOOL					m_bActive;
	int						m_nProgress;
	LEVELLOAD*				m_pCurrent;
	float					m_fProgress;
	uint32					m_dwFlags;	// 1 redraw, 2 the element of graphic 0 drawn
	char					m_szText[0x104];
	HSURFACE				m_hLoadBar;
	int						m_nScreenshot;
	float					m_fScreenshotStep;
};

// The owner the interface manager constructs, with the bute manager as its first member
class CLevelLoadMgr
{
public:
	CLevelLoadMgr();
	~CLevelLoadMgr();

	CLevelLoadButeMgr	m_ButeMgr;
};

#endif // __LEVELLOADMGR_DH_H__
