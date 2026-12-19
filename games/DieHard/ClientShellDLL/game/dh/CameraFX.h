// Die Hard's camera effect: NOLF's CameraFX.h with a field of view. SFXMgr_dh.cpp implements it.
// ----------------------------------------------------------------------- //
//
// MODULE  : CameraFX.h
//
// PURPOSE : Camera special fx class - Definition
//
// CREATED : 5/20/98
//
// ----------------------------------------------------------------------- //

#ifndef __CAMERA_FX_H__
#define __CAMERA_FX_H__

#include "SpecialFX.h"

// DIEHARD: a field of view after NOLF's three fields
struct CAMCREATESTRUCT : public SFXCREATESTRUCT
{
	CAMCREATESTRUCT();

	LTBOOL		bAllowPlayerMovement;
	uint8		nCameraType;
	LTBOOL		bIsListener;
	LTFLOAT		fFOV;
};

inline CAMCREATESTRUCT::CAMCREATESTRUCT()
{
	bAllowPlayerMovement	= LTFALSE;
	fFOV					= 0.0f;
	nCameraType				= 0;
	bIsListener				= LTFALSE;
}

// DIEHARD: Die Hard's camera effect carries a field of view that a server
// message can move to a new value over a time
class CCameraFX : public CSpecialFX
{
	public :

		CCameraFX();

		virtual LTBOOL Update();

		LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);

		virtual LTBOOL OnServerMessage(HMESSAGEREAD hMessage);

		LTBOOL   AllowPlayerMovement()   const { return m_bAllowPlayerMovement; }
		uint8    GetType()               const { return m_nCameraType; }
		LTBOOL   IsListener()            const { return m_bIsListener; }
		LTFLOAT  GetFOV()                const { return m_fFOV; }	// The shell camera's

	protected :

		LTBOOL		m_bAllowPlayerMovement;
		uint8		m_nCameraType;
		LTBOOL		m_bIsListener;
		LTFLOAT		m_fFOV;
		LTFLOAT		m_fStartFOV;
		LTFLOAT		m_fEndFOV;
		LTFLOAT		m_fFOVTime;
		LTFLOAT		m_fFOVStartTime;
};

#endif // __CAMERA_FX_H__