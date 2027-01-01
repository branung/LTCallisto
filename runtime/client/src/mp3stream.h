// One MP3 file, decoded as it is read, with the volume Talon's Miles 6.0f gives it.
// It uses no engine code and no audio device. mp3player.h plays it.

#ifndef __MP3STREAM_H__
#define __MP3STREAM_H__

#include <stddef.h>
#include <stdint.h>

#include <memory>
#include <vector>

struct ma_dr_mp3_state;

class CMP3Stream
{
public:
    CMP3Stream();
    ~CMP3Stream();

    //! Takes the whole file into memory and reads its first frame. False if it cannot be read or is no MP3.
    bool Open(const char *pszFile);
    void Close();
    bool IsOpen() const { return m_pState != nullptr; }

    uint32_t Channels() const;
    uint32_t Rate() const;

    //! The next nFrames, decoded. Fewer at the end.
    size_t   Read(int16_t *pOut, size_t nFrames);

    //! Where the next Read starts, and the whole length, in milliseconds. The first LengthMS reads the
    //! whole file's frame headers, and makes the table SeekMS uses.
    uint32_t PositionMS() const;
    uint32_t LengthMS();
    bool     SeekMS(uint32_t nMS);

    //! Miles' gain, as 2048ths: a stream volume (0..127) under a digital master volume (0..127), panned to the center
    static int GainMiles(int nStreamVolume, int nMasterVolume);
    static void Scale(int16_t *pSamples, size_t nSamples, int nGain);

private:
    std::unique_ptr<ma_dr_mp3_state> m_pState;
    std::vector<uint8_t>             m_File; // the state points into it
};

#endif // __MP3STREAM_H__
