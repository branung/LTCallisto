#ifndef __MUSIC_LIVE_H__
#define __MUSIC_LIVE_H__

// Plays DirectMusic segments live: one dmusic performance, synthesized as it is heard, on an audio device of its own.
//
// Die Hard's transitions name no instruments and play on the ones the cue before them set up.
// Its cues run for minutes, and they change on the beat. LT2_5LiveMusic turns this path on.
//
// The sound comes out of SDL's audio thread. Everything here that touches the performance locks that thread out, and
// NextFn runs on it, so NextFn may only read what is written under Lock.

#ifndef __LTBASETYPES_H__
#include "ltbasetypes.h"
#endif

struct MusicLiveParams
{
    uint32  m_nSampleRate;
    uint32  m_nChannels;        // DirectMusic opens them in groups of 16

    bool    m_bReverb;
    float   m_fReverbInGain;    // dB
    float   m_fReverbMix;       // dB
    float   m_fReverbTime;      // ms
    float   m_fReverbHFRatio;
};

enum MusicLiveWhen
{
    MUSICLIVE_NOW,
    MUSICLIVE_GRID,
    MUSICLIVE_BEAT,
    MUSICLIVE_MEASURE,
    MUSICLIVE_QUEUE,    // after the current segment
};

class CMusicLive
{
public:
    // A loaded segment, owned by the player that loaded it
    typedef struct DmSegment *HSEGMENT;

    // A phrase out of a style, played over the music. Owned by the player too.
    typedef const struct MusicLiveMotif *HMOTIF;

    // Names the segment to play when the current one has ended, or NULL to fall silent
    typedef HSEGMENT (*NextFn)(void *pUser);

    // Returns the bytes of a file named by a segment, from malloc, or NULL
    typedef void *(*ResolveFn)(void *pUser, const char *pszName, size_t *pLen);

    static CMusicLive *Create(ResolveFn pResolve, void *pResolveUser, NextFn pNext, void *pNextUser);
    virtual ~CMusicLive() {}

    // NULL if it cannot be read. The same name gives the same segment.
    virtual HSEGMENT Load(const char *pszName) = 0;

    // Gives the channels the instruments of one of a style's bands. Once there is one, the segments' own bands only
    // pick from these, by number.
    virtual bool SetBand(const char *pszStyle, const char *pszBand) = 0;

    // NULL if the style has no motif of that name
    virtual HMOTIF FindMotif(const char *pszStyle, const char *pszMotif) = 0;

    // Plays a motif over the current segment, from its next boundary of the given kind
    virtual void PlayMotif(HMOTIF hMotif, MusicLiveWhen eWhen) = 0;

    // Opens the audio device. Segments may be loaded before or after.
    virtual bool Start(const MusicLiveParams &params) = 0;

    // When the segment itself asks to start: its default resolution
    virtual MusicLiveWhen DefaultWhen(HSEGMENT hSegment) = 0;

    // Plays a segment in place of the current one, at the next boundary of the given kind. Not MUSICLIVE_QUEUE:
    // what follows a segment is NextFn's to say.
    virtual void Play(HSEGMENT hSegment, MusicLiveWhen eWhen) = 0;

    // Silence, at once
    virtual void Stop() = 0;

    // Hundredths of a decibel, 0 being the level DirectMusic plays at
    virtual void SetVolume(int32 nVolume) = 0;

    virtual void Lock() = 0;
    virtual void Unlock() = 0;
};

#endif
