#include "bdefs.h"
#include "videomgr.h"

#ifdef ENABLE_SMACKER
#include "../win/smackervideomgrimpl.h"
#endif

extern int32 g_CV_VideoDebug;

void VideoMgr::UpdateVideos()
{
	uint32 nRunning = 0;
	for (MPOS pos = m_Videos; pos; )
	{
		VideoInst *pVideo = m_Videos.GetNext(pos);

		pVideo->Update();

		if (pVideo->GetVideoStatus() == LT_OK)
			++nRunning;
	}

	if (g_CV_VideoDebug)
		dsi_ConsolePrint("%d videos, %d active", m_Videos.GetSize(), nRunning);
}

void VideoMgr::OnRenderInit()
{
	for (MPOS pos = m_Videos; pos; )
		m_Videos.GetNext(pos)->OnRenderInit();
}

void VideoMgr::OnRenderTerm()
{
	for (MPOS pos = m_Videos; pos; )
		m_Videos.GetNext(pos)->OnRenderTerm();
}

// NULL in a build with no movie player. ILTVideoMgr then answers an error, and the games go on without the movie
VideoMgr* CreateVideoMgr(const char *)
{
#ifdef ENABLE_SMACKER
	VideoMgr *pMgr;
	LT_MEM_TRACK_ALLOC(pMgr = new SmackerVideoMgr(), LT_MEM_TYPE_MISC);
	return pMgr;
#else
	return NULL;
#endif
}
