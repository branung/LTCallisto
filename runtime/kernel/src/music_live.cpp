#include "bdefs.h"

#include "music_live.h"
#include "music_reverb.h"

#include <dmusic.h>

#include <SDL.h>

#include <ctype.h>
#include <math.h>
#include <string.h>

#include <map>
#include <string>
#include <vector>

// The style is the player's, and so outlives it
struct MusicLiveMotif
{
    DmStyle    *m_pStyle;
    std::string m_sName;
};


namespace
{

// Frames per callback, 46 ms at 22050. A change of cue builds its instruments in the callback.
const uint16 kLiveFrames = 1024;

// What dmusic's sum is scaled by to come out at the level Microsoft's synthesizer gives the same segment
const float kDirectMusicGain = 0.87f;

// The library draws its random numbers from rand() unless told otherwise. The music must not move the game's stream.
uint32_t LiveRandom(void *pState)
{
    uint32 &n = *(uint32 *)pState;
    n = n * 1103515245u + 12345u;
    return (n >> 16) & 0x7FFF;
}

uint32 s_nRandom = 1;

// DMUS_SEGF_FLAGS, as a segment's header has them
enum
{
    RESOLUTION_GRID    = 1 << 11,
    RESOLUTION_BEAT    = 1 << 12,
    RESOLUTION_MEASURE = 1 << 13,
    RESOLUTION_END     = 1 << 23,
};


class CMusicLiveImpl : public CMusicLive
{
public:
    CMusicLiveImpl(NextFn pNext, void *pNextUser)
        : m_pNext(pNext), m_pNextUser(pNextUser), m_pLoader(LTNULL), m_pPerformance(LTNULL), m_nDevice(0),
          m_fVolume(1.0f), m_fVolumeNow(1.0f) {}

    ~CMusicLiveImpl()
    {
        if (m_nDevice)
            SDL_CloseAudioDevice(m_nDevice);
        DmPerformance_release(m_pPerformance);
        for (auto &it : m_Segments)
            DmSegment_release(it.second);
        for (auto &it : m_Styles)
            DmStyle_release(it.second);
        for (MusicLiveMotif *pMotif : m_Motifs)
            delete pMotif;
        DmLoader_release(m_pLoader);
    }

    bool Init(ResolveFn pResolve, void *pUser)
    {
        Dm_setRandomNumberGenerator(LiveRandom, &s_nRandom);
        if (DmLoader_create(&m_pLoader, (DmLoaderOptions)(DmLoader_DEFAULT | DmLoader_DOWNLOAD)) != DmResult_SUCCESS)
            return false;
        return DmLoader_addResolver(m_pLoader, pResolve, pUser) == DmResult_SUCCESS;
    }

    HSEGMENT Load(const char *pszName) override
    {
        const std::string sKey = Key(pszName);
        auto it = m_Segments.find(sKey);
        if (it != m_Segments.end())
            return it->second;

        DmSegment *pSegment = LTNULL;
        if (DmLoader_getSegment(m_pLoader, pszName, &pSegment) != DmResult_SUCCESS)
            return LTNULL;
        m_Segments[sKey] = pSegment;
        return pSegment;
    }

    bool SetBand(const char *pszStyle, const char *pszBand) override
    {
        DmStyle *pStyle = Style(pszStyle);
        if (pStyle == LTNULL || !DmStyle_hasBand(pStyle, pszBand))
            return false;
        m_Bands.push_back(std::make_pair(pStyle, std::string(pszBand)));
        if (m_pPerformance)
            DmPerformance_playBand(m_pPerformance, pStyle, pszBand);
        return true;
    }

    HMOTIF FindMotif(const char *pszStyle, const char *pszMotif) override
    {
        DmStyle *pStyle = Style(pszStyle);
        if (pStyle == LTNULL || !DmStyle_hasMotif(pStyle, pszMotif))
            return LTNULL;
        MusicLiveMotif *pMotif = new MusicLiveMotif;
        pMotif->m_pStyle = pStyle;
        pMotif->m_sName = pszMotif;
        m_Motifs.push_back(pMotif);
        return pMotif;
    }

    void PlayMotif(HMOTIF hMotif, MusicLiveWhen eWhen) override
    {
        if (m_pPerformance)
            DmPerformance_playMotif(m_pPerformance, hMotif->m_pStyle, hMotif->m_sName.c_str(), Timing(eWhen));
    }

    bool Start(const MusicLiveParams &params) override
    {
        if (m_nDevice)
            return false;
        if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
            return false;
        if (DmPerformance_create(&m_pPerformance, params.m_nSampleRate) != DmResult_SUCCESS)
            return false;

        DmPerformance_setCarryNotes(m_pPerformance, true);
        DmPerformance_setChannelCount(m_pPerformance, (params.m_nChannels + 15) / 16 * 16);
        DmPerformance_setSegmentEndCallback(m_pPerformance, SegmentEnd, this);
        for (auto &it : m_Bands)
            DmPerformance_playBand(m_pPerformance, it.first, it.second.c_str());
        if (params.m_bReverb)
            m_Reverb.Init((float)params.m_nSampleRate, params.m_fReverbInGain, params.m_fReverbMix,
                          params.m_fReverbTime, params.m_fReverbHFRatio);

        SDL_AudioSpec want;
        memset(&want, 0, sizeof(want));
        want.freq = (int)params.m_nSampleRate;
        want.format = AUDIO_F32SYS;
        want.channels = 2;
        want.samples = kLiveFrames;
        want.callback = Fill;
        want.userdata = this;

        // No changes allowed, because SDL resamples to whatever the device runs at
        m_nDevice = SDL_OpenAudioDevice(LTNULL, 0, &want, LTNULL, 0);
        if (!m_nDevice)
            return false;
        SDL_PauseAudioDevice(m_nDevice, 0);
        return true;
    }

