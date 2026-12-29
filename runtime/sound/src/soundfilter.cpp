// Filters for one sound. See soundfilter.h

#include "soundfilter.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <memory>

#ifdef _WIN32
#define SF_stricmp _stricmp
#else
#include <strings.h>
#define SF_stricmp strcasecmp
#endif

namespace
{

const double SF_PI = 3.14159265358979323846;
const double SF_MS = 0.001f;		// A float in the original, which rounds a delay's length the same way

enum
{
	SF_STEREODELAY,
	SF_REVERB1,
	SF_REVERB3,
	SF_LOWPASS,
	SF_RESONATOR,
	SF_RINGMOD,
	SF_FLANGE,
	SF_AUTOPAN,
	SF_NUMTYPES
};

struct SFParam
{
	const char	*m_pName;
	float		m_fDefault, m_fMin, m_fMax;		// A maximum of 0 means half the rate
};

struct SFType
{
	const char	*m_pName;
	bool		m_bWidens;		// The two sides differ even for a mono sound
	bool		m_bEcho;		// It adds an echo or a room
	SFParam		m_aParams[CSoundFilter::MAX_PARAMS];
};

// In the order of the enum. The times are in milliseconds and the frequencies in Hz
const SFType g_aTypes[SF_NUMTYPES] =
{
	{ "Stereo Delay Filter", true, true, {
		{ "Stereo Delay TimeL", 200.0f, 0.01f, 2000.0f }, { "Stereo Delay TimeR", 250.0f, 0.01f, 2000.0f },
		{ "Stereo Delay Feedback", 0.5f, 0.0f, 1.0f }, { "Stereo Delay Mix", 0.5f, 0.0f, 1.0f } } },
	{ "Reverb1 Filter", true, true, {
		{ "Reverb Time", 200.0f, 1.0f, 1000.0f }, { "Reverb Mix", 0.2f, 0.0f, 1.0f } } },
	{ "Reverb3 Filter", true, true, {		// In the order of the SF_R3 enum
		{ "Reverb Time", 3000.0f, 0.01f, 10000.0f }, { "Reverb PreDelay", 0.0f, 0.0f, 250.0f }, { "Reverb Damping", 5000.0f, 20.0f, 0.0f },
		{ "Reverb Mix", 0.0f, 0.0f, 1.0f }, { "Reverb Quality", 0.0f, 0.0f, 1.0f }, { "Lowpass Cutoff", 96000.0f, 20.0f, 0.0f },
		{ "Reverb EAX Environment", 0.0f, 0.0f, 25.0f } } },
	{ "LowPass Filter", false, false, {
		{ "LowPass Cutoff", 100.0f, 20.0f, 0.0f } } },
	{ "Resonator EQ Filter", false, false, {
		{ "Resonator Center", 1000.0f, 20.0f, 0.0f }, { "Resonator Width", 200.0f, 20.0f, 0.0f } } },
	{ "Ring Modulator Filter", true, false, {
		{ "Ring Mod Freq", 2.0f, 1.0f, 0.0f }, { "Ring Mod Mode", 1.0f, 0.0f, 1.0f }, { "Ring Mod Mix", 0.5f, 0.0f, 1.0f } } },
	{ "Flange Filter", false, false, {
		{ "Flange Depth", 6.0f, 1.0f, 1000.0f }, { "Flange Feedback", 0.7f, -0.9f, 0.9f },
		{ "Flange Mix", 0.5f, 0.0f, 1.0f }, { "Flange SweepRate", 2.0f, 0.01f, 10.0f } } },
	{ "Autopan Filter", true, false, {
		{ "Autopan Mode", 1.0f, 0.0f, 1.0f }, { "Autopan Rate", 2000.0f, 20.0f, 10000.0f } } },
};

enum
{
	SF_R3_TIME,
	SF_R3_PREDELAY,
	SF_R3_DAMPING,
	SF_R3_MIX,
	SF_R3_QUALITY,
	SF_R3_CUTOFF,
	SF_R3_ENVIRONMENT
};

// What an EAX environment sets: the mix, the time in seconds, the damping as a part of SF_R3_MAXDAMPING, and the predelay in milliseconds
const float SF_R3_MAXDAMPING = 22050.0f / 8.0f;		// The original's part is of its output rate, which is 22050 Hz
const float g_aEnvironments[26][4] =
{
	{ 0.0f, 1.493f, 0.5f, 0.0f }, { 0.25f, 0.1f, 0.4f, 0.0f },
	{ 0.417f, 0.4f, 0.666f, 0.0f }, { 0.5f, 1.499f, 0.166f, 0.0f },
	{ 0.208f, 0.478f, 0.1f, 0.0f }, { 0.3f, 2.309f, 0.6f, 0.0f },
	{ 0.203f, 4.279f, 0.5f, 0.0f }, { 0.5f, 3.961f, 0.5f, 0.0f },
	{ 0.5f, 2.886f, 1.3f, 0.0f }, { 0.361f, 7.284f, 0.332f, 0.0f },
	{ 0.5f, 10.0f, 0.3f, 0.0f }, { 0.153f, 0.259f, 0.55f, 0.0f },
	{ 0.361f, 1.493f, 0.5f, 0.0f }, { 0.444f, 2.697f, 0.638f, 0.0f },
	{ 0.25f, 1.49f, 0.5f, 100.0f }, { 0.111f, 1.49f, 0.5f, 100.0f },
	{ 0.08f, 1.2f, 0.5f, 100.0f }, { 0.05f, 0.8f, 0.7f, 200.0f },
	{ 0.55f, 3.0f, 0.45f, 150.0f }, { 0.12f, 0.8f, 0.18f, 150.0f },
	{ 0.208f, 1.652f, 1.5f, 0.0f }, { 0.652f, 2.886f, 0.25f, 0.0f },
	{ 1.0f, 1.499f, 0.1f, 0.0f }, { 0.875f, 8.392f, 1.39f, 0.0f },
	{ 0.139f, 10.0f, 1.5f, 0.0f }, { 0.486f, 7.563f, 4.0f, 0.0f },
};

// One filter at work. Step takes one frame and gives it back filtered
class SFProcess
{
public:
	virtual ~SFProcess() {}
	virtual void Step(double &fLeft, double &fRight) = 0;

