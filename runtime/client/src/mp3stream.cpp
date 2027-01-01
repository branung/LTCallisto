// The decoder is dr_mp3, out of miniaudio.h (public domain or MIT-0). Everything else in that header is left out.

#include "mp3stream.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>

#define MA_API static
#define MA_NO_DEVICE_IO
#define MA_NO_THREADING
#define MA_NO_WAV
#define MA_NO_FLAC
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_ENGINE
#define MA_NO_NODE_GRAPH
#define MA_NO_RESOURCE_MANAGER
#define MINIAUDIO_IMPLEMENTATION
#ifdef _MSC_VER
#pragma warning(push, 0)
#pragma warning(disable : 4505)
#else
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "miniaudio.h"
#ifdef _MSC_VER
#pragma warning(pop)
#else
#pragma GCC diagnostic pop
#endif

struct ma_dr_mp3_state
{
    ma_dr_mp3                   m_MP3;
    const std::vector<uint8_t> *m_pFile;
    size_t                      m_nAt;

    // Where each MP3 frame ends, in the file and in PCM frames.
    struct FrameEnd
    {
        uint64_t m_nByte, m_nPCM;
    };
    std::vector<FrameEnd> m_Frames;

    // Callbacks over the file in memory, because ma_dr_mp3_init_memory keeps no stream position
    static size_t Read(void *pUser, void *pOut, size_t nBytes)
    {
        ma_dr_mp3_state *pThis = (ma_dr_mp3_state *)pUser;
        const size_t nLeft = pThis->m_pFile->size() - pThis->m_nAt;
        if (nBytes > nLeft)
            nBytes = nLeft;
        memcpy(pOut, pThis->m_pFile->data() + pThis->m_nAt, nBytes);
        pThis->m_nAt += nBytes;
        return nBytes;
    }

    static ma_bool32 Seek(void *pUser, int nOffset, ma_dr_mp3_seek_origin origin)
    {
        ma_dr_mp3_state *pThis = (ma_dr_mp3_state *)pUser;
        const int64_t nTo = (origin == ma_dr_mp3_seek_origin_start ? 0 : (int64_t)pThis->m_nAt) + nOffset;
        if (nTo < 0 || nTo > (int64_t)pThis->m_pFile->size())
            return MA_FALSE;
        pThis->m_nAt = (size_t)nTo;
        return MA_TRUE;
    }

    // The byte after the frame decoded last.
    uint64_t Cursor() const { return m_MP3.streamCursor - m_MP3.dataSize; }

    // Reads every frame's header, and puts the stream back where it was.
    bool Scan()
    {
        const uint64_t nWas = m_MP3.currentPCMFrame;
        if (!ma_dr_mp3_seek_to_start_of_stream(&m_MP3))
            return false;
        uint64_t nPCM = 0;
        while (const ma_uint32 n = ma_dr_mp3_decode_next_frame_ex(&m_MP3, NULL))
        {
            nPCM += n;
            m_Frames.push_back({ Cursor(), nPCM });
        }
        return SeekTo(nWas);
    }

    // dr_mp3's own seek decodes everything before the place, and its seek table lands late, because the decoder drops
    // frames whose data starts before the jump. So this starts eight frames early (data reaches back 511 bytes at
    // most) and goes by the byte each frame ends at
    bool SeekTo(uint64_t nPCM)
    {
        const auto it = std::upper_bound(m_Frames.begin(), m_Frames.end(), nPCM,
                                         [](uint64_t n, const FrameEnd &f) { return n < f.m_nPCM; });
        if (it == m_Frames.end())
            return false;
        const size_t nFrame = (size_t)(it - m_Frames.begin());
        const uint64_t nFrom = nFrame > 8 ? m_Frames[nFrame - 9].m_nByte : 0;

        if (!ma_dr_mp3__on_seek_64(&m_MP3, nFrom, ma_dr_mp3_seek_origin_start))
            return false;
        ma_dr_mp3_reset(&m_MP3);
        do
        {
            if (!ma_dr_mp3_decode_next_frame_ex(&m_MP3, (ma_dr_mp3d_sample_t *)m_MP3.pcmFrames))
                return false;
        } while (Cursor() < it->m_nByte);

        const uint32_t nSkip = (uint32_t)(nPCM - (nFrame ? m_Frames[nFrame - 1].m_nPCM : 0));
        if (Cursor() != it->m_nByte || nSkip > m_MP3.pcmFramesRemainingInMP3Frame)
            return false;
        m_MP3.pcmFramesConsumedInMP3Frame += nSkip;
        m_MP3.pcmFramesRemainingInMP3Frame -= nSkip;
        m_MP3.currentPCMFrame = nPCM;
        return true;
    }
};

