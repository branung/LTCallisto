#ifndef __JOYSTICKMENU_H
#define __JOYSTICKMENU_H

#include "BaseMenu.h"
#include "Slider.h"

// Rebuilt for a game controller, which the 1998 one-stick menu could not bind
#define NUM_PAD_CONTROLS	14

class CJoystickMenu : public CBaseMenu
{
public:

	CJoystickMenu();

	virtual LTBOOL		Init (ILTClient* pClientDE, CRiotMenu* pRiotMenu, CBaseMenu* pParent, int nScreenWidth, int nScreenHeight);
	virtual void		ScreenDimsChanged (int nScreenWidth, int nScreenHeight);
	virtual void		Reset();
	
	virtual LTBOOL		LoadAllSurfaces()		{ return LoadSurfaces(); }
	virtual void		UnloadAllSurfaces()		{ UnloadSurfaces(); }

	virtual void		Up();
	virtual void		Down();
	virtual void		Left();
	virtual void		Right();
	virtual void		PageUp();
	virtual void		PageDown();
	virtual void		Home();
	virtual void		End();
	virtual void		Return();
	virtual void		Esc();

	virtual void		Draw (HSURFACE hScreen, int nScreenWidth, int nScreenHeight, int nTextOffset = 0);

	LTBOOL				JoystickEnabled()		{ return m_bJoystickEnabled; }
	LTBOOL				JoystickMenuDisabled()	{ return m_bJoystickMenuDisabled; };

protected:

	virtual LTBOOL		LoadSurfaces();
	virtual void		UnloadSurfaces();

	virtual void		PostCalculateMenuDims();

	void				FitSecondColumn();
	void				SetValueSurface (int nItem, const char* pText);
	void				SetValueSurface (int nItem, int nStringID);
	void				RefreshValueSurfaces();

	void				ReadControlSelections();
	void				BindPadControl (int nControl);
	void				ApplyPadSticks();
	void				ApplyDefaultLayout();
	void				SelectionChanging (LTBOOL bLeaving);
	void				Change (int nDirection);

protected:

	int					m_nSecondColumn;

	LTBOOL				m_bJoystickEnabled;

	LTBOOL				m_bJoystickMenuDisabled;

	int					m_nLookSensitivity;		// slider position, 0..10
	LTBOOL				m_bSwapSticks;
	LTBOOL				m_bMenuQuickSaves;		// PadMenuQuickSaves, on by default
	int					m_nControlSelections[NUM_PAD_CONTROLS];	// g_CommandArray positions

	CSlider				m_sliderLookSensitivity;
	GENERIC_ITEM		m_JoySettings[MAX_GENERIC_ITEMS];
};

#endif
