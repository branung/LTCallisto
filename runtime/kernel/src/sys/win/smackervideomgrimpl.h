// Smacker (.smk) video, the LT1 games' movie format, decoded by libsmacker and drawn through the D3D9 device as DShowVideoInst draws.
// The manager also plays Bink 1 (.bik) through BinkFFmpegVideoInst when ENABLE_BINK_FFMPEG is on.

#ifndef __SMACKERVIDEOMGRIMPL_H__
#define __SMACKERVIDEOMGRIMPL_H__

#ifndef __VIDEOMGR_H__
#include "videomgr.h"
#endif
#ifdef _WIN32
#include "dshowvideomgrimpl.h"
typedef DShowVideoMgr SmackerVideoMgrBase;
#else
typedef VideoMgr SmackerVideoMgrBase;		// No DirectShow, so any other format is refused
#endif

struct IDirect3DDevice9;
struct IDirect3DTexture9;
struct smk_t;

class SmackerVideoMgr : public SmackerVideoMgrBase
{
public:
	// A .smk, and with ENABLE_BINK_FFMPEG a .bik, is played here, and anything else goes to DirectShow
	virtual LTRESULT	CreateScreenVideo(const char *pFilename, uint32 flags, VideoInst* &pVideo);
};


class SmackerVideoInst : public VideoInst
{
public:
						SmackerVideoInst(SmackerVideoMgr *pMgr);

	LTRESULT			InitVideo(const char *pFilename, uint32 flags);

	virtual void		Release();
	virtual void		OnRenderInit();
	virtual void		OnRenderTerm();
	virtual LTRESULT	Update();
	virtual LTRESULT	DrawVideo();
	virtual LTRESULT	GetVideoStatus();

protected:
	virtual				~SmackerVideoInst();

private:
	void				Term();
	void				QueueAudio();
	bool				UploadFrame();

	SmackerVideoMgr		*m_pMgr;
	smk_t				*m_pSmk;

	uint32				m_nWidth, m_nHeight;	// The decoded frame
	uint32				m_nShownHeight;			// With the file's line doubling
	uint32				m_nFrames;
	uint32				m_nFrame;				// The frame decoded now
	double				m_fFrameUS;				// Microseconds per frame

	uint64				m_nStartCount;			// SDL performance counter at frame 0
	bool				m_bDirty;				// Decoded but not yet in the texture
	bool				m_bFinished;

	uint32				m_AudioDevice;			// SDL_AudioDeviceID, 0 for none

	IDirect3DTexture9	*m_pTexture;
	uint32				m_nTexWidth, m_nTexHeight;
};

// Saves the device states a movie's picture changes and puts them back when it goes out of scope.
// Left changed, the first menu after a movie draws its transparent parts solid.
class MovieDrawStates
{
public:
	explicit MovieDrawStates(IDirect3DDevice9 *pDevice);
	~MovieDrawStates();

private:
	MovieDrawStates(const MovieDrawStates &);
	MovieDrawStates &operator=(const MovieDrawStates &);

	enum { kRenderStates = 4, kStageStates = 6, kSamplerStates = 2 };
	IDirect3DDevice9	*m_pDevice;
	unsigned long		m_nRender[kRenderStates];
	unsigned long		m_nStage[kStageStates];
	unsigned long		m_nSampler[kSamplerStates];
};

#endif