CMP3Stream::CMP3Stream() {}

CMP3Stream::~CMP3Stream()
{
    Close();
}

bool CMP3Stream::Open(const char *pszFile)
{
    Close();

    FILE *pFile = fopen(pszFile, "rb");
    if (!pFile)
        return false;
    if (fseek(pFile, 0, SEEK_END) == 0)
    {
        const long nSize = ftell(pFile);
        rewind(pFile);
        if (nSize > 0)
        {
            m_File.resize((size_t)nSize);
            if (fread(m_File.data(), 1, m_File.size(), pFile) != m_File.size())
                m_File.clear();
        }
    }
    fclose(pFile);
    if (m_File.empty())
        return false;

    std::unique_ptr<ma_dr_mp3_state> pState(new ma_dr_mp3_state);
    pState->m_pFile = &m_File;
    pState->m_nAt = 0;
    if (!ma_dr_mp3_init(&pState->m_MP3, ma_dr_mp3_state::Read, ma_dr_mp3_state::Seek, pState.get(), NULL))
    {
        m_File.clear();
        return false;
    }
    m_pState = std::move(pState);
    return true;
}

void CMP3Stream::Close()
{
    if (m_pState)
        ma_dr_mp3_uninit(&m_pState->m_MP3);
    m_pState.reset();
    m_File.clear();
}

uint32_t CMP3Stream::Channels() const
{
    return m_pState ? m_pState->m_MP3.channels : 0;
}

uint32_t CMP3Stream::Rate() const
{
    return m_pState ? m_pState->m_MP3.sampleRate : 0;
}

size_t CMP3Stream::Read(int16_t *pOut, size_t nFrames)
{
    return m_pState ? (size_t)ma_dr_mp3_read_pcm_frames_s16(&m_pState->m_MP3, nFrames, pOut) : 0;
}

uint32_t CMP3Stream::PositionMS() const
{
    return m_pState ? (uint32_t)(m_pState->m_MP3.currentPCMFrame * 1000 / Rate()) : 0;
}

uint32_t CMP3Stream::LengthMS()
{
    if (!m_pState)
        return 0;
    if (m_pState->m_Frames.empty())
        m_pState->Scan();
    return m_pState->m_Frames.empty() ? 0 : (uint32_t)(m_pState->m_Frames.back().m_nPCM * 1000 / Rate());
}

bool CMP3Stream::SeekMS(uint32_t nMS)
{
    return nMS < LengthMS() && m_pState->SeekTo((uint64_t)nMS * Rate() / 1000);
}

int CMP3Stream::GainMiles(int nStreamVolume, int nMasterVolume)
{
    const int nStream = nStreamVolume < 0 ? 0 : nStreamVolume > 127 ? 127 : nStreamVolume;
    int nVolume = nMasterVolume * nStream / 127;
    nVolume = nVolume < 0 ? 0 : nVolume > 127 ? 127 : nVolume;
    const int nGain = 128 * nVolume / 8; // 128: its pan table's entry for the center
    return nGain >= 0x7f0 ? 0x7ff : nGain;
}

void CMP3Stream::Scale(int16_t *pSamples, size_t nSamples, int nGain)
{
    for (size_t i = 0; i < nSamples; ++i)
        pSamples[i] = (int16_t)(pSamples[i] * nGain / 2048);
}
