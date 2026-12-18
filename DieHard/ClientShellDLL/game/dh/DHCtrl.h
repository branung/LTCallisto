// Die Hard's menu controls: the base class every control derives from and the controls the menus build.
// NOLF has none of these, because its folders use CLTGUICtrl.

#ifndef __DHCTRL_H__
#define __DHCTRL_H__

#include <string.h>
#include "ltbasedefs.h"

// An int in retail that carries a pointer (a font, a surface, a string, a sound, an object), pointer sized here
#ifndef intptr_t
#include <stdint.h>
#endif

class ILTClient;

// The game's SETRGB style color, passed by value as three bytes
struct DHCOLOR3
{
	uint8	r;
	uint8	g;
	uint8	b;
};

// ----------------------------------------------------------------------- //
// The base control (DHCtrl_dh.cpp)
// ----------------------------------------------------------------------- //

class CDHCtrl
{
public:
	CDHCtrl(int x, int y, int w, int h, char* szText, int nId, int nCommand, int nFont);

	virtual intptr_t	GetCommand();
	virtual void	SetCommand(intptr_t nCommand);
	virtual ~CDHCtrl();
	virtual void	Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected) = 0;
	virtual LTBOOL	HitTest(int x, int y);
	virtual void	OnKeyDown(int nKey, int nRep);
	virtual void	OnLButtonUp(int x, int y);
	virtual void	OnLButtonDown(int x, int y);
	virtual void	V20(int a, int b);
	virtual void	V24(int a, int b);
	virtual void	V28(int a, int b);
	virtual void	V2c(int a, int b);
	virtual void	OnMouseMove(int x, int y);
	virtual void	OnLoseFocus();
	virtual void	OnGetFocus();
	virtual void	SetMenu(int nMenu);
	virtual void	OnLeft(int nMenu);
	virtual void	OnRight(int nMenu);

	void	SetRect(int x, int y, int w, int h);
	void	GetRect(int* px, int* py, int* pw, int* ph);
	int		GetId();
	LTBOOL	IsCaptured();

	int		m_nX;
	int		m_nY;
	int		m_nWidth;
	int		m_nHeight;
	char	m_szText[256];
	int		m_nId;
	int		m_nCommand;
	LTBOOL	m_bCaptured;	// The control holds the input (DHMenu_dh.cpp)
	intptr_t	m_hFont;	// From DieHard_GetFont
	int		m_nIndex;	// Its index in the menu
	uint32	m_dwFlags;	// 1 disabled/hidden
};

// ----------------------------------------------------------------------- //
// The derived controls. Their constructors keep the parameter types the menu
// calls them with; where a parameter is really a string, the body casts it.
// ----------------------------------------------------------------------- //

// An on/off toggle (DHCtrls_dh.cpp)
class CDHOnOffCtrl : public CDHCtrl
{
public:
	CDHOnOffCtrl(int x, int y, int w, int h, char* szText, int bValue, intptr_t szOn, intptr_t szOff, int nId, int nFont);
	virtual ~CDHOnOffCtrl();

	virtual intptr_t	GetCommand();
	virtual void	SetCommand(intptr_t nCommand);
	virtual void	Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected);
	virtual void	OnLButtonUp(int x, int y);
	virtual void	OnLeft(int nMenu);
	virtual void	OnRight(int nMenu);

	LTBOOL	m_bValue;
	char	m_szOn[20];
	char	m_szOff[20];
};

// A key binding (DHCtrls_dh.cpp). Its "text" is the binding record the controls object owns.
struct DHBINDING;
struct DHDEVICEINPUT;
class CDHBindingCtrl : public CDHCtrl
{
public:
	CDHBindingCtrl(int x, int y, int w, int h, char* pBinding, int nId, int nFont);
	virtual ~CDHBindingCtrl();