	// How long an echo can be heard, in seconds
	virtual double GetTail() const { return 2.0; }
};

// An echo for each side
class SFStereoDelay : public SFProcess
{
public:
	SFStereoDelay(const float *p, double fRate) : m_fFeedback(p[2]), m_fMix(p[3])
	{
		for (int i = 0; i < 2; i++)
		{
			m_aLine[i].assign(std::max(1, (int)lrint(p[i] * fRate * SF_MS)), 0.0f);
			m_aPos[i] = 0;
		}
	}
	void Step(double &fLeft, double &fRight)
	{
		Side(0, fLeft);
		Side(1, fRight);
	}
private:
	void Side(int i, double &f)
	{
		float &fLine = m_aLine[i][m_aPos[i]];
		const double fDelayed = fLine;
		fLine = (float)(fDelayed * m_fFeedback + f);
		f = (1.0 - m_fMix) * f + m_fMix * fDelayed;
		if (++m_aPos[i] >= m_aLine[i].size())
			m_aPos[i] = 0;
	}
	double				m_fFeedback, m_fMix;
	std::vector<float>	m_aLine[2];
	size_t				m_aPos[2];
};

// Two allpass delays in a row, then a comb for each side
class SFReverb1 : public SFProcess
{
public:
	SFReverb1(const float *p, double fRate) : m_fMix(p[1])
	{
		static const double aLengths[4] = { 0.16463099, 0.51343399, 1.0, 0.83048397 };
		for (int i = 0; i < 4; i++)
		{
			const double fLength = fRate * p[0] * SF_MS * aLengths[i];
			const int nSize = std::max(2, (int)lrint(fLength) - 2);
			m_aLine[i].assign(nSize, 0.0f);
			m_aWrite[i] = 0;
			m_aRead[i] = std::min(nSize - 1, (int)lrint(fLength * 0.5));
			m_aOut[i] = 0.0;
		}
	}
	void Step(double &fLeft, double &fRight)
	{
		double f = (fLeft + fRight) * 0.5;
		for (int i = 0; i < 2; i++)
		{
			const double fOut = m_aOut[i];
			const double fIn = f + 0.7 * fOut;
			Line(i, fIn);
			f = fOut - 0.7 * fIn;
		}
		const double fCombLeft = f + 0.62 * m_aOut[2];
		const double fCombRight = f - 0.71 * m_aOut[3];
		Line(2, fCombLeft);
		Line(3, fCombRight);
		fLeft = (1.0 - m_fMix) * fLeft + m_fMix * m_aOut[2];
		fRight = (1.0 - m_fMix) * fRight + m_fMix * m_aOut[3];
	}
private:
	void Line(int i, double f)
	{
		const int nSize = (int)m_aLine[i].size();
		m_aLine[i][m_aWrite[i]] = (float)f;
		m_aWrite[i] = (m_aWrite[i] + 1) % nSize;
		m_aOut[i] = m_aLine[i][m_aRead[i]];
		m_aRead[i] = (m_aRead[i] + 1) % nSize;
	}
	double				m_fMix;
	std::vector<float>	m_aLine[4];
	int					m_aWrite[4], m_aRead[4];
	double				m_aOut[4];
};

// A second order section, for the low pass and the resonator
class SFBiquad : public SFProcess
{
public:
	SFBiquad(double a0, double a1, double a2, double b1, double b2) : m_a0(a0), m_a1(a1), m_a2(a2), m_b1(b1), m_b2(b2)
	{
		memset(m_aState, 0, sizeof(m_aState));
	}
	static SFBiquad *LowPass(const float *p, double fRate)
	{
		const double c = 1.0 / tan(SF_PI * std::min((double)p[0], fRate * 0.5 - 1.0) / fRate);
		const double q = sqrt(2.0);
		const double a = 1.0 / (1.0 + q * c + c * c);
		return new SFBiquad(a, 2.0 * a, a, 2.0 * (1.0 - c * c) * a, (1.0 - q * c + c * c) * a);
	}
	static SFBiquad *Resonator(const float *p, double fRate)
	{
		const double k = exp(-2.0 * SF_PI * p[1] / fRate);
		const double c = cos(2.0 * SF_PI * p[0] / fRate) * (-4.0 * k / (1.0 + k));
		const double g = (1.0 - k) * sqrt(std::max(0.0, 1.0 - c * c / (4.0 * k)));
		return new SFBiquad(g, 0.0, 0.0, c, k);
	}
	void Step(double &fLeft, double &fRight)
	{
		Side(m_aState[0], fLeft);
		Side(m_aState[1], fRight);
	}
private:
	void Side(double *s, double &f)
	{
		const double y = m_a0 * f + m_a1 * s[0] + m_a2 * s[1] - m_b1 * s[2] - m_b2 * s[3];
		s[1] = s[0];
		s[0] = f;
		s[3] = s[2];
		s[2] = y + 1e-10;
		f = y;
	}
	double	m_a0, m_a1, m_a2, m_b1, m_b2;
	double	m_aState[2][4];
};

// A room: a low pass, four combs side by side, then two allpass delays in a row
class SFReverb3 : public SFProcess
{
public:
	SFReverb3(const float *p, double fRate) : m_fTime(p[SF_R3_TIME] * SF_MS), m_fMix(p[SF_R3_MIX]), m_bSplit(p[SF_R3_QUALITY] >= 0.0001f)
	{
		static const float aLengths[NUMLINES] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.005f, 0.0017f };
		static const float aAllpassTimes[2] = { 0.0968535f, 0.032924f };
		for (int i = 0; i < NUMLINES; i++)
		{
			for (int c = 0; c < 2; c++)
				m_aLines[c][i].Init((int)lrint(aLengths[i] * fRate));
			m_aGains[i] = (float)pow(SF_MS, aLengths[i] / (i < 4 ? m_fTime : aAllpassTimes[i - 4]));
		}
		for (int c = 0; c < 2; c++)
			m_aPreDelay[c].Init((int)lrint(p[SF_R3_PREDELAY] * SF_MS * fRate));
		m_pDamping.reset(SFBiquad::LowPass(p + SF_R3_DAMPING, fRate));
		if (p[SF_R3_CUTOFF] < fRate * 0.5 - 0.0001)
			m_pCutoff.reset(SFBiquad::LowPass(p + SF_R3_CUTOFF, fRate));
	}
	void Step(double &fLeft, double &fRight)
	{
		if (m_fMix >= 0.0001)
		{
			// Both sides share a room, unless the quality is on
			double a[2] = { m_bSplit ? fLeft : fLeft + fRight, m_bSplit ? fRight : 0.0 };
			for (int c = 0; c < 2; c++)
			{
				const double f = m_aPreDelay[c].Get();
				m_aPreDelay[c].Put(a[c]);
				a[c] = f;
			}
			m_pDamping->Step(a[0], a[1]);

			double aWet[2];
			Room(0, a[0], aWet[0], aWet[1]);
			if (m_bSplit)
			{
				double fUnused;
				Room(1, a[1], fUnused, aWet[1]);
			}
			fLeft = aWet[0] * m_fMix + fLeft * (1.0 - m_fMix);
			fRight = aWet[1] * m_fMix + fRight * (1.0 - m_fMix);
		}
		if (m_pCutoff)
			m_pCutoff->Step(fLeft, fRight);
	}
	double GetTail() const { return m_fTime; }
private:
	enum { NUMLINES = 6 };

