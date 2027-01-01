// Talon's MP3 player, which plays one MP3 file at a time as the music.
// CMP3Stream decodes and SDL plays, on a device of its own. As in Talon, its volume is under the sound's master volume.

#ifndef __MP3PLAYER_H__
#define __MP3PLAYER_H__

#include "ltbasedefs.h"

#include "mp3stream.h"

#include <SDL.h>

#include <string>

class CMP3Player
{
public:
    CMP3Player();
    ~CMP3Player();

    //! Ready only while the sound manager has a driver. Once it has been asked without one, it stays silent.
    void   Init();
    void   Play(const char *pszFile);
    void   Pause();
    void   Resume();
    void   Stop();
    bool   IsPlaying();
    uint16 GetVolume() { return m_bReady ? m_nVolume : 0; }
    //! 0 to 127, Miles' range.
    void   SetVolume(uint16 nVolume);
    //! Milliseconds. SetPosition takes one strictly inside the song.
    uint32 GetPosition();
    void   SetPosition(int32 nMS);

    //! Closes the device.
    void   Term();

private:
    static void SDLCALL Callback(void *pUser, Uint8 *pStream, int nBytes);
    bool OpenDevice();

    CMP3Stream        m_Stream;
    SDL_AudioDeviceID m_nDevice;
    uint32            m_nDeviceRate, m_nDeviceChannels;
    bool              m_bReady, m_bInitted, m_bPaused;
    bool              m_bDrained; // the file's last sample is with the device
    bool              m_bDone;
    uint16            m_nVolume;
    std::string       m_sMissing; // the song last reported as such
};

CMP3Player &GetMP3Player();

#endif // __MP3PLAYER_H__
