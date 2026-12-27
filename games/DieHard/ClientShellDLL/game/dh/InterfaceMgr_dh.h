// Die Hard's interface manager, the class InterfaceMgr_dh.cpp implements

#ifndef __INTERFACEMGR_DH_H__
#define __INTERFACEMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltvideomgr.h"
#include "Music.h"
#include "DHFont.h"
#include "DHMenu.h"
#include "TextElement_dh.h"
#include "InterfaceSurfMgr_dh.h"
#include "DHHud_dh.h"
#include "Credits_dh.h"
#include "LevelLoadMgr_dh.h"
class CLevelLoadMgr;
class CInterfaceMgr;
extern CInterfaceMgr* g_pInterfaceMgr;

#define IM_NUM_TEXTS	10

class CInterfaceMgr
{
public:
	CInterfaceMgr();
	virtual ~CInterfaceMgr();

	void	UpdateTexts();
	void	HandleTextMsg(HMESSAGEREAD hMessage);
	void	SetDebugText(char* szText);
	void	HandleTextMsg2(HMESSAGEREAD hMessage);
	void	HandleMenuMsg(HMESSAGEREAD hMessage);
	LTBOOL	Init(ILTClient* pClientDE);
	void	Term();
	int		DrawString(intptr_t hFont, int x, int y, char* szText, uint32 dwFlags);
	int		DrawStringSolid(intptr_t hFont, int x, int y, char* szText);
	void	MeasureString(intptr_t hFont, char* szText, int* pWidth, int* pHeight);
	void	Update();
	void	UpdateMovieState();
	void	NextMovie();
	LTBOOL	PlayMovies();
	LTBOOL	IsSplashActive();
	void	ShowSplash(char* szName, float fDuration);
	void	DrawSplash(HSURFACE hImage, HSURFACE hScreen, int nUnused1, int nUnused2);
	void	Draw();
	void	UpdateLetterBox();
	void	DrawDebugText(char* szText, int x, int y, int nForeColor, int nBackColor);
	void	ToggleMenu();
	void	ShowMenu(LTBOOL bShow, int nArg);
	void	OnKeyDown(int nKey, int nRep);
	void	OnLButtonUp(int x, int y);
	void	OnLButtonDown(int x, int y);
	void	OnMouseMove(int x, int y);
	LTBOOL	SetMenuMusic(LTBOOL bMusicOn, LTBOOL bMenu);
	void	OnEvent(uint32 dwEventID, uint32 dwParam);	// empty
	void	OnLButtonDblClick(int x, int y);	// empty
	void	OnRButtonDown(int x, int y);		// empty
	void	OnRButtonUp(int x, int y);			// empty
	void	OnRButtonDblClick(int x, int y);	// empty
	void	OnWorldChange();					// empty; OnEnterWorld and OnExitWorld call it
	// The bute manager, the owner's first member
	CLevelLoadButeMgr*	DH_GetLevelLoad() { return &m_pLevelLoadMgr->m_ButeMgr; }

	CDHTextElement		m_aTexts[IM_NUM_TEXTS];
	LTBOOL				m_bSavedGameMusic;
	CMusicState			m_GameMusicState;
	HVIDEO				m_hMovie;
	int					m_nCurMovie;
	LTBOOL				m_bMoviesDone;
	int					m_n24c7c;
	int					m_n24c80;
	float				m_f24c84;
	ILTClient*			m_pClientDE;
	CDHMenuMgr			m_MenuMgr;
	CInterfaceSurfMgr	m_SurfMgr;
	CDHFontMgr			m_FontMgr;
	CDHHud				m_Hud;
	CDHCredits			m_Credits;
	CLevelLoadMgr*		m_pLevelLoadMgr;
	int					m_n265c0;
	LTBOOL				m_bLetterBox;
	LTBOOL				m_bWasLetterBox;
	LTBOOL				m_bEscape;				// Escape pressed while a movie plays
	float				m_fLetterBoxFadeEndTime;
	float				m_fLetterBoxAlpha;
	HSURFACE			m_hLetterBoxSurface;
	HSURFACE			m_hBlackSurface;
	int					m_n265e0;
};

#endif // __INTERFACEMGR_DH_H__