	struct SFLine
	{
		void	Init(int nSize)	{ m_aData.assign(std::max(1, nSize), 0.0f); m_nPos = 0; }
		double	Get() const		{ return m_aData[m_nPos]; }
		void	Put(double f)
		{
			m_aData[m_nPos] = (float)f;
			if (++m_nPos >= m_aData.size())
				m_nPos = 0;
		}
		std::vector<float>	m_aData;
		size_t				m_nPos;
	};

	// The last delay takes its sound a little louder for the left than for the right
	void Room(int c, double fIn, double &fLeft, double &fRight)
	{
		SFLine *pLines = m_aLines[c];
		double fSum = 0.0;
		for (int i = 0; i < 4; i++)
		{
			const double f = pLines[i].Get();
			fSum += f;
			pLines[i].Put(f * m_aGains[i] + fIn);
		}
		double fDelayed = pLines[4].Get();
		const double fFirst = fSum + fDelayed * m_aGains[4];
		pLines[4].Put(fFirst);
		const double f = fDelayed - fFirst * m_aGains[4];

		fDelayed = pLines[5].Get();
		const double fBack = fDelayed * m_aGains[5];
		pLines[5].Put(f * 0.25 + fBack);
		fLeft = fDelayed - (f * 0.25 + fBack) * m_aGains[5];
		fRight = fDelayed - (f * 0.15 + fBack) * m_aGains[5];
	}

