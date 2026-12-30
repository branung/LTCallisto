// ----------------------------------------------------------------------- //
//
// MODULE  : PadControls.cpp
//
// PURPOSE : A game controller's sticks and default layout
//
// The engine writes each stick axis to the console variable named after its
// action (AxisYaw, AxisPitch, AxisLeftRight, AxisForwardBackward) every frame
//
// ----------------------------------------------------------------------- //

#include "Stdafx.h"
#include "PadControls.h"
#include "ClientUtilities.h"
#include "CommandIDs.h"
#include <math.h>

#define PAD_DEFAULT_LAYOUT	1

bool PadConnected()
{
	return GetConsoleInt("PadConnected", 0) != 0;
}

bool PadSticksActive()
{
	return PadConnected() && GetConsoleInt("UseJoystick", 0) != 0;
}

// A stick's position past its dead zone, -1 to 1. The saved dead zone is
// multiplied by the sensitivity
static float PadAxis(char *pAction, float fFullTilt, float *pfSensitivity)
{
	char szVar[64];
	sprintf(szVar, "%sScale", pAction);
	float fScale = GetConsoleFloat(szVar, 1.0f);
	if (fScale < 0.001f) fScale = 0.001f;
	if (pfSensitivity) *pfSensitivity = fScale;

	sprintf(szVar, "%sDeadZone", pAction);
	float fDeadZone = GetConsoleFloat(szVar, 0.0f) / fScale;
	if (fDeadZone < 0.0f) fDeadZone = 0.0f;
	if (fDeadZone > 0.95f) fDeadZone = 0.95f;

	float fValue = GetConsoleFloat(pAction, 0.0f) / (fScale * fFullTilt);
	float fAbs = (float)fabs(fValue);
	if (fAbs <= fDeadZone) return 0.0f;

	fAbs = (fAbs - fDeadZone) / (1.0f - fDeadZone);
	if (fAbs > 1.0f) fAbs = 1.0f;
	return (fValue < 0.0f) ? -fAbs : fAbs;
}

void PadGetLook(float fFrameTime, float fZoomDivisor, float *pfYaw, float *pfPitch, bool *pbFixed)
{
	*pfYaw = 0.0f;
	*pfPitch = 0.0f;
	*pbFixed = false;

	if (!PadSticksActive()) return;

	// Small tilts aim finely
	float fCurve = GetConsoleFloat("PadLookCurve", 2.0f);
	float fSensitivity;

	float fTilt = PadAxis("AxisYaw", 1.0f, &fSensitivity);
	if (fTilt != 0.0f)
	{
		float fRate = (float)pow(fabs(fTilt), fCurve) * GetConsoleFloat("PadYawRate", 3.5f);
		fRate *= fSensitivity / PAD_LOOK_SENSITIVITY;
		*pfYaw = ((fTilt < 0.0f) ? -fRate : fRate) * fFrameTime / fZoomDivisor;
	}

	if (GetConsoleInt("FixedAxisPitch", 0) != 0)
	{
		// Bound over a quarter turn each way
		fTilt = PadAxis("AxisPitch", MATH_HALFPI, &fSensitivity);
		*pfPitch = fTilt * fSensitivity * MATH_HALFPI;
		*pbFixed = true;
		return;
	}

	fTilt = PadAxis("AxisPitch", 1.0f, &fSensitivity);
	if (fTilt != 0.0f)
	{
		float fRate = (float)pow(fabs(fTilt), fCurve) * GetConsoleFloat("PadPitchRate", 2.5f);
		fRate *= fSensitivity / PAD_LOOK_SENSITIVITY;
		*pfPitch = ((fTilt < 0.0f) ? -fRate : fRate) * fFrameTime / fZoomDivisor;
	}
}

bool PadGetMove(float *pfStrafe, float *pfBackward)
{
	*pfStrafe = 0.0f;
	*pfBackward = 0.0f;

	// With PadAnalog 0, any tilt past the dead zone is full speed
	if (!PadSticksActive() || GetConsoleInt("PadAnalog", 1) == 0) return false;

	// A higher sensitivity reaches full speed at a smaller tilt
	float fSensitivity;
	float fStrafe = PadAxis("AxisLeftRight", 1.0f, &fSensitivity) * fSensitivity;
	float fBackward = PadAxis("AxisForwardBackward", 1.0f, &fSensitivity) * fSensitivity;

	if (fStrafe < -1.0f) fStrafe = -1.0f;
	if (fStrafe > 1.0f) fStrafe = 1.0f;
	if (fBackward < -1.0f) fBackward = -1.0f;
	if (fBackward > 1.0f) fBackward = 1.0f;

	*pfStrafe = fStrafe;
	*pfBackward = fBackward;
	return fStrafe != 0.0f || fBackward != 0.0f;
}

// ----------------------------------------------------------------------- //

