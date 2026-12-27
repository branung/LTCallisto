// Die Hard's bitmap fonts: the font record (DHFont_dh.cpp) and the bute manager that holds them
// (DHFontMgr_dh.cpp), the interface manager's member

#ifndef __DHFONT_H__
#define __DHFONT_H__

#include <string.h>
#include "ltbasedefs.h"
#include "DHButeMgr.h"
#include "DHTList.h"

// An int in retail that carries a pointer (a font, a surface, a string, a sound, an object), pointer sized here
#ifndef intptr_t
#include <stdint.h>
#endif

#define DHFONT_MAX_PAGES	2
#define DHFONT_MAX_CHARS	256

// One character's rectangle on its page
struct DHFONTCHAR
{
	int		nLeft;
	int		nTop;
	int		nRight;
	int		nBottom;
	LTBOOL	bValid;
	int		nPage;	// 0 unless a fifth number is given
};

// One [Font<n>] record
class CDHFont
{
public:
	CDHFont() { Clear(); }
	~CDHFont() { Clear(); }

	void	Clear() { memset(this, 0, sizeof(CDHFont)); m_nId = -1; }

	void	ParseChar(CButeMgr* pBute, char* szTag, char* szKey, DHFONTCHAR* pChar);
	LTBOOL	Init(CButeMgr* pBute, char* szTag, int nId);
	void	LoadSurfaces();
	void	FreeSurfaces();
	intptr_t	GetSurface(int nPage);

	int			m_nId;
	char*		m_szName;
	char*		m_aszFiles[DHFONT_MAX_PAGES];
	intptr_t	m_ahSurfaces[DHFONT_MAX_PAGES];
	DHFONTCHAR	m_aChars[DHFONT_MAX_CHARS];
	int			m_nAvgWidth;
	LTBOOL		m_bAlwaysInMem;
};

class CDHFontMgr : public CGameButeMgr
{
public:
	CDHFontMgr();
	virtual ~CDHFontMgr();

	virtual LTBOOL	Init(const char* szAttributeFile);

	void		Term();
	CDHFont*	GetFont(char* szName);
	CDHFont*	GetFont(int nId);
	// The font by index, as an int
	intptr_t	GetFontArg(int n) { return (intptr_t)GetFont(n); }
	intptr_t	GetFontArg(char* pName) { return (intptr_t)GetFont(pName); }	// The font by name
	void		LoadSurfaces(bool bAll);
	void		FreeSurfaces(bool bAll);

	CTList<CDHFont*>	m_FontList;
};

extern CDHFontMgr* g_pDieHardFontMgr;	// Set by CDHFontMgr::Init

#endif // __DHFONT_H__
