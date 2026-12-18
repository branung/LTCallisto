// Bink 1 (.bik) video, the LithTech 2 games' movie format.
// Decoded on the game's thread by FFmpeg 7.0.2.
// The picture is converted from BT.601 YUV and drawn as SmackerVideoInst draws, and the sound is queued on its own SDL device
// as each packet decodes. The status codes are Jupiter's, because the LT2 shells test GetVideoStatus() == LT_FINISHED.

#include "bdefs.h"
#include "clientmgr.h"
#include "interface_helpers.h"
#include "render.h"
#include <d3d9.h>
#include <SDL.h>
#include <stdio.h>
#include "smackervideomgrimpl.h"
#include "binkffmpegvideoinst.h"

extern "C"
{
#include "libavformat/avformat.h"
#include "libavformat/avio.h"
#include "libavcodec/avcodec.h"
#include "libavutil/avutil.h"
#include "libavutil/frame.h"
#include "libavutil/mem.h"
#include "libavutil/pixfmt.h"
#include "libavutil/samplefmt.h"
#include "libavutil/error.h"
}

extern int32 g_CV_VideoDebug;

namespace
{
	const int kIOBufferSize = 64 * 1024;

	// A quad in screen space, as SmackerVideoInst draws
	struct SBinkVertex
	{
		float	m_fX, m_fY, m_fZ, m_fRHW;
		float	m_fU, m_fV;

		void	Init(float fX, float fY, float fU, float fV)
		{
			m_fX = fX;
			m_fY = fY;
			m_fZ = 0.0f;
			m_fRHW = 1.0f;
			m_fU = fU;
			m_fV = fV;
		}
	};
	const DWORD kBinkVertexFVF = D3DFVF_XYZRHW | D3DFVF_TEX1;

	int BinkRead(void *pOpaque, uint8_t *pBuf, int nSize)
	{
		size_t n = fread(pBuf, 1, (size_t)nSize, (FILE *)pOpaque);
		return n ? (int)n : AVERROR_EOF;
	}

	int64_t BinkSeek(void *pOpaque, int64_t nOffset, int nWhence)
	{
		FILE *pFile = (FILE *)pOpaque;
		if (nWhence & AVSEEK_SIZE)
		{
			int64_t nCur = _ftelli64(pFile);
			_fseeki64(pFile, 0, SEEK_END);
			int64_t nSize = _ftelli64(pFile);
			_fseeki64(pFile, nCur, SEEK_SET);
			return nSize;
		}
		if (_fseeki64(pFile, nOffset, nWhence & ~AVSEEK_FORCE) != 0)
			return -1;
		return _ftelli64(pFile);
	}

	inline uint8 Clamp255(int n)
	{
		return (uint8)(n < 0 ? 0 : (n > 255 ? 255 : n));
	}

	// BT.601 studio range, as LTJS converts it: Y' 16 to 235, Cb and Cr 16 to 240.
	// Fixed point, 16 fractional bits.
	inline uint32 YCbCrToRGB(int y, int cb, int cr)
	{
		const int yp = (y - 16) * 76309;			// 1.164383 * 65536
		const int r = yp + (cr - 128) * 104597;		// 1.596027
		const int g = yp - (cb - 128) * 25675 - (cr - 128) * 53279;	// 0.391762, 0.812968
		const int b = yp + (cb - 128) * 132201;		// 2.017232
		return 0xFF000000u | ((uint32)Clamp255(r >> 16) << 16) | ((uint32)Clamp255(g >> 16) << 8) | Clamp255(b >> 16);
	}
}


BinkFFmpegVideoInst::BinkFFmpegVideoInst(SmackerVideoMgr *pMgr)
	: m_pMgr(pMgr), m_pFile(NULL), m_pIO(NULL), m_pFormat(NULL), m_pVideoCodec(NULL), m_pAudioCodec(NULL),
	  m_pPacket(NULL), m_pFrame(NULL), m_iVideoStream(-1), m_iAudioStream(-1), m_bEndOfFile(false),
	  m_nWidth(0), m_nHeight(0), m_nFrame(0), m_fFrameUS(0.0), m_nStartCount(0),
	  m_bDirty(false), m_bFinished(true), m_AudioDevice(0), m_nAudioChannels(0),
	  m_pTexture(NULL), m_nTexWidth(0), m_nTexHeight(0)
{
}

BinkFFmpegVideoInst::~BinkFFmpegVideoInst()
{
	Term();
}

