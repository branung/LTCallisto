// The settings object's records, a key binding and a joystick axis

#ifndef __GAMESETTINGSTYPES_DH_H__
#define __GAMESETTINGSTYPES_DH_H__

#include "ltbasedefs.h"


// One binding
struct DHBINDING
{
	int		nCommand;					// the action number
	int		nFlags;
	char	szAction[25];
	char	szName[25];					// what the menu shows
	char	szKey[50];					// the control's name
	char	szCode[52];					// "##<code>"
	int		nDevice;
	int		nPrevDevice;
	char	szPrevKey[50];
	char	szPrevCode[50];
};

#define DH_MAX_BINDINGS		200
#define DH_MAX_JOYOBJECTS	128

// One joystick axis's settings: the axis's index in the joystick object list, a dead zone,
// and whether it is inverted
struct DHAXISSETTING
{
	int		m_n00;
	uint16	m_nMapping;					// "<Axis>AxisMapping"
	uint16	m_nDeadZone;				// "<Axis>AxisDeadZone"
	uint16	m_n08;
	uint16	m_n0a;
	int		m_bInvert;					// "<Axis>AxisInvert"
};

#endif