	double						m_fTime, m_fMix;
	bool						m_bSplit;
	double						m_aGains[NUMLINES];
	SFLine						m_aLines[2][NUMLINES], m_aPreDelay[2];
	std::unique_ptr<SFBiquad>	m_pDamping, m_pCutoff;
};

class SFRingMod : public SFProcess
{
public:
	SFRingMod(const float *p, double fRate) : m_fStep(2.0 * SF_PI * p[0] / fRate), m_bSplit(p[1] >= 0.5f), m_fMix(p[2]), m_fPos(0.0) {}
	void Step(double &fLeft, double &fRight)
	{
		const double fSin = sin(m_fStep * m_fPos);
		fLeft *= fSin * m_fMix + (1.0 - m_fMix);
		fRight *= (m_bSplit ? cos(m_fStep * m_fPos) : fSin) * m_fMix + (1.0 - m_fMix);
		m_fPos += 1.0;
	}
private:
	double	m_fStep;
	bool	m_bSplit;
	double	m_fMix, m_fPos;
};

// A short delay that sweeps between nothing and the depth. Both sides get the same sound
class SFFlange : public SFProcess
{
public:
	SFFlange(const float *p, double fRate) : m_fFeedback(p[1]), m_fMix(p[2]), m_nWrite(0), m_nRead0(0), m_nRead1(0)
	{
		memset(m_aLine, 0, sizeof(m_aLine));
		m_nStep = (int)lrint(p[3] * 65.536);
		m_nLow = std::max(0, SIZE - 2 - (int)lrint(fRate * SF_MS * p[0]));
		m_nPos = ((m_nLow + SIZE - 2) / 2) << 16;
	}
	void Step(double &fLeft, double &fRight)
	{
		const double f = (fLeft + fRight) * 0.5;
		const int nPart = m_nPos & 0xffff;
		const double fWet = ((65536 - nPart) * (double)m_aLine[m_nRead1] + nPart * (double)m_aLine[m_nRead0]) / 65536.0;
		m_aLine[m_nWrite] = (float)(fWet * m_fFeedback + f);
		fLeft = fRight = fWet * m_fMix + f * (1.0 - m_fMix);
		m_nPos += m_nStep;
		m_nWrite = (m_nWrite + 1) & (SIZE - 1);
		const int nWhole = m_nPos >> 16;
		m_nRead0 = (nWhole + m_nWrite) & (SIZE - 1);
		m_nRead1 = (m_nRead0 - 1) & (SIZE - 1);
		if (nWhole >= SIZE - 2 || nWhole <= m_nLow)
			m_nStep = -m_nStep;
	}
private:
	enum { SIZE = 4096 };
	double	m_fFeedback, m_fMix;
	float	m_aLine[SIZE];
	int		m_nStep, m_nLow, m_nPos, m_nWrite, m_nRead0, m_nRead1;
};

