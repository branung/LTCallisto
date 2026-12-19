// The AI marker tool (aimarkers_dh.cpp)

#ifndef __AIMARKERS_DH_H__
#define __AIMARKERS_DH_H__

#include "characterai_dh.h"	// DHAIList

class DHAIMarkers
{
public:
	DHAIMarkers();
	~DHAIMarkers()
	{
		if (m_pPath)
		{
			delete m_pPath;
			m_pPath = LTNULL;
		}
	}

	void	ShowScripts();
	void	HandleMessage(HMESSAGEREAD hRead);
	void	LoadPath();
	void	Update(LTFLOAT fFrameTime);

	DHAIList*	m_pPath;				// the marker path (aimarkers.bin)
	HOBJECT		m_hAI;					// the AI last sent a path message
	HOBJECT		m_hModel;				// the model of the script last reported
	uint32		m_bShow;				// the editor's markers are wanted
};

extern DHAIMarkers g_DHAIMarkers;
extern DHAIMarkers* g_pDHAIMarkers;

#endif // __AIMARKERS_DH_H__