// The sticks are written the way the joystick page writes them, so it can read them
static char* s_aPadLayout[] =
{
	"AddAction AxisYaw -10001",
	"AddAction AxisPitch -10002",
	"AddAction AxisLeftRight -10003",
	"AddAction AxisForwardBackward -10004",

	"rangebind \"Joystick 1\" \"Rx-axis\" 0 0 \"AxisYaw\"",
	"rangescale \"Joystick 1\" \"Rx-axis\" 0.51 -1.0 1.0 0.0",
	"+AxisYawDeadZone 0.102",
	"+AxisYawScale 0.51",
	"rangebind \"Joystick 1\" \"Ry-axis\" 0 0 \"AxisPitch\"",
	"rangescale \"Joystick 1\" \"Ry-axis\" 0.51 -1.0 1.0 0.0",
	"+AxisPitchDeadZone 0.102",
	"+AxisPitchScale 0.51",
	"+FixedAxisPitch 0",
	"rangebind \"Joystick 1\" \"Y-axis\" 0 0 \"AxisForwardBackward\" 0.199 1.001 \"Backward\" -0.199 -1.001 \"Forward\"",
	"rangescale \"Joystick 1\" \"Y-axis\" 1.0 -1.0 1.0 0.0",
	"+AxisForwardBackwardDeadZone 0.2",
	"+AxisForwardBackwardScale 1.0",
	"rangebind \"Joystick 1\" \"X-axis\" 0 0 \"AxisLeftRight\" 0.199 1.001 \"StrafeRight\" -0.199 -1.001 \"StrafeLeft\"",
	"rangescale \"Joystick 1\" \"X-axis\" 1.0 -1.0 1.0 0.0",
	"+AxisLeftRightDeadZone 0.2",
	"+AxisLeftRightScale 1.0",

	"rangebind \"Joystick 1\" \"Right Trigger\" 0 0 \"Fire\"",
	"rangebind \"Joystick 1\" \"Left Trigger\" 0 0 \"ToggleZoom\"",
	"rangebind \"Joystick 1\" \"Button 0\" 0 0 \"Jump\"",			// A
	"rangebind \"Joystick 1\" \"Button 1\" 0 0 \"Duck\"",			// B
	"rangebind \"Joystick 1\" \"Button 2\" 0 0 \"Activate\"",		// X
	"rangebind \"Joystick 1\" \"Button 3\" 0 0 \"Reload\"",			// Y
	"rangebind \"Joystick 1\" \"Button 4\" 0 0 \"PrevWeapon\"",		// LB
	"rangebind \"Joystick 1\" \"Button 5\" 0 0 \"NextWeapon\"",		// RB
	"rangebind \"Joystick 1\" \"Button 6\" 0 0 \"Mission\"",		// Back
	"rangebind \"Joystick 1\" \"Button 8\" 0 0 \"RunLock\"",		// left stick click
	"rangebind \"Joystick 1\" \"Button 9\" 0 0 \"FlashLight\"",		// right stick click
	"rangebind \"Joystick 1\" \"Button 12\" 0 0 \"NextAmmo\"",		// D-pad up
	"rangebind \"Joystick 1\" \"Button 13\" 0 0 \"HolsterWeapon\"",	// D-pad down
	"rangebind \"Joystick 1\" \"Button 14\" 0 0 \"Inventory\"",		// D-pad left
	"rangebind \"Joystick 1\" \"Button 15\" 0 0 \"Score\"",			// D-pad right

	"+UseJoystick 1",
};

void PadApplyLayout(bool bForce)
{
	if (!g_pLTClient) return;

	// Older configs don't have this action
	g_pLTClient->RunConsoleString("AddAction ToggleZoom 81");

	// The bumpers turn menu pages
	if (!g_pLTClient->GetConsoleVar("PadMenuLB")) g_pLTClient->RunConsoleString("+PadMenuLB 33");
	if (!g_pLTClient->GetConsoleVar("PadMenuRB")) g_pLTClient->RunConsoleString("+PadMenuRB 34");

	int nLayout = GetConsoleInt("PadDefaultLayout", 0);
	if (!bForce && nLayout >= PAD_DEFAULT_LAYOUT) return;

	DeviceBinding* pBindings = g_pLTClient->GetDeviceBindings(DEVICETYPE_JOYSTICK);
	DeviceBinding* ptr;

	if (!bForce && nLayout == 0)
	{
		// Keep the player's own bindings. An unbound control has an empty action
		bool bOwn = false;
		for (ptr = pBindings; ptr; ptr = ptr->pNext)
		{
			if (ptr->pActionHead && ptr->pActionHead->strActionName[0]) bOwn = true;
		}
		if (bOwn)
		{
			g_pLTClient->FreeDeviceBindings(pBindings);
			return;
		}
	}

	// Clear any old bindings
	for (ptr = pBindings; ptr; ptr = ptr->pNext)
	{
		char szCmd[256];
		sprintf(szCmd, "rangebind \"Joystick 1\" \"%s\" 0 0 \"\"", ptr->strTriggerName);
		g_pLTClient->RunConsoleString(szCmd);
	}
	if (pBindings) g_pLTClient->FreeDeviceBindings(pBindings);

	for (int i = 0; i < (int)(sizeof(s_aPadLayout) / sizeof(s_aPadLayout[0])); i++)
	{
		g_pLTClient->RunConsoleString(s_aPadLayout[i]);
	}
	WriteConsoleInt("PadDefaultLayout", PAD_DEFAULT_LAYOUT);
}
