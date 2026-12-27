#ifndef __MUSIC_REVERB_H__
#define __MUSIC_REVERB_H__

// A stand-in for the reverb of Microsoft's software synthesizer (GUID_DMUS_PROP_WavesReverb).
//
// LithTech 2.x sets it from the music control file: REVERB, REVERBINGAIN, REVERBMIX, REVERBTIME and
// REVERBHIGHFREQRTRATIO. The echoes come from an eight line feedback delay network of this file's own.
// It matches the real one's direct level, echo level, decay and the faster decay of the treble.

#include <math.h>
#include <string.h>
#include <vector>

class CMusicReverb
{
public:
    CMusicReverb() : m_bOn(false), m_fDry(1.0f), m_fWet(0.0f) {}

    // fInGain and fMix in dB, fTime in milliseconds to fall 60 dB.
    void Init(float fRate, float fInGain, float fMix, float fTime, float fHFRatio)
    {
        static const float s_fDelayMs[LINES] = { 11.3f, 14.9f, 19.7f, 23.9f, 29.3f, 34.1f, 38.9f, 43.7f };

        if (fMix > 0.0f)     fMix = 0.0f;
        if (fInGain > 0.0f)  fInGain = 0.0f;
        if (fTime < 1.0f)    fTime = 1.0f;
        if (fHFRatio > 1.0f) fHFRatio = 1.0f;
        if (fHFRatio < 0.0f) fHFRatio = 0.0f;

        const float fIn = powf(10.0f, fInGain / 20.0f);
        const float fMixed = powf(10.0f, fMix / 20.0f);
        m_fDry = fIn * sqrtf(1.0f - fMixed * fMixed);

        for (int i = 0; i < LINES; ++i)
        {
            const int nLen = (int)(fRate * s_fDelayMs[i] / 1000.0f) | 1;
            m_Line[i].assign(nLen, 0.0f);
            m_nPos[i] = 0;
            m_fLow[i] = 0.0f;
            m_fGain[i] = powf(10.0f, -3.0f * (nLen * 1000.0f / fRate) / fTime);
        }

        // The longer the echoes last the quieter each is, so that their sum keeps its level.
        const float fMeanGain = powf(10.0f, -3.0f * MEAN_DELAY_MS / fTime);
        m_fWet = fIn * fMixed * WET_LEVEL * sqrtf(1.0f - fMeanGain * fMeanGain);

        // A one pole low pass in each line. Its corner is per second of echo, so the rate does not move it.
        m_fDamp = DAMPING * (1.0f - fHFRatio) * (22050.0f / fRate);
        m_bOn = true;
    }

    void Term() { m_bOn = false; }
    bool IsOn() const { return m_bOn; }

    // Interleaved stereo, in place.
    void Process(float *pSamples, int nFrames)
    {
        if (!m_bOn)
            return;

        for (int n = 0; n < nFrames; ++n, pSamples += 2)
        {
            float fOut[LINES], fSum = 0.0f;
            for (int i = 0; i < LINES; ++i)
            {
                const float f = m_Line[i][m_nPos[i]];
                m_fLow[i] += (f - m_fLow[i]) * (1.0f - m_fDamp);
                fOut[i] = m_fLow[i] * m_fGain[i];
                fSum += fOut[i];
            }
            fSum *= 2.0f / LINES;

            for (int i = 0; i < LINES; ++i)
            {
                // The tiny constant keeps a dying echo out of the denormals.
                m_Line[i][m_nPos[i]] = pSamples[i & 1] + (fOut[i] - fSum) + 1e-18f;
                if (++m_nPos[i] == (int)m_Line[i].size())
                    m_nPos[i] = 0;
            }

            const float fLeft = fOut[0] - fOut[2] + fOut[4] - fOut[6] + 0.4f * (fOut[1] + fOut[3] - fOut[5] - fOut[7]);
            const float fRight = fOut[1] - fOut[3] + fOut[5] - fOut[7] + 0.4f * (fOut[0] + fOut[2] - fOut[4] - fOut[6]);
            pSamples[0] = pSamples[0] * m_fDry + fLeft * m_fWet;
            pSamples[1] = pSamples[1] * m_fDry + fRight * m_fWet;
        }
    }

private:
    enum { LINES = 8 };

    static constexpr float WET_LEVEL = 0.8f;
    static constexpr float MEAN_DELAY_MS = 27.0f;
    static constexpr float DAMPING = 0.06f;

    bool  m_bOn;
    float m_fDry, m_fWet, m_fDamp;
    float m_fGain[LINES], m_fLow[LINES];
    int   m_nPos[LINES];
    std::vector<float> m_Line[LINES];
};

#endif
