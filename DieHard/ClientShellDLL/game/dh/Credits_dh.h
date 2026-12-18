// Die Hard's scrolling credits (Credits_dh.cpp)

#ifndef __CREDITS_DH_H__
#define __CREDITS_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHArray.h"
#include "DHCtrl.h"
struct DHCREDITLINE;

class CDHCredits
{
public:
	CDHCredits();
	virtual ~CDHCredits();

	void	Reset(LTBOOL bUnused);
	int		Init(char* szFile);
	void	SetScreen(int nWidth, int nHeight);
	void	Draw();
	void	DrawLine(char* szText, int x, int y, int nAlign, DHCOLOR3 color, int nFont);
	void	HandleMessage(HMESSAGEREAD hMessage);
	void	Start(LTBOOL bStart, int nMode);
	void	Update();
	void	Done();
	void	Parse(char* pBuf, int nLen);

	CDHArray<DHCREDITLINE>	m_Lines;
	LTBOOL		m_bActive;
	float		m_fY;	// The scroll offset
	int			m_nWidth;
	int			m_nHeight;
	float		m_fSpeed;	// 60 a second
	int			m_nMode;	// The message's second byte
	LTBOOL		m_bStopped;	// The last line reached the center
	LTBOOL		m_bStopped2;
	LTBOOL		m_bVisible;
};

#endif // __CREDITS_DH_H__