	virtual intptr_t	GetCommand();	// The binding
	virtual void	Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected);
	virtual void	OnLButtonUp(int x, int y);
	virtual void	OnLoseFocus();

	void	UpdateText();
	void	StartCapture();
	void	OnDeviceInput(int nDevice, char* szControl, DHDEVICEINPUT* pInput, char* szCode);
	void	StopCapture();
	void	PollDevices();

	LTBOOL		m_bCapturing;
	char		m_szValue[100];
	DHBINDING*	m_pBinding;
	LTBOOL		m_bSkipClick;	// Set by the mouse's third button
};

// A text field (DHCtrls_dh.cpp)
class CDHEditCtrl : public CDHCtrl
{
public:
	CDHEditCtrl(int x, int y, int w, int h, char* szText, intptr_t szValue, int nId, int nFont);
	virtual ~CDHEditCtrl();

	virtual intptr_t	GetCommand();	// The text
	virtual void	SetCommand(intptr_t nCommand);
	virtual void	Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected);
	virtual void	OnKeyDown(int nKey, int nRep);
	virtual void	OnLButtonUp(int x, int y);

	char	m_szValue[256];
	char	m_szBackup[256];	// Restored by Escape
	int		m_nCursor;
	int		m_nValueX;	// 150
};

// A list the arrows cycle through (DHCtrls_dh.cpp)
#define DHCTRL_MAX_ITEMS	120
class CDHCycleCtrl : public CDHCtrl
{
public:
	CDHCycleCtrl(int x, int y, int w, int h, char* szText, int nCur, int nId, int nFont);
	virtual ~CDHCycleCtrl();

	virtual intptr_t	GetCommand();
	virtual void	SetCommand(intptr_t nCommand);
	virtual void	Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected);
	virtual void	OnLButtonUp(int x, int y);
	virtual void	OnLeft(int nMenu);
	virtual void	OnRight(int nMenu);

	void	SelectItem(int n);	// Select an item if it exists
	void	AddItem(char* szText);

	uint32	m_nCur;
	uint32	m_nItems;
	char	m_aszItems[DHCTRL_MAX_ITEMS][100];
};

// A slider over an integer range (DHCtrlSlider_dh.cpp).
// Its value indexes its own list of labels, which the menu builder fills with DH_AddNumbers.
#define DHSLIDER_MAX_ITEMS	150
class CDHSliderCtrl : public CDHCtrl
{
public:
	CDHSliderCtrl(int x, int y, int w, int h, char* szText, int nValue, int nMin, int nMax, int nId, int nFont);
	virtual ~CDHSliderCtrl() {}

	virtual intptr_t	GetCommand() { return m_nValue; }
	virtual void	SetCommand(intptr_t nCommand) { m_nValue = nCommand; }
	virtual void	Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected);
	virtual void	OnLButtonUp(int x, int y);
	virtual void	OnLButtonDown(int x, int y);
	virtual void	OnMouseMove(int x, int y);
	virtual void	OnLoseFocus();
	virtual void	SetMenu(int nMenu);	// Reports the value
	virtual void	OnLeft(int nMenu);
	virtual void	OnRight(int nMenu);

	void	AddItem(char* szText);
	void	SetFromMouse(int x, int y);

	int		m_nValue;
	int		m_nItems;
	int		m_nMin;
	int		m_nMax;
	char	m_aszItems[DHSLIDER_MAX_ITEMS][10];
	LTBOOL	m_bDragging;
	int		m_n71c;
};

// A text item, the menu's titles and its plain entries (DHCtrlText_dh.cpp).
// It plays a sound when it gains the selection, unless its command is -1.
class CDHCtrlText : public CDHCtrl
{
public:
	CDHCtrlText(int x, int y, int w, int h, char* szText, int nCommand, int nFont);
	virtual ~CDHCtrlText() {}

	virtual intptr_t	GetCommand() { return (intptr_t)m_szText; }
	virtual void	SetCommand(intptr_t nCommand) { strcpy(m_szText, (char*)nCommand); }
	virtual void	Draw(ILTClient* pLTClient, intptr_t nArg, LTBOOL bSelected);

	int		m_nTextCommand;	// -1 for a title
	LTBOOL	m_bFocused;
};

#endif // __DHCTRL_H__