// From the left to the right, and back in mode 1
class SFAutopan : public SFProcess
{
public:
	SFAutopan(const float *p, double fRate) : m_bBack(p[0] >= 0.5f), m_fStep(2.0 / p[1] / (fRate * SF_MS)), m_fPos(0.0) {}
	void Step(double &fLeft, double &fRight)
	{
		if (m_fPos > 1.0)
			fLeft *= 2.0 - m_fPos;
		else
			fRight *= m_fPos;
		m_fPos += m_fStep;
		if (m_fPos <= 0.0)
		{
			m_fPos = 0.0;
			m_fStep = -m_fStep;
		}
		else if (m_fPos >= 2.0)
		{
			m_fPos = m_bBack ? 2.0 : 0.0;
			if (m_bBack)
				m_fStep = -m_fStep;
		}
	}
private:
	bool	m_bBack;
	double	m_fStep, m_fPos;
};

SFProcess *SF_Create(int nType, const float *p, double fRate)
{
	switch (nType)
	{
	case SF_STEREODELAY:	return new SFStereoDelay(p, fRate);
	case SF_REVERB1:		return new SFReverb1(p, fRate);
	case SF_REVERB3:		return new SFReverb3(p, fRate);
	case SF_LOWPASS:		return SFBiquad::LowPass(p, fRate);
	case SF_RESONATOR:		return SFBiquad::Resonator(p, fRate);
	case SF_RINGMOD:		return new SFRingMod(p, fRate);
	case SF_FLANGE:			return new SFFlange(p, fRate);
	case SF_AUTOPAN:		return new SFAutopan(p, fRate);
	}
	return NULL;
}

int16_t SF_ToSample(double f)
{
	return (int16_t)lrint(std::max(-32768.0, std::min(32767.0, f)));
}

}

bool CSoundFilter::Set(const char *pName)
{
	m_nType = -1;
	for (int i = 0; pName && i < SF_NUMTYPES; i++)
	{
		if (SF_stricmp(pName, g_aTypes[i].m_pName) == 0)
		{
			m_nType = i;
			for (int j = 0; j < MAX_PARAMS; j++)
				m_aParams[j] = g_aTypes[i].m_aParams[j].m_fDefault;
		}
	}
	return IsSet();
}

