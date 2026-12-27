/*!
    LithFontMgr.h: LT2's font manager umbrella, for AVP2's client shell. It is LT2's header with two changes:
    the sibling headers are included by name from lithshared/lithfontmgr, because LT2's relative Windows paths
    resolve only from inside that directory, and the #pragma comment(lib) block is dropped.
    lt2_lithfont.cpp implements it. NOLF never includes it.
*/

#ifndef _LITHTECH_FONT_MGR_H_
#define _LITHTECH_FONT_MGR_H_

#include "LithFontDefs.h"
#include "lithbitmapfont.h"
#include "lithsystemfont.h"
#include "lithcursor.h"

extern LithFont*	CreateLithFont(ILTClient *pClient, LITHFONTCREATESTRUCT *lfCS, LTBOOL bEnglish = LTTRUE);
extern void			FreeLithFont(LithFont* lf);
extern LithCursor*	CreateLithCursor(ILTClient *pClient, LITHCURSORCREATESTRUCT *lcCS);
extern void			FreeLithCursor(LithCursor* lc);

//*********************************************************************************
// Use this class if you want the fonts and cursors managed for you and accessible
// by their reference names or indexes

class LithFontMgr
{
	public:
		// Constructors and destructors
		LithFontMgr();
		~LithFontMgr();

		// Initialization and deallocation functions
		void	Init(ILTClient *pClient, LTBOOL bEnglish);
		void	Free();

		// Font functions
		LithFont*	AddFont(LITHFONTCREATESTRUCT *lfCS, int nIndex = -1);	// -1 places the font at the first available slot
		LTBOOL		DeleteFont(int nIndex);
		LTBOOL		DeleteFont(char *szName);

		LithFont*	Font(int nIndex);
		LithFont*	Font(char *szName);

		// Cursor functions
		LithCursor*	AddCursor(LITHCURSORCREATESTRUCT *lcCS, int nIndex = -1);// -1 places the cursor at the first available slot
		LTBOOL		DeleteCursor(int nIndex);
		LTBOOL		DeleteCursor(char *szName);

		LithCursor*	Cursor(int nIndex);
		LithCursor*	Cursor(char *szName);

		// Easy drawing functions
		LTBOOL		Draw(int nCursor, HSTRING szString);
		LTBOOL		Draw(char *szCursor, HSTRING szString);
		LTBOOL		Draw(int nCursor, int nFont, HSTRING szString);
		LTBOOL		Draw(char *szCursor, char *szFont, HSTRING szString);

	protected:
		// Client data
		ILTClient		*m_pClient;

		// Font data
		LithFont		*m_pFontList[LTF_MGR_MAX_FONTS];

		// Cursor data
		LithCursor		*m_pCursorList[LTF_MGR_MAX_CURSORS];

		// FontMgr data
		LTBOOL			m_bEnglish;
};

//*********************************************************************************

#endif // _LITHTECH_FONT_MGR_H_
