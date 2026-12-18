// The text element the server drives, the class TextElement_dh.cpp implements

#ifndef __TEXTELEMENT_DH_H__
#define __TEXTELEMENT_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHFont.h"

#define DHTEXT_MAX_LINES	50

class CDHTextElement
{
public:
	CDHTextElement();
	void	Set(char* szText, int nScreenAnchor, int nTextAnchor, float x, float y, char* szFont, float fDuration, int nColor);
	void	UpdatePosition();
	void	Read(HMESSAGEREAD hMessage);
	LTBOOL	IsShown();
	void	Update();
	void	Draw();

	int		m_n0;
	int		m_nLines;
	char	m_aszLines[DHTEXT_MAX_LINES][256];
	float	m_fDuration;					// shared out among the lines by length
	float	m_fNextTime;					// when the next line shows
	uint8	m_Pad3210[0x100];
	char	m_szFont[0x14];
	int		m_n3324;
	int		m_n3328;
	uint8	m_Pad332c[4];
	uint8	m_a3330[0x54];					// cleared by the constructor
	int		m_nColor;						// 0 the usual tint, 1 red
	int		m_nX;
	int		m_nY;
	LTBOOL	m_bActive;
	int		m_nCurLine;
	CDHFont*	m_pFont;
	int		m_nTextAnchor;
	int		m_nScreenAnchor;
	float	m_fX;
	float	m_fY;
	HOBJECT	m_hObject;						// shown only within 800 units of it
	uint8	m_Pad33b0[0x3ab0 - 0x33b0];
	int		m_n3ab0;
	uint8	m_Pad3ab4[4];
};

#endif // __TEXTELEMENT_DH_H__
