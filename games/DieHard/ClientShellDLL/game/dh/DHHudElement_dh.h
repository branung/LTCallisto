// The HUD's sliding surface element (DHHudElement_dh.cpp)

#ifndef __DHHUDELEMENT_DH_H__
#define __DHHUDELEMENT_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"

class CDHHudElement
{
public:
	CDHHudElement();
	virtual ~CDHHudElement() { Reset(LTTRUE); }

	void	Reset(LTBOOL bFree);
	LTBOOL	Init(char* szFile, int nWidth, int nHeight);
	LTBOOL	Update(HSURFACE hDest, LTRect* pSrc, float fStep);
	void	Draw(HSURFACE hDest, LTRect* pSrc);
	void	SetPos(int x, int y);
	void	SetHome(int x, int y, LTBOOL bNow);
	LTBOOL	IsHome();
	// Inline setters, the target first (as SetPos)
	void	SetX(int x) { m_nTargetX = x; m_nX = x; }
	void	SetY(int y) { m_nTargetY = y; m_nY = y; }

	HSURFACE	m_hSurface;
	int			m_nX;
	int			m_nY;
	int			m_nTargetX;
	int			m_nTargetY;
	int			m_nHomeX;
	int			m_nHomeY;
	int			m_nWidth;
	int			m_nHeight;
	uint32		m_dwTransColor;
	LTBOOL		m_bVisible;
	float		m_fSpeed;
};

#endif // __DHHUDELEMENT_DH_H__
