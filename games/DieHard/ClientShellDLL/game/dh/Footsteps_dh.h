// Die Hard's footstep music player, the class Footsteps_dh.cpp implements

#ifndef __FOOTSTEPS_DH_H__
#define __FOOTSTEPS_DH_H__

#include <windows.h>
#include "ltbasedefs.h"

// The footstep player
class CDHFootsteps
{
public:
	CDHFootsteps(HWND hWnd);
	~CDHFootsteps();

	void	SetVolume(uint32 nVolume);
	void	SetSurface(int nSurface);
	void	SetState(int nState);
	void	SetTempo(float fTempo);

	char	m_szFile[256];				// "...MasterFootsteps.dla"
	char	m_szSynth[256];				// "MasterFootsteps"
	char	m_szDLS[256];				// "MasterFootsteps.data\nakatomi2.dls"
	char	m_szPresetFile[256];
	char	m_szPreset[256];
	char	m_szAutoStep[256];			// "autostep"
	char	m_szDLSFile[256];			// "dlsFile"
	char	m_szManualStep[256];		// "manualStep"
	char	m_szJump[256];				// "jump"
	char	m_szSpeed[256];				// "Speed"
	uint32	m_hDLSFile;
	uint32	m_hAutoStep;
	uint32	m_hJump;
	uint32	m_hManualStep;
	uint32	m_hSpeed;
	uint32	m_hEngine;
	uint32	m_hSound;
};

#endif // __FOOTSTEPS_DH_H__