void BinkFFmpegVideoInst::Term()
{
	if (m_AudioDevice)
	{
		SDL_CloseAudioDevice(m_AudioDevice);
		m_AudioDevice = 0;
	}
	if (m_pFrame)
		av_frame_free(&m_pFrame);
	if (m_pPacket)
		av_packet_free(&m_pPacket);
	if (m_pVideoCodec)
		avcodec_free_context(&m_pVideoCodec);
	if (m_pAudioCodec)
		avcodec_free_context(&m_pAudioCodec);
	if (m_pFormat)
		avformat_close_input(&m_pFormat);
	if (m_pIO)
	{
		av_freep(&m_pIO->buffer);
		avio_context_free(&m_pIO);
	}
	if (m_pFile)
	{
		fclose((FILE *)m_pFile);
		m_pFile = NULL;
	}
	OnRenderTerm();
	m_bFinished = true;
}

LTRESULT BinkFFmpegVideoInst::InitVideo(const char *pFilename, uint32 flags)
{
	(void)flags;

	m_pFile = fopen(pFilename, "rb");
	if (!m_pFile)
	{
		dsi_ConsolePrint("Bink: cannot open %s", pFilename);
		RETURN_ERROR(1, BinkFFmpegVideoInst::InitVideo, LT_MISSINGFILE);
	}

	unsigned char *pBuffer = (unsigned char *)av_malloc(kIOBufferSize);
	m_pIO = pBuffer ? avio_alloc_context(pBuffer, kIOBufferSize, 0, m_pFile, BinkRead, NULL, BinkSeek) : NULL;
	m_pFormat = m_pIO ? avformat_alloc_context() : NULL;
	if (!m_pFormat)
	{
		if (!m_pIO && pBuffer)
			av_free(pBuffer);
		Term();
		RETURN_ERROR(1, BinkFFmpegVideoInst::InitVideo, LT_OUTOFMEMORY);
	}
	m_pFormat->pb = m_pIO;

	// avformat_open_input frees the context on failure
	if (avformat_open_input(&m_pFormat, NULL, av_find_input_format("bink"), NULL) != 0 ||
		avformat_find_stream_info(m_pFormat, NULL) < 0)
	{
		dsi_ConsolePrint("Bink: %s is not a Bink 1 file FFmpeg can read", pFilename);
		Term();
		RETURN_ERROR(1, BinkFFmpegVideoInst::InitVideo, LT_ERROR);
	}

	m_iVideoStream = av_find_best_stream(m_pFormat, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
	m_iAudioStream = av_find_best_stream(m_pFormat, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
	if (m_iVideoStream < 0)
	{
		dsi_ConsolePrint("Bink: %s has no video", pFilename);
		Term();
		RETURN_ERROR(1, BinkFFmpegVideoInst::InitVideo, LT_ERROR);
	}

	// The picture's decoder
	AVStream *pVideo = m_pFormat->streams[m_iVideoStream];
	const AVCodec *pVideoDecoder = avcodec_find_decoder(pVideo->codecpar->codec_id);
	m_pVideoCodec = pVideoDecoder ? avcodec_alloc_context3(pVideoDecoder) : NULL;
	if (!m_pVideoCodec || avcodec_parameters_to_context(m_pVideoCodec, pVideo->codecpar) < 0 ||
		avcodec_open2(m_pVideoCodec, pVideoDecoder, NULL) < 0)
	{
		dsi_ConsolePrint("Bink: cannot decode the picture of %s", pFilename);
		Term();
		RETURN_ERROR(1, BinkFFmpegVideoInst::InitVideo, LT_ERROR);
	}
	m_nWidth = (uint32)m_pVideoCodec->width;
	m_nHeight = (uint32)m_pVideoCodec->height;

	AVRational rate = pVideo->avg_frame_rate.num ? pVideo->avg_frame_rate : pVideo->r_frame_rate;
	m_fFrameUS = (rate.num > 0 && rate.den > 0) ? 1000000.0 * rate.den / rate.num : 1000000.0 / 15.0;

	// The first sound track, when there is one and the device opens
	if (m_iAudioStream >= 0)
	{
		AVStream *pAudio = m_pFormat->streams[m_iAudioStream];
		const AVCodec *pAudioDecoder = avcodec_find_decoder(pAudio->codecpar->codec_id);
		m_pAudioCodec = pAudioDecoder ? avcodec_alloc_context3(pAudioDecoder) : NULL;
		if (!m_pAudioCodec || avcodec_parameters_to_context(m_pAudioCodec, pAudio->codecpar) < 0 ||
			avcodec_open2(m_pAudioCodec, pAudioDecoder, NULL) < 0)
		{
			dsi_ConsolePrint("Bink: no sound for %s (no decoder)", pFilename);
			if (m_pAudioCodec)
				avcodec_free_context(&m_pAudioCodec);
			m_iAudioStream = -1;
		}
		else
		{
			if (!SDL_WasInit(SDL_INIT_AUDIO))
				SDL_InitSubSystem(SDL_INIT_AUDIO);

			m_nAudioChannels = (uint32)m_pAudioCodec->ch_layout.nb_channels;
			SDL_AudioSpec want, have;
			SDL_zero(want);
			want.freq = m_pAudioCodec->sample_rate;
			want.format = AUDIO_F32SYS;
			want.channels = (Uint8)m_nAudioChannels;
			want.samples = 2048;
			m_AudioDevice = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
			if (!m_AudioDevice)
				dsi_ConsolePrint("Bink: no sound for %s (%s)", pFilename, SDL_GetError());
		}
	}

	m_pPacket = av_packet_alloc();
	m_pFrame = av_frame_alloc();
	if (!m_pPacket || !m_pFrame)
	{
		Term();
		RETURN_ERROR(1, BinkFFmpegVideoInst::InitVideo, LT_OUTOFMEMORY);
	}

	if (g_CV_VideoDebug)
		dsi_ConsolePrint("Bink: %s %ux%u, %.3f fps, sound %s", pFilename, m_nWidth, m_nHeight,
						 1000000.0 / m_fFrameUS, m_AudioDevice ? "on" : "off");

	m_bFinished = false;
	if (!DecodeNextVideoFrame())
	{
		dsi_ConsolePrint("Bink: %s has no first frame", pFilename);
		Term();
		RETURN_ERROR(1, BinkFFmpegVideoInst::InitVideo, LT_ERROR);
	}

	if (m_AudioDevice)
		SDL_PauseAudioDevice(m_AudioDevice, 0);
	m_nStartCount = SDL_GetPerformanceCounter();
	return LT_OK;
}

void BinkFFmpegVideoInst::QueueAudioFrame(AVFrame *pFrame)
{
	if (!m_AudioDevice || pFrame->nb_samples <= 0 || !m_nAudioChannels)
		return;

	const uint32 nSamples = (uint32)pFrame->nb_samples;
	const uint32 nChannels = m_nAudioChannels;
	if (pFrame->format == AV_SAMPLE_FMT_FLTP)
	{
		// Planar: one plane per channel, interleaved for SDL
		m_AudioScratch.resize(nSamples * nChannels);
		for (uint32 c = 0; c < nChannels; ++c)
		{
			const float *pSrc = (const float *)pFrame->extended_data[c];
			for (uint32 i = 0; i < nSamples; ++i)
				m_AudioScratch[i * nChannels + c] = pSrc[i];
		}
		SDL_QueueAudio(m_AudioDevice, &m_AudioScratch[0], nSamples * nChannels * sizeof(float));
	}
	else if (pFrame->format == AV_SAMPLE_FMT_FLT)
	{
		SDL_QueueAudio(m_AudioDevice, pFrame->data[0], nSamples * nChannels * sizeof(float));
	}
}

void BinkFFmpegVideoInst::DecodeAudioPacket(AVPacket *pPacket)
{
	if (!m_pAudioCodec)
		return;
	if (avcodec_send_packet(m_pAudioCodec, pPacket) < 0)
		return;
	while (avcodec_receive_frame(m_pAudioCodec, m_pFrame) == 0)
	{
		QueueAudioFrame(m_pFrame);
		av_frame_unref(m_pFrame);
	}
}

// Reads packets in file order until the picture decoder gives a frame. Bink
// interleaves each frame's sound before its picture, so the sound is queued
// as it is read and keeps pace with the pictures.
bool BinkFFmpegVideoInst::DecodeNextVideoFrame()
{
	for (;;)
	{
		int nResult = avcodec_receive_frame(m_pVideoCodec, m_pFrame);
		if (nResult == 0)
		{
			ConvertFrame(m_pFrame);
			av_frame_unref(m_pFrame);
			++m_nFrame;
			return true;
		}
		if (nResult != AVERROR(EAGAIN))
			return false;	// AVERROR_EOF after the flush, or an error

		if (m_bEndOfFile)
			return false;

		nResult = av_read_frame(m_pFormat, m_pPacket);
		if (nResult < 0)
		{
			// The end: flush both decoders
			m_bEndOfFile = true;
			avcodec_send_packet(m_pVideoCodec, NULL);
			if (m_pAudioCodec)
				DecodeAudioPacket(NULL);
			continue;
		}

		if (m_pPacket->stream_index == m_iVideoStream)
			avcodec_send_packet(m_pVideoCodec, m_pPacket);
		else if (m_pPacket->stream_index == m_iAudioStream)
			DecodeAudioPacket(m_pPacket);
		av_packet_unref(m_pPacket);
	}
}

// YUV 4:2:0 (the alpha plane of YUVA, which no LithTech movie uses, is ignored)
void BinkFFmpegVideoInst::ConvertFrame(AVFrame *pFrame)
{
	if (pFrame->format != AV_PIX_FMT_YUV420P && pFrame->format != AV_PIX_FMT_YUVA420P)
		return;

	m_RGB.resize(m_nWidth * m_nHeight);
	for (uint32 y = 0; y < m_nHeight; ++y)
	{
		const uint8 *pY = pFrame->data[0] + y * pFrame->linesize[0];
		const uint8 *pU = pFrame->data[1] + (y >> 1) * pFrame->linesize[1];
		const uint8 *pV = pFrame->data[2] + (y >> 1) * pFrame->linesize[2];
		uint32 *pDst = &m_RGB[y * m_nWidth];
		for (uint32 x = 0; x < m_nWidth; ++x)
			pDst[x] = YCbCrToRGB(pY[x], pU[x >> 1], pV[x >> 1]);
	}
	m_bDirty = true;
}

// The pictures follow the clock from the first frame; after a hitch they catch up to the sound.
LTRESULT BinkFFmpegVideoInst::Update()
{
	if (m_bFinished || !m_pFormat)
		return GetVideoStatus();

	double fElapsedUS = (double)(SDL_GetPerformanceCounter() - m_nStartCount) * 1000000.0
		/ (double)SDL_GetPerformanceFrequency();
	uint32 nTarget = (uint32)(fElapsedUS / m_fFrameUS) + 1;

	bool bMore = true;
	while (m_nFrame < nTarget && bMore)
		bMore = DecodeNextVideoFrame();

	// Done once the pictures run out and the sound has drained, waiting at most two seconds more
	if (!bMore)
	{
		static const double kDrainUS = 2000000.0;
		bool bDrained = !m_AudioDevice || SDL_GetQueuedAudioSize(m_AudioDevice) == 0;
		if (bDrained || fElapsedUS >= m_fFrameUS * m_nFrame + kDrainUS)
			m_bFinished = true;
	}

	// A finished video gives back its file, sound device and texture at once, and answers LT_FINISHED until the game stops it
	if (m_bFinished)
		Term();

	return GetVideoStatus();
}

LTRESULT BinkFFmpegVideoInst::GetVideoStatus()
{
	return m_bFinished ? LT_FINISHED : LT_OK;
}

void BinkFFmpegVideoInst::OnRenderInit()
{
	// The texture is made on the next draw
	m_bDirty = true;
}

void BinkFFmpegVideoInst::OnRenderTerm()
{
	if (m_pTexture)
	{
		m_pTexture->Release();
		m_pTexture = NULL;
	}
}

void BinkFFmpegVideoInst::Release()
{
	if (m_pMgr->m_Videos.FindElement(this) != BAD_INDEX)
		m_pMgr->m_Videos.RemoveAt(&m_Link);

	LT_MEM_TRACK_FREE(delete this);
}

bool BinkFFmpegVideoInst::UploadFrame()
{
	IDirect3DDevice9 *pDevice = r_GetRenderStruct()->GetD3DDevice();
	if (!pDevice)
		return false;

	if (!m_pTexture)
	{
		D3DCAPS9 caps;
		ZeroMemory(&caps, sizeof(caps));
		pDevice->GetDeviceCaps(&caps);
		m_nTexWidth = m_nWidth;
		m_nTexHeight = m_nHeight;
		if (caps.TextureCaps & D3DPTEXTURECAPS_POW2)
		{
			for (m_nTexWidth = 1; m_nTexWidth < m_nWidth; m_nTexWidth <<= 1) {}
			for (m_nTexHeight = 1; m_nTexHeight < m_nHeight; m_nTexHeight <<= 1) {}
		}
		if (FAILED(pDevice->CreateTexture(m_nTexWidth, m_nTexHeight, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED,
										  &m_pTexture, NULL)))
		{
			m_pTexture = NULL;
			return false;
		}
		m_bDirty = true;
	}

	if (!m_bDirty || m_RGB.size() < m_nWidth * m_nHeight)
		return true;

	D3DLOCKED_RECT lr;
	if (FAILED(m_pTexture->LockRect(0, &lr, NULL, 0)))
		return true;
	for (uint32 y = 0; y < m_nHeight; ++y)
		memcpy((uint8 *)lr.pBits + y * lr.Pitch, &m_RGB[y * m_nWidth], m_nWidth * sizeof(uint32));
	m_pTexture->UnlockRect(0);
	m_bDirty = false;
	return true;
}

// Fitted to the screen with its shape kept, centered and the rest black, as SmackerVideoInst does
LTRESULT BinkFFmpegVideoInst::DrawVideo()
{
	if (m_bFinished || !m_pFormat)
		return LT_OK;
	if (!r_IsRenderInitted())
	{
		RETURN_ERROR(1, BinkFFmpegVideoInst::DrawVideo, LT_NOTINITIALIZED);
	}

	IDirect3DDevice9 *pDevice = r_GetRenderStruct()->GetD3DDevice();
	if (!pDevice || !UploadFrame() || !m_pTexture)
		return LT_OK;

	bool bSet3DState = !r_GetRenderStruct()->IsIn3D();
	if (bSet3DState)
	{
		r_GetRenderStruct()->Start3D();

		D3DVIEWPORT9 vp;
		vp.X = 0;
		vp.Y = 0;
		vp.Width = r_GetRenderStruct()->m_Width;
		vp.Height = r_GetRenderStruct()->m_Height;
		vp.MinZ = 0.0f;
		vp.MaxZ = 1.0f;
		pDevice->SetViewport(&vp);

		LTRGBColor Color;
		Color.dwordVal = 0x00000000;
		r_GetRenderStruct()->Clear(NULL, CLEARSCREEN_SCREEN, Color);
	}

	uint32 nScreenWidth = r_GetRenderStruct()->m_Width;
	uint32 nScreenHeight = r_GetRenderStruct()->m_Height;
	uint32 nWidth = nScreenWidth;
	uint32 nHeight = nWidth * m_nHeight / m_nWidth;
	if (nHeight > nScreenHeight)
	{
		nHeight = nScreenHeight;
		nWidth = nHeight * m_nWidth / m_nHeight;
	}
	float fLeft = (float)((nScreenWidth - nWidth) / 2);
	float fTop = (float)((nScreenHeight - nHeight) / 2);
	float fRight = fLeft + (float)nWidth;
	float fBottom = fTop + (float)nHeight;

	float fHalfU = 0.5f / (float)m_nTexWidth;
	float fHalfV = 0.5f / (float)m_nTexHeight;
	float fTexRight = (float)m_nWidth / (float)m_nTexWidth - fHalfU;
	float fTexBottom = (float)m_nHeight / (float)m_nTexHeight - fHalfV;

	SBinkVertex Verts[4];
	Verts[0].Init(fLeft, fTop, fHalfU, fHalfV);
	Verts[1].Init(fRight, fTop, fTexRight, fHalfV);
	Verts[2].Init(fRight, fBottom, fTexRight, fTexBottom);
	Verts[3].Init(fLeft, fBottom, fHalfU, fTexBottom);

	DWORD nMin = 0, nMag = 0;
	pDevice->GetSamplerState(0, D3DSAMP_MINFILTER, &nMin);
	pDevice->GetSamplerState(0, D3DSAMP_MAGFILTER, &nMag);
	pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);

	pDevice->SetTexture(0, m_pTexture);
	pDevice->SetVertexShader(NULL);
	pDevice->SetFVF(kBinkVertexFVF);
	pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	pDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
	pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
	pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	pDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	pDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

	pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, Verts, sizeof(SBinkVertex));

	pDevice->SetTexture(0, NULL);
	pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, nMin);
	pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, nMag);

	if (bSet3DState)
		r_GetRenderStruct()->End3D();

	return LT_OK;
}