bool CSoundFilter::SetParam(const char *pName, float fValue)
{
	for (int j = 0; IsSet() && pName && j < MAX_PARAMS; j++)
	{
		const SFParam &param = g_aTypes[m_nType].m_aParams[j];
		if (param.m_pName && SF_stricmp(pName, param.m_pName) == 0)
		{
			m_aParams[j] = std::max(param.m_fMin, param.m_fMax ? std::min(param.m_fMax, fValue) : fValue);
			if (m_nType == SF_REVERB3 && j == SF_R3_ENVIRONMENT)
			{
				const float *pRoom = g_aEnvironments[lrintf(m_aParams[j])];
				m_aParams[SF_R3_MIX] = pRoom[0];
				m_aParams[SF_R3_TIME] = pRoom[1] * 1000.0f;
				m_aParams[SF_R3_DAMPING] = std::max(200.0f, std::min(1.0f, pRoom[2]) * SF_R3_MAXDAMPING);
				m_aParams[SF_R3_PREDELAY] = pRoom[3];
			}
			return true;
		}
	}
	return false;
}

bool CSoundFilter::IsEcho() const
{
	return IsSet() && g_aTypes[m_nType].m_bEcho;
}

int CSoundFilter::Apply(const void *pData, uint32_t nFrames, int nChannels, int nBits, uint32_t nRate,
	uint32_t nLoopStart, uint32_t nLoopEnd, bool bCanWiden, uint32_t nMaxTail, std::vector<int16_t> &aOut) const
{
	if (!IsSet() || !pData || !nFrames || !nRate || (nChannels != 1 && nChannels != 2) || (nBits != 8 && nBits != 16))
		return 0;

	const SFType &type = g_aTypes[m_nType];
	float aParams[MAX_PARAMS];
	for (int j = 0; j < MAX_PARAMS; j++)
	{
		aParams[j] = m_aParams[j];
		if (type.m_aParams[j].m_pName && !type.m_aParams[j].m_fMax)
			aParams[j] = std::min(aParams[j], nRate * 0.5f);
	}

	std::unique_ptr<SFProcess> pProcess(SF_Create(m_nType, aParams, nRate));
	const int nOut = (nChannels == 2 || (bCanWiden && type.m_bWidens)) ? 2 : 1;
	aOut.resize((size_t)nFrames * nOut);

	nLoopEnd = std::min(nLoopEnd, nFrames);
	const bool bLoop = nLoopStart < nLoopEnd;

	// A loop goes around until its echoes have built up, and the last time goes on from there to the end
	const int nPasses = bLoop ? 2 + (int)(pProcess->GetTail() * nRate / (nLoopEnd - nLoopStart)) : 1;
	for (int nPass = 0; nPass < nPasses; nPass++)
	{
		const uint32_t nEnd = nPass < nPasses - 1 ? nLoopEnd : nFrames;
		for (uint32_t i = nPass ? nLoopStart : 0; i < nEnd; i++)
		{
			double a[2];
			for (int c = 0; c < 2; c++)
			{
				const size_t n = (size_t)i * nChannels + (nChannels == 2 ? c : 0);
				a[c] = nBits == 16 ? ((const int16_t*)pData)[n] : (((const uint8_t*)pData)[n] - 128) * 256.0;
			}
			pProcess->Step(a[0], a[1]);
			if (nOut == 2)
			{
				aOut[(size_t)i * 2] = SF_ToSample(a[0]);
				aOut[(size_t)i * 2 + 1] = SF_ToSample(a[1]);
			}
			else
				aOut[i] = SF_ToSample((a[0] + a[1]) * 0.5);
		}
	}

	if (!bLoop && nMaxTail && type.m_bEcho)
	{
		// The echo goes on after the sound, and what is too quiet to hear is cut off its end
		const int nQuiet = 32;
		size_t nKeep = aOut.size();
		aOut.reserve(nKeep + (size_t)nMaxTail * nOut);
		for (uint32_t i = 0; i < nMaxTail; i++)
		{
			double a[2] = { 0.0, 0.0 };
			pProcess->Step(a[0], a[1]);
			if (nOut == 1)
				a[0] = (a[0] + a[1]) * 0.5;
			bool bHeard = false;
			for (int c = 0; c < nOut; c++)
			{
				aOut.push_back(SF_ToSample(a[c]));
				bHeard = bHeard || abs(aOut.back()) > nQuiet;
			}
			if (bHeard)
				nKeep = aOut.size();
		}
		aOut.resize(nKeep);
	}
	return nOut;
}
