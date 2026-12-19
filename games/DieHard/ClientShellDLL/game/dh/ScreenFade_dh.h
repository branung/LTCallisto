// The client shell's screen fade, the class ScreenFade_dh.cpp implements

#ifndef __SCREENFADE_DH_H__
#define __SCREENFADE_DH_H__

#include "ltbasedefs.h"
struct DHSFX2F;

class CDHScreenFade
{
public:
	CDHScreenFade();
	~CDHScreenFade();

	LTBOOL	Setup(DHSFX2F* pData);
	void	Term();
	void	Start(DHSFX2F* pData);
	void	Update();
	void	Clear();
	void	UpdateFade();
	LTBOOL	IsFading();
	LTBOOL	IsActive();
	void	Reset();

	int			m_n00;					// the delay has run
	int			m_n04;					// the screen is left dark
	float		m_f08;					// when the fade (or its delay) began
	float		m_f0c;					// the delay
	float		m_f10;					// the start level
	float		m_f14;					// the end level
	float		m_f18;					// the length
	float		m_f1c;					// end - start
	float		m_f20;					// when the fade ended
	LTVector	m_vStartColor;
	LTVector	m_vEndColor;
	int			m_n3c;
	int			m_n40;
	int			m_n44;
	int			m_n48;
	int			m_n4c;
	int			m_n50;					// the fade has ended
};

#endif // __SCREENFADE_DH_H__
