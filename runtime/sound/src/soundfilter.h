// Filters for one sound: the Miles Sound System's, which LithTech 2.2 set through SetSoundFilter

#ifndef __SOUNDFILTER_H__
#define __SOUNDFILTER_H__

#include <stdint.h>
#include <vector>

class CSoundFilter
{
public:

	enum { MAX_PARAMS = 7 };

	CSoundFilter() : m_nType(-1) {}

	// False for a name that isn't known, which leaves no filter. A new filter starts with its default values
	bool	Set(const char *pName);
	bool	SetParam(const char *pName, float fValue);
	void	Clear()			{ m_nType = -1; }
	bool	IsSet() const	{ return m_nType >= 0; }

	// Whether it adds an echo or a room to the sound
	bool	IsEcho() const;

	// Write the filtered sound to aOut in 16 bits and return its channels, or 0 for a format that isn't 8 or 16 bit PCM.
	// The frames from nLoopStart to nLoopEnd hold what the loop sounds like once it has gone around for a while, so echoes run across it. Equal values mean no loop.
	// bCanWiden lets a mono sound become stereo where the filter gives each side its own sound.
	// A sound that doesn't loop can get longer by nMaxTail frames, for as long as its echo is heard.
	int		Apply(const void *pData, uint32_t nFrames, int nChannels, int nBits, uint32_t nRate,
				uint32_t nLoopStart, uint32_t nLoopEnd, bool bCanWiden, uint32_t nMaxTail, std::vector<int16_t> &aOut) const;

private:

	int		m_nType;
	float	m_aParams[MAX_PARAMS];
};

#endif
