#include "bdefs.h"

#include "mp3player.h"

#include "clientmgr.h"
#include "loosefile.h"
#include "soundmgr.h"

#include <string.h>

extern const char *g_CV_GameDataDir;

namespace
{
// The device buffer, 23 ms at 44100
const uint16 kFrames = 1024;

struct DeviceLock
{
    explicit DeviceLock(SDL_AudioDeviceID nDevice) : m_nDevice(nDevice) { if (m_nDevice) SDL_LockAudioDevice(m_nDevice); }
    ~DeviceLock() { if (m_nDevice) SDL_UnlockAudioDevice(m_nDevice); }
    SDL_AudioDeviceID m_nDevice;
};
}

CMP3Player &GetMP3Player()
{
    static CMP3Player s_Player;
    return s_Player;
}

CMP3Player::CMP3Player()
    : m_nDevice(0), m_nDeviceRate(0), m_nDeviceChannels(0), m_bReady(true), m_bInitted(false), m_bPaused(false),
      m_bDrained(false), m_bDone(false), m_nVolume(100)
{
}

// CClientMgr::Term has closed the device. SDL may be gone by now
CMP3Player::~CMP3Player()
{
}

void CMP3Player::Init()
{
    CSoundMgr *pSoundMgr = GetClientILTSoundMgrImpl();
    if (!m_bInitted && (!pSoundMgr || !pSoundMgr->IsValid() || !pSoundMgr->GetDigDriver()))
        m_bReady = false;
    m_bInitted = true;
}

bool CMP3Player::OpenDevice()
{
    if (m_nDevice && m_nDeviceRate == m_Stream.Rate() && m_nDeviceChannels == m_Stream.Channels())
        return true;
    if (m_nDevice)
        SDL_CloseAudioDevice(m_nDevice);
    m_nDevice = 0;

    if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        return false;

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = (int)m_Stream.Rate();
    want.format = AUDIO_S16SYS;
    want.channels = (Uint8)m_Stream.Channels();
    want.samples = kFrames;
    want.callback = Callback;
    want.userdata = this;
    m_nDevice = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    m_nDeviceRate = m_Stream.Rate();
    m_nDeviceChannels = m_Stream.Channels();
    return m_nDevice != 0;
}

void CMP3Player::Play(const char *pszFile)
{
    if (!m_bReady || !m_bInitted)
        return;

    Stop();

    const std::string sFile = FindLooseFile(pszFile, g_CV_GameDataDir);

    // Stop has paused the device, so the callback leaves the stream alone until the end of this.
    // Not locked, because closing a device this thread has locked would never return
    if (sFile.empty() || !m_Stream.Open(sFile.c_str()))
    {
        // The music manager asks again every ten seconds
        const char *pszName = pszFile ? pszFile : "(no name)";
        if (m_sMissing != pszName)
            dsi_ConsolePrint("MP3: cannot play %s", pszName);
        m_sMissing = pszName;
        return;
    }
    m_bPaused = m_bDrained = m_bDone = false;

    if (!OpenDevice())
    {
        dsi_ConsolePrint("MP3: no sound device (%s)", SDL_GetError());
        m_Stream.Close();
        return;
    }
    SDL_PauseAudioDevice(m_nDevice, 0);
    dsi_ConsolePrint("MP3: playing %s at %.3f", pszFile, g_pClientMgr->m_CurTime);
}

void CMP3Player::Callback(void *pUser, Uint8 *pStream, int nBytes)
{
    CMP3Player *pThis = (CMP3Player *)pUser;
    int16 *pOut = (int16 *)pStream;
    const size_t nChannels = pThis->m_nDeviceChannels;
    const size_t nFrames = (size_t)nBytes / (nChannels * sizeof(int16));

    size_t nRead = 0;
    if (pThis->m_Stream.IsOpen())
    {
        if (pThis->m_bDrained)
            pThis->m_bDone = true;
        else if ((nRead = pThis->m_Stream.Read(pOut, nFrames)) < nFrames)
            pThis->m_bDrained = true;
    }

    uint16 nMaster = 100;
    GetClientILTSoundMgrImpl()->GetVolume(nMaster);
    // The master volume is 0 to 100, and Miles takes 0 to 127
    CMP3Stream::Scale(pOut, nRead * nChannels, CMP3Stream::GainMiles(pThis->m_nVolume, (int)((float)nMaster * 1.27f)));
    memset(pOut + nRead * nChannels, 0, (nFrames - nRead) * nChannels * sizeof(int16));
}

void CMP3Player::Pause()
{
    if (!m_bReady || !m_Stream.IsOpen() || m_bDone || m_bPaused)
        return;
    SDL_PauseAudioDevice(m_nDevice, 1);
    m_bPaused = true;
}

void CMP3Player::Resume()
{
    if (!m_bReady || !m_Stream.IsOpen() || !m_bPaused)
        return;
    SDL_PauseAudioDevice(m_nDevice, 0);
    m_bPaused = false;
}

void CMP3Player::Stop()
{
    if (!m_bReady || !m_Stream.IsOpen())
        return;
    SDL_PauseAudioDevice(m_nDevice, 1);
    DeviceLock lock(m_nDevice);
    m_Stream.Close();
    m_bPaused = false;
}

bool CMP3Player::IsPlaying()
{
    DeviceLock lock(m_nDevice);
    return m_Stream.IsOpen() && !m_bPaused && !m_bDone;
}

void CMP3Player::SetVolume(uint16 nVolume)
{
    if (!m_bReady || !m_bInitted)
        return;
    DeviceLock lock(m_nDevice);
    m_nVolume = nVolume;
}

uint32 CMP3Player::GetPosition()
{
    DeviceLock lock(m_nDevice);
    return m_bReady ? m_Stream.PositionMS() : 0;
}

void CMP3Player::SetPosition(int32 nMS)
{
    if (!m_bReady || nMS <= 0)
        return;
    DeviceLock lock(m_nDevice);
    if (m_Stream.IsOpen() && (uint32)nMS < m_Stream.LengthMS())
    {
        const bool bSeek = m_Stream.SeekMS((uint32)nMS);
        dsi_ConsolePrint("MP3: %s %d ms at %.3f", bSeek ? "from" : "cannot go to", nMS, g_pClientMgr->m_CurTime);
    }
}

void CMP3Player::Term()
{
    if (m_nDevice)
        SDL_CloseAudioDevice(m_nDevice);
    m_nDevice = 0;
    m_Stream.Close();
}
