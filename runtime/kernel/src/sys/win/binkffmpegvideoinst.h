// Bink 1 (.bik) video - decoded by the LTJS fork's FFmpeg - cut down to Bink and drawn as SmackerVideoInst draws

#ifndef __BINKFFMPEGVIDEOINST_H__
#define __BINKFFMPEGVIDEOINST_H__

#ifndef __VIDEOMGR_H__
#include "videomgr.h"
#endif

#include <vector>

struct IDirect3DTexture9;
struct AVFormatContext;
struct AVIOContext;
struct AVCodecContext;
struct AVPacket;
struct AVFrame;
class SmackerVideoMgr;

class BinkFFmpegVideoInst : public VideoInst
{
public:
						BinkFFmpegVideoInst(SmackerVideoMgr *pMgr);

	LTRESULT			InitVideo(const char *pFilename, uint32 flags);

	virtual void		Release();
	virtual void		OnRenderInit();
	virtual void		OnRenderTerm();
	virtual LTRESULT	Update();
	virtual LTRESULT	DrawVideo();
	virtual LTRESULT	GetVideoStatus();

protected:
	virtual				~BinkFFmpegVideoInst();

private:
	void				Term();
	bool				DecodeNextVideoFrame();	// Reads packets until a picture comes out, queueing sound on the way
	void				DecodeAudioPacket(AVPacket *pPacket);
	void				QueueAudioFrame(AVFrame *pFrame);
	void				ConvertFrame(AVFrame *pFrame);
	bool				UploadFrame();

	SmackerVideoMgr		*m_pMgr;

	void				*m_pFile;				// FILE *
	AVIOContext			*m_pIO;
	AVFormatContext		*m_pFormat;
	AVCodecContext		*m_pVideoCodec;
	AVCodecContext		*m_pAudioCodec;
	AVPacket			*m_pPacket;
	AVFrame				*m_pFrame;
	int					m_iVideoStream;
	int					m_iAudioStream;
	bool				m_bEndOfFile;

	uint32				m_nWidth, m_nHeight;
	uint32				m_nFrame;				// Pictures decoded so far
	double				m_fFrameUS;				// Microseconds per frame
	std::vector<uint32>	m_RGB;					// The latest picture, X8R8G8B8

	uint64				m_nStartCount;			// SDL performance counter at the first frame
	bool				m_bDirty;				// Converted but not yet in the texture
	bool				m_bFinished;

	uint32				m_AudioDevice;			// SDL_AudioDeviceID, 0 for none
	uint32				m_nAudioChannels;
	std::vector<float>	m_AudioScratch;

	IDirect3DTexture9	*m_pTexture;
	uint32				m_nTexWidth, m_nTexHeight;
};

#endif