    MusicLiveWhen DefaultWhen(HSEGMENT hSegment) override
    {
        const uint32 nResolution = DmSegment_getResolution(hSegment);
        if (nResolution & RESOLUTION_END)     return MUSICLIVE_QUEUE;
        if (nResolution & RESOLUTION_MEASURE) return MUSICLIVE_MEASURE;
        if (nResolution & RESOLUTION_BEAT)    return MUSICLIVE_BEAT;
        if (nResolution & RESOLUTION_GRID)    return MUSICLIVE_GRID;
        return MUSICLIVE_NOW;
    }

    void Play(HSEGMENT hSegment, MusicLiveWhen eWhen) override
    {
        if (m_pPerformance)
            DmPerformance_playSegment(m_pPerformance, hSegment, Timing(eWhen));
    }

    void Stop() override
    {
        Play(LTNULL, MUSICLIVE_NOW);
    }

    void SetVolume(int32 nVolume) override
    {
        // DirectMusic's own range for GUID_PerfMasterVolume
        if (nVolume > 2000)   nVolume = 2000;
        if (nVolume < -20000) nVolume = -20000;
        Lock();
        m_fVolume = powf(10.0f, (float)nVolume / 2000.0f);
        Unlock();
    }

    void Lock() override   { if (m_nDevice) SDL_LockAudioDevice(m_nDevice); }
    void Unlock() override { if (m_nDevice) SDL_UnlockAudioDevice(m_nDevice); }

private:
    static DmTiming Timing(MusicLiveWhen eWhen)
    {
        static const DmTiming s_eTiming[] = { DmTiming_INSTANT, DmTiming_GRID, DmTiming_BEAT, DmTiming_MEASURE,
                                              DmTiming_MEASURE };
        return s_eTiming[eWhen];
    }

    static std::string Key(const char *pszName)
    {
        std::string sKey(pszName);
        for (char &c : sKey)
            c = (char)toupper((unsigned char)c);
        return sKey;
    }

    DmStyle *Style(const char *pszName)
    {
        const std::string sKey = Key(pszName);
        auto it = m_Styles.find(sKey);
        if (it != m_Styles.end())
            return it->second;

        DmStyle *pStyle = LTNULL;
        if (DmLoader_getNamedStyle(m_pLoader, pszName, &pStyle) != DmResult_SUCCESS)
            return LTNULL;
        m_Styles[sKey] = pStyle;
        return pStyle;
    }

    static DmSegment *SegmentEnd(void *pUser)
    {
        CMusicLiveImpl *pThis = (CMusicLiveImpl *)pUser;
        return pThis->m_pNext(pThis->m_pNextUser);
    }

    static void SDLCALL Fill(void *pUser, Uint8 *pOut, int nBytes)
    {
        ((CMusicLiveImpl *)pUser)->Render((float *)pOut, nBytes / (int)(2 * sizeof(float)));
    }

    void Render(float *pOut, int nFrames)
    {
        memset(pOut, 0, nFrames * 2 * sizeof(float));
        DmPerformance_renderPcm(m_pPerformance, pOut, (size_t)nFrames * 2,
                                (DmRenderOptions)(DmRender_FLOAT | DmRender_STEREO));
        m_Reverb.Process(pOut, nFrames);

        // A new volume is reached over one buffer, so moving the slider does not click
        const float fStep = (m_fVolume - m_fVolumeNow) / (float)nFrames;
        float fGain = m_fVolumeNow;
        for (int i = 0; i < nFrames; ++i)
        {
            fGain += fStep;
            for (int c = 0; c < 2; ++c, ++pOut)
            {
                const float f = *pOut * kDirectMusicGain * fGain;
                *pOut = f > 1.0f ? 1.0f : (f < -1.0f ? -1.0f : f);
            }
        }
        m_fVolumeNow = m_fVolume;
    }

    NextFn              m_pNext;
    void               *m_pNextUser;
    DmLoader           *m_pLoader;
    DmPerformance      *m_pPerformance;
    SDL_AudioDeviceID   m_nDevice;
    CMusicReverb        m_Reverb;
    float               m_fVolume, m_fVolumeNow;

    std::map<std::string, DmSegment *> m_Segments;
    std::map<std::string, DmStyle *>   m_Styles;
    std::vector<std::pair<DmStyle *, std::string> > m_Bands;
    std::vector<MusicLiveMotif *>      m_Motifs;
};

}  // namespace

CMusicLive *CMusicLive::Create(ResolveFn pResolve, void *pResolveUser, NextFn pNext, void *pNextUser)
{
    CMusicLiveImpl *pLive = new CMusicLiveImpl(pNext, pNextUser);
    if (!pLive->Init(pResolve, pResolveUser))
    {
        delete pLive;
        return LTNULL;
    }
    return pLive;
}
