// ----------------------------------------------------------------------- //
//
// MODULE  : PadControls.h
//
// PURPOSE : A game controller's sticks and default layout
//
// ----------------------------------------------------------------------- //

#ifndef __PAD_CONTROLS_H__
#define __PAD_CONTROLS_H__

#include "ltbasetypes.h"

// The default look sensitivity, the middle of the joystick page's slider
#define PAD_LOOK_SENSITIVITY	0.51f

// A controller is plugged in
bool PadConnected();

// A controller is plugged in and "Use joystick" is on
bool PadSticksActive();

// This frame's turn and look, in radians. With *pbFixed set, *pfPitch is the
// view's pitch itself ("Fixed by position")
void PadGetLook(float fFrameTime, float fZoomDivisor, float *pfYaw, float *pfPitch, bool *pbFixed);

// The move stick, -1 to 1 on each axis, right and backward positive. False at rest
bool PadGetMove(float *pfStrafe, float *pfBackward);

// Binds the default layout. Without bForce, only if nothing is bound to a controller
void PadApplyLayout(bool bForce);

#endif // __PAD_CONTROLS_H__
