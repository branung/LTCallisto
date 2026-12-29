#include "iltsound.h"
#include "SDL.h"
#include "wave.h"
#include <iostream>
#ifdef _LINUX
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/efx.h>
#include <AL/efx-presets.h>
#else
#include <al.h>
#include <alc.h>
#include <efx.h>
#include <efx-presets.h>
#endif
#ifndef _WIN32
#include <mpg123.h>
#endif
#include <algorithm>
#include <atomic>
#include <vector>
#include <math.h>
#include <string.h>

void dsi_PrintToConsole(const char *pMsg, ...);

typedef sint16	S16;
typedef uint16	U16;
typedef sint32	S32;
typedef uint32	U32;
typedef lpvoid	PTR;

#define CHUNK_ID_RIFF			0x46464952	// 'RIFF'
#define CHUNK_ID_WAVE			0x45564157	// 'WAVE'
#define CHUNK_ID_FACT			0x74636166	// 'fact'
#define CHUNK_ID_DATA			0x61746164	// 'data'
#define CHUNK_ID_WAVH			0x68766177	// 'wavh'
#define CHUNK_ID_FMT			0x20746d66	// 'fmt'
#define CHUNK_ID_GUID			0x64697567	// 'guid'

enum
{
	PROVIDER_OPENAL = 0,
	NUM_PROVIDERS
};

#define MAX_USER_DATA_INDEX 7
#define	MAX_WAVE_STREAMS		16

#if 0
#define PRINTSTUB printf("STUB: %s in %s:%i\n", __FUNCTION__, __FILE__, __LINE__);
#else
#define PRINTSTUB
#endif

// AL_SOFT_loop_points, which alext.h names
#ifndef AL_LOOP_POINTS_SOFT
#define AL_LOOP_POINTS_SOFT 0x2015
#endif

//ADPCM decoding from https://github.com/dbry/adpcm-xq/
//see adpcm_license.txt for details.

/* step table */
static const uint16_t step_table[89] = {
    7, 8, 9, 10, 11, 12, 13, 14,
    16, 17, 19, 21, 23, 25, 28, 31,
    34, 37, 41, 45, 50, 55, 60, 66,
    73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411,
    1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
    3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767
};

/* step index tables */
static const int index_table[] = {
    /* adpcm data size is 4 */
    -1, -1, -1, -1, 2, 4, 6, 8
};

#define CLIP(data, min, max) \
if ((data) > (max)) data = max; \
else if ((data) < (min)) data = min;

int adpcm_decode_block (int16_t *outbuf, const uint8_t *inbuf, size_t inbufsize, int channels)
{
    int ch, samples = 1, chunks;
    int32_t pcmdata[2];
    int8_t index[2];

    if (inbufsize < (uint32_t) channels * 4)
        return 0;

    for (ch = 0; ch < channels; ch++) {
        *outbuf++ = pcmdata[ch] = (int16_t) (inbuf [0] | (inbuf [1] << 8));
        index[ch] = inbuf [2];

        if (index [ch] < 0 || index [ch] > 88 || inbuf [3])     // sanitize the input a little...
            return 0;

        inbufsize -= 4;
        inbuf += 4;
    }

    chunks = inbufsize / (channels * 4);
    samples += chunks * 8;

    while (chunks--) {
        int ch, i;

        for (ch = 0; ch < channels; ++ch) {

            for (i = 0; i < 4; ++i) {
                int step = step_table [index [ch]], delta = step >> 3;

                if (*inbuf & 1) delta += (step >> 2);
                if (*inbuf & 2) delta += (step >> 1);
                if (*inbuf & 4) delta += step;
                if (*inbuf & 8) delta = -delta;

                pcmdata[ch] += delta;
                index[ch] += index_table [*inbuf & 0x7];
                CLIP(index[ch], 0, 88);
                CLIP(pcmdata[ch], -32768, 32767);
                outbuf [i * 2 * channels] = pcmdata[ch];

                step = step_table [index [ch]], delta = step >> 3;

                if (*inbuf & 0x10) delta += (step >> 2);
                if (*inbuf & 0x20) delta += (step >> 1);
                if (*inbuf & 0x40) delta += step;
                if (*inbuf & 0x80) delta = -delta;

                pcmdata[ch] += delta;
                index[ch] += index_table [(*inbuf >> 4) & 0x7];
                CLIP(index[ch], 0, 88);
                CLIP(pcmdata[ch], -32768, 32767);
                outbuf [(i * 2 + 1) * channels] = pcmdata[ch];

                inbuf++;
            }

            outbuf++;
        }

        outbuf += channels * 7;
    }

    return samples;
}

// IMA ADPCM to 16-bit PCM, block by block. A file's last block can be short, so it's decoded at its own
// length and what it can't fill stays silent. NULL on bad data
static char* adpcm_decode_data(void* p, size_t data_size, int num_channels,
	size_t num_samples, int block_size)
{
    const size_t header = (size_t)num_channels * 4;
    int samples_per_block = (block_size - num_channels * 4) * (num_channels ^ 3) + 1;
    // adpcm_decode_block writes whole blocks, so there's a block of room beyond num_samples
    const size_t pcm_bytes = (num_samples + samples_per_block) * num_channels * 2;
    char* pcm_block = new char[pcm_bytes]();
    unsigned char* adpcm_block = new unsigned char[block_size];
    char* pcm_ptr = pcm_block;
    const char* in = (const char*)p;
    size_t left = data_size;

    while (num_samples && left >= header)
    {
		int this_block_adpcm_samples = samples_per_block;
		int this_block_pcm_samples = samples_per_block;
		int this_block_size = block_size;

		if (this_block_adpcm_samples > (int)num_samples)
		{
			this_block_adpcm_samples = ((num_samples + 6) & ~7) + 1;
			this_block_size = (this_block_adpcm_samples - 1) / (num_channels ^ 3) + (num_channels * 4);
			this_block_pcm_samples = num_samples;
		}
		if ((size_t)this_block_size > left)
		{
			// The file's short last block
			this_block_size = (int)left;
			this_block_adpcm_samples = 1 + (int)((left - header) / header) * 8;
			if (this_block_pcm_samples > this_block_adpcm_samples)
				this_block_pcm_samples = this_block_adpcm_samples;
		}

		memcpy(adpcm_block, in, this_block_size);
		in += this_block_size;
		left -= this_block_size;

		int ret_samples = adpcm_decode_block ((int16_t*)pcm_ptr,
			(uint8_t*)adpcm_block, this_block_size, num_channels);
		if (ret_samples != this_block_adpcm_samples)
		{
			delete [] adpcm_block;
			delete [] pcm_block;
			return NULL;
		}

		pcm_ptr += this_block_pcm_samples * 2 * num_channels;
		num_samples -= this_block_pcm_samples;

    }

    delete [] adpcm_block;
    return (char*)pcm_block;
}

#ifdef _WIN32
// Windows decodes MP3 with its own ACM codec, as the DirectSound driver does.
// It's in openal_acm.cpp because the ACM headers don't compile with the engine's types.
char* openal_AcmDecodeMp3(const char* p, unsigned int length, const void* pWaveFormatEx,
	unsigned short* pnChannels, unsigned long* pnRate, unsigned int* pnOutLen);

static char* mpeg3_decode(char* p, unsigned int length,
	unsigned int* uncompressedSize, WAVEFORMATEX* wfmt)
{
	unsigned short nChannels = 0;
	unsigned long nRate = 0;
	unsigned int nOut = 0;
	char* pPcm = openal_AcmDecodeMp3(p, length, wfmt, &nChannels, &nRate, &nOut);
	if (!pPcm)
	{
		dsi_PrintToConsole("OpenAL: Windows could not decode an MP3 sound");
		return NULL;
	}
	wfmt->nChannels = nChannels;
	wfmt->wBitsPerSample = 16;
	wfmt->nSamplesPerSec = nRate;
	*uncompressedSize = nOut;
	return pPcm;
}
#else
#define OUTBUFF 1024
static char* mpeg3_decode(char* p, unsigned int length,
	unsigned int* uncompressedSize, WAVEFORMATEX* wfmt)
{
	mpg123_handle* handle;

	size_t size;
	char* newbuf;
	std::vector<char> test;
	unsigned char out[OUTBUFF]; /* output buffer */
	size_t len;
	int ret;
	size_t in = 0, outc = 0;
	unsigned int i;
	handle = mpg123_new(NULL, &ret);
	long rate;
	int channels, enc;
	if(handle == NULL)
	{
		printf("Unable to create mpg123 handle: %s\n", mpg123_plain_strerror(ret));
		return NULL;
	}

	mpg123_param(handle, MPG123_FLAGS, MPG123_QUIET, 0.0);
	mpg123_open_feed(handle);

	if(handle == NULL)
	{
		return NULL;
	}

	/* Feed input chunk and get first chunk of decoded audio. */
	ret = mpg123_decode(handle,(unsigned char*)p,length,out,OUTBUFF,&size);
	if(ret == MPG123_NEW_FORMAT)
	{
		mpg123_getformat(handle, &rate, &channels, &enc);
		//printf( "New format: %li Hz, %i channels, encoding value %i\n", rate, channels, enc);
		wfmt->nChannels = channels;
		if (enc == MPG123_ENC_SIGNED_16)
		{
			wfmt->wBitsPerSample = 16;
		}
		else
		{
			//assume invalid for now
			wfmt->wBitsPerSample = 0;
		}
		wfmt->nSamplesPerSec = rate;
	}
	// The first call can already return samples
	for (i = 0; i < size; i++)
	{
		test.push_back(out[i]);
	}
	outc += size;

	while(ret != MPG123_ERR && ret != MPG123_NEED_MORE)
	{
		ret = mpg123_decode(handle,NULL,0,out,OUTBUFF,&size);
		for (i = 0; i < size; i++)
		{
			test.push_back(out[i]);
		}
		outc += size;
	}

	if(ret == MPG123_ERR)
	{
		printf("mpg123 error: %s", mpg123_strerror(handle));
		mpg123_delete(handle);
		return NULL;
	}

	mpg123_delete(handle);
	if (test.size() == 0)
	{
		return NULL;
	}

	newbuf = new char[test.size()];
	memcpy(newbuf, test.data(), test.size() * sizeof(char));

	*uncompressedSize = (unsigned int)test.size();

	return newbuf;
}
#endif // _WIN32

// ---------------------------------------------------------------------------
// EAX reverb through EFX
//
// LT1 set the room's reverb through the 3D provider by name: "EAX environment selection", "EAX effect volume"
// and "EAX decay time", and "EAX sample reverb mix" on each 3D sample. Under LT1Reverb this driver answers them
// with one effect slot, which holds OpenAL Soft's preset for the environment.
// Only 3D samples send to it, because no 2D sample had EAX in LT1.
// ---------------------------------------------------------------------------
namespace
{
	LPALGENEFFECTS					p_alGenEffects;
	LPALDELETEEFFECTS				p_alDeleteEffects;
	LPALEFFECTI						p_alEffecti;
	LPALEFFECTF						p_alEffectf;
	LPALEFFECTFV					p_alEffectfv;
	LPALGENAUXILIARYEFFECTSLOTS		p_alGenAuxiliaryEffectSlots;
	LPALDELETEAUXILIARYEFFECTSLOTS	p_alDeleteAuxiliaryEffectSlots;
	LPALAUXILIARYEFFECTSLOTI		p_alAuxiliaryEffectSloti;
	LPALAUXILIARYEFFECTSLOTF		p_alAuxiliaryEffectSlotf;
	LPALGENFILTERS					p_alGenFilters;
	LPALDELETEFILTERS				p_alDeleteFilters;
	LPALFILTERI						p_alFilteri;
	LPALFILTERF						p_alFilterf;

	struct ReverbState
	{
		bool	m_bEfx;			// the effect and its slot exist
		bool	m_bEaxReverb;	// AL_EFFECT_EAXREVERB; else the standard reverb
		bool	m_bActive;		// the engine has set an environment
		ALuint	m_uiEffect;
		ALuint	m_uiSlot;
		int32	m_nEnvironment;
		bool	m_bRoomType;	// The environment came as "Room type"
		float	m_fVolume;
		float	m_fDecayTime;
		EFXEAXREVERBPROPERTIES	m_Listener;	// EAX 2.0's listener, as last set
		ALuint	m_uiDirectFilter;			// EAX 2.0's "Direct", on the 3D sounds
		bool	m_bDirect;					// it is not 0
	};
	ReverbState g_Reverb;

	const EFXEAXREVERBPROPERTIES g_aEaxEnvironments[26] =
	{
		EFX_REVERB_PRESET_GENERIC,		EFX_REVERB_PRESET_PADDEDCELL,	EFX_REVERB_PRESET_ROOM,
		EFX_REVERB_PRESET_BATHROOM,		EFX_REVERB_PRESET_LIVINGROOM,	EFX_REVERB_PRESET_STONEROOM,
		EFX_REVERB_PRESET_AUDITORIUM,	EFX_REVERB_PRESET_CONCERTHALL,	EFX_REVERB_PRESET_CAVE,
		EFX_REVERB_PRESET_ARENA,		EFX_REVERB_PRESET_HANGAR,		EFX_REVERB_PRESET_CARPETEDHALLWAY,
		EFX_REVERB_PRESET_HALLWAY,		EFX_REVERB_PRESET_STONECORRIDOR,EFX_REVERB_PRESET_ALLEY,
		EFX_REVERB_PRESET_FOREST,		EFX_REVERB_PRESET_CITY,			EFX_REVERB_PRESET_MOUNTAINS,
		EFX_REVERB_PRESET_QUARRY,		EFX_REVERB_PRESET_PLAIN,		EFX_REVERB_PRESET_PARKINGLOT,
		EFX_REVERB_PRESET_SEWERPIPE,	EFX_REVERB_PRESET_UNDERWATER,	EFX_REVERB_PRESET_DRUGGED,
		EFX_REVERB_PRESET_DIZZY,		EFX_REVERB_PRESET_PSYCHOTIC
	};
}

// EAX 1.0's default volume for each environment, in the same order. At this volume the preset plays as designed
static const float g_aEaxDefaultVolumes[26] =
{
	0.5f,	0.25f,	0.417f,	0.653f,	0.208f,	0.5f,	0.403f,	0.5f,	0.5f,
	0.361f,	0.5f,	0.153f,	0.361f,	0.444f,	0.25f,	0.111f,	0.111f,	0.194f,
	1.0f,	0.097f,	0.208f,	0.652f,	1.0f,	0.875f,	0.139f,	0.486f
};

static void Reverb_Term()
{
	if (g_Reverb.m_uiSlot && p_alDeleteAuxiliaryEffectSlots)
		p_alDeleteAuxiliaryEffectSlots(1, &g_Reverb.m_uiSlot);
	if (g_Reverb.m_uiEffect && p_alDeleteEffects)
		p_alDeleteEffects(1, &g_Reverb.m_uiEffect);
	if (g_Reverb.m_uiDirectFilter && p_alDeleteFilters)
		p_alDeleteFilters(1, &g_Reverb.m_uiDirectFilter);
	memset(&g_Reverb, 0, sizeof(g_Reverb));
}

static void Reverb_Init(ALCdevice* pDevice)
{
	memset(&g_Reverb, 0, sizeof(g_Reverb));
	g_Reverb.m_fDecayTime = 1.49f;
	g_Reverb.m_Listener = g_aEaxEnvironments[0];

	if (!pDevice || !alcIsExtensionPresent(pDevice, "ALC_EXT_EFX"))
	{
		dsi_PrintToConsole("OpenAL: no EFX, so no reverb");
		return;
	}

	p_alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
	p_alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
	p_alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
	p_alEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");
	p_alEffectfv = (LPALEFFECTFV)alGetProcAddress("alEffectfv");
	p_alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
	p_alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
	p_alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");
	p_alAuxiliaryEffectSlotf = (LPALAUXILIARYEFFECTSLOTF)alGetProcAddress("alAuxiliaryEffectSlotf");
	if (!p_alGenEffects || !p_alDeleteEffects || !p_alEffecti || !p_alEffectf || !p_alEffectfv ||
		!p_alGenAuxiliaryEffectSlots || !p_alDeleteAuxiliaryEffectSlots || !p_alAuxiliaryEffectSloti ||
		!p_alAuxiliaryEffectSlotf)
	{
		dsi_PrintToConsole("OpenAL: EFX is missing an entry point, so no reverb");
		return;
	}

	ALCint nSends = 0;
	alcGetIntegerv(pDevice, ALC_MAX_AUXILIARY_SENDS, 1, &nSends);

	alGetError();
	p_alGenEffects(1, &g_Reverb.m_uiEffect);
	if (alGetError() != AL_NO_ERROR)
	{
		g_Reverb.m_uiEffect = 0;
		return;
	}
	p_alEffecti(g_Reverb.m_uiEffect, AL_EFFECT_TYPE, AL_EFFECT_EAXREVERB);
	g_Reverb.m_bEaxReverb = (alGetError() == AL_NO_ERROR);
	if (!g_Reverb.m_bEaxReverb)
	{
		p_alEffecti(g_Reverb.m_uiEffect, AL_EFFECT_TYPE, AL_EFFECT_REVERB);
		if (alGetError() != AL_NO_ERROR)
		{
			Reverb_Term();
			return;
		}
	}

	p_alGenAuxiliaryEffectSlots(1, &g_Reverb.m_uiSlot);
	if (alGetError() != AL_NO_ERROR || nSends < 1)
	{
		g_Reverb.m_uiSlot = 0;
		Reverb_Term();
		dsi_PrintToConsole("OpenAL: no auxiliary send, so no reverb");
		return;
	}
	p_alAuxiliaryEffectSlotf(g_Reverb.m_uiSlot, AL_EFFECTSLOT_GAIN, 0.0f);

	p_alGenFilters = (LPALGENFILTERS)alGetProcAddress("alGenFilters");
	p_alDeleteFilters = (LPALDELETEFILTERS)alGetProcAddress("alDeleteFilters");
	p_alFilteri = (LPALFILTERI)alGetProcAddress("alFilteri");
	p_alFilterf = (LPALFILTERF)alGetProcAddress("alFilterf");
	if (p_alGenFilters && p_alDeleteFilters && p_alFilteri && p_alFilterf)
	{
		p_alGenFilters(1, &g_Reverb.m_uiDirectFilter);
		p_alFilteri(g_Reverb.m_uiDirectFilter, AL_FILTER_TYPE, AL_FILTER_LOWPASS);
		if (alGetError() != AL_NO_ERROR)
			g_Reverb.m_uiDirectFilter = 0;
	}

	g_Reverb.m_bEfx = true;
	dsi_PrintToConsole("OpenAL: EFX reverb ready (%s, %d sends)",
		g_Reverb.m_bEaxReverb ? "EAX reverb" : "standard reverb", (int)nSends);
}

static float Reverb_Clamp(float f, float fMin, float fMax)
{
	return f < fMin ? fMin : (f > fMax ? fMax : f);
}

// A slot copies its effect's parameters when the effect is attached, so it's attached again after every change
static void Reverb_Load(const EFXEAXREVERBPROPERTIES& r, float fDecay, float fSlotGain)
{
	const ALuint e = g_Reverb.m_uiEffect;

	if (g_Reverb.m_bEaxReverb)
	{
		p_alEffectf(e, AL_EAXREVERB_DENSITY, r.flDensity);
		p_alEffectf(e, AL_EAXREVERB_DIFFUSION, r.flDiffusion);
		p_alEffectf(e, AL_EAXREVERB_GAIN, r.flGain);
		p_alEffectf(e, AL_EAXREVERB_GAINHF, r.flGainHF);
		p_alEffectf(e, AL_EAXREVERB_GAINLF, r.flGainLF);
		p_alEffectf(e, AL_EAXREVERB_DECAY_TIME, fDecay);
		p_alEffectf(e, AL_EAXREVERB_DECAY_HFRATIO, r.flDecayHFRatio);
		p_alEffectf(e, AL_EAXREVERB_DECAY_LFRATIO, r.flDecayLFRatio);
		p_alEffectf(e, AL_EAXREVERB_REFLECTIONS_GAIN, r.flReflectionsGain);
		p_alEffectf(e, AL_EAXREVERB_REFLECTIONS_DELAY, r.flReflectionsDelay);
		p_alEffectfv(e, AL_EAXREVERB_REFLECTIONS_PAN, r.flReflectionsPan);
		p_alEffectf(e, AL_EAXREVERB_LATE_REVERB_GAIN, r.flLateReverbGain);
		p_alEffectf(e, AL_EAXREVERB_LATE_REVERB_DELAY, r.flLateReverbDelay);
		p_alEffectfv(e, AL_EAXREVERB_LATE_REVERB_PAN, r.flLateReverbPan);
		p_alEffectf(e, AL_EAXREVERB_ECHO_TIME, r.flEchoTime);
		p_alEffectf(e, AL_EAXREVERB_ECHO_DEPTH, r.flEchoDepth);
		p_alEffectf(e, AL_EAXREVERB_MODULATION_TIME, r.flModulationTime);
		p_alEffectf(e, AL_EAXREVERB_MODULATION_DEPTH, r.flModulationDepth);
		p_alEffectf(e, AL_EAXREVERB_AIR_ABSORPTION_GAINHF, r.flAirAbsorptionGainHF);
		p_alEffectf(e, AL_EAXREVERB_HFREFERENCE, r.flHFReference);
		p_alEffectf(e, AL_EAXREVERB_LFREFERENCE, r.flLFReference);
		p_alEffectf(e, AL_EAXREVERB_ROOM_ROLLOFF_FACTOR, r.flRoomRolloffFactor);
		p_alEffecti(e, AL_EAXREVERB_DECAY_HFLIMIT, r.iDecayHFLimit);
	}
	else
	{
		p_alEffectf(e, AL_REVERB_DENSITY, r.flDensity);
		p_alEffectf(e, AL_REVERB_DIFFUSION, r.flDiffusion);
		p_alEffectf(e, AL_REVERB_GAIN, r.flGain);
		p_alEffectf(e, AL_REVERB_GAINHF, r.flGainHF);
		p_alEffectf(e, AL_REVERB_DECAY_TIME, fDecay);
		p_alEffectf(e, AL_REVERB_DECAY_HFRATIO, r.flDecayHFRatio);
		p_alEffectf(e, AL_REVERB_REFLECTIONS_GAIN, r.flReflectionsGain);
		p_alEffectf(e, AL_REVERB_REFLECTIONS_DELAY, r.flReflectionsDelay);
		p_alEffectf(e, AL_REVERB_LATE_REVERB_GAIN, r.flLateReverbGain);
		p_alEffectf(e, AL_REVERB_LATE_REVERB_DELAY, r.flLateReverbDelay);
		p_alEffectf(e, AL_REVERB_AIR_ABSORPTION_GAINHF, r.flAirAbsorptionGainHF);
		p_alEffectf(e, AL_REVERB_ROOM_ROLLOFF_FACTOR, r.flRoomRolloffFactor);
		p_alEffecti(e, AL_REVERB_DECAY_HFLIMIT, r.iDecayHFLimit);
	}

	p_alAuxiliaryEffectSloti(g_Reverb.m_uiSlot, AL_EFFECTSLOT_EFFECT, (ALint)e);
	p_alAuxiliaryEffectSlotf(g_Reverb.m_uiSlot, AL_EFFECTSLOT_GAIN, fSlotGain);
	g_Reverb.m_bActive = true;
}

// LT1's reverb: the environment's preset with the engine's decay time
static void Reverb_Apply()
{
	if (!g_Reverb.m_bEfx)
		return;

	const int32 nEnvironment = (g_Reverb.m_nEnvironment >= 0 && g_Reverb.m_nEnvironment < 26) ? g_Reverb.m_nEnvironment : 0;
	// A room type plays at its preset's strength and decay, and the volume multiplies the strength
	const float fDecay = g_Reverb.m_bRoomType ? g_aEaxEnvironments[nEnvironment].flDecayTime :
		Reverb_Clamp(g_Reverb.m_fDecayTime, AL_EAXREVERB_MIN_DECAY_TIME, AL_EAXREVERB_MAX_DECAY_TIME);
	const float fGain = g_Reverb.m_bRoomType ? Reverb_Clamp(g_Reverb.m_fVolume, 0.0f, 2.0f) :
		Reverb_Clamp(g_Reverb.m_fVolume, 0.0f, 1.0f) / g_aEaxDefaultVolumes[nEnvironment];

	// A slot's gain stops at 1, so the rest goes to the effect's own
	EFXEAXREVERBPROPERTIES reverb = g_aEaxEnvironments[nEnvironment];
	if (fGain > 1.0f)
		reverb.flGain = Reverb_Clamp(reverb.flGain * fGain, 0.0f, AL_EAXREVERB_MAX_GAIN);
	Reverb_Load(reverb, fDecay, Reverb_Clamp(fGain, 0.0f, 1.0f));
}

// EAX levels are in hundredths of a decibel, and the lowest one means silence
static float Reverb_Gain(float fMillibels, float fMax)
{
	return fMillibels <= -10000.0f ? 0.0f : Reverb_Clamp(powf(10.0f, fMillibels / 2000.0f), 0.0f, fMax);
}

// EAX 2.0's listener, as the DirectSound driver sets it: the environment first for its defaults, then the given
// values. A value that isn't given keeps its last one.
static void Reverb_ApplyListener(const LTFILTERREVERB& f)
{
	const uint32 nSet = f.uiFilterParamFlags;
	EFXEAXREVERBPROPERTIES& r = g_Reverb.m_Listener;
	if ((nSet & SET_REVERB_ENVIRONMENT) && f.lEnvironment >= 0 && f.lEnvironment < 26)
		r = g_aEaxEnvironments[f.lEnvironment];
	if (nSet & SET_REVERB_ROOM)
		r.flGain = Reverb_Gain((float)f.lRoom, AL_EAXREVERB_MAX_GAIN);
	if (nSet & SET_REVERB_ROOMHF)
		r.flGainHF = Reverb_Gain((float)f.lRoomHF, AL_EAXREVERB_MAX_GAINHF);
	if (nSet & SET_REVERB_ROOMROLLOFFFACTOR)
		r.flRoomRolloffFactor = Reverb_Clamp(f.fRoomRolloffFactor, 0.0f, AL_EAXREVERB_MAX_ROOM_ROLLOFF_FACTOR);
	if (nSet & SET_REVERB_DECAYTIME)
		r.flDecayTime = Reverb_Clamp(f.fDecayTime, AL_EAXREVERB_MIN_DECAY_TIME, AL_EAXREVERB_MAX_DECAY_TIME);
	if (nSet & SET_REVERB_DECAYHFRATIO)
		r.flDecayHFRatio = Reverb_Clamp(f.fDecayHFRatio, AL_EAXREVERB_MIN_DECAY_HFRATIO, AL_EAXREVERB_MAX_DECAY_HFRATIO);
	if (nSet & SET_REVERB_REFLECTIONS)
		r.flReflectionsGain = Reverb_Gain((float)f.lReflections, AL_EAXREVERB_MAX_REFLECTIONS_GAIN);
	if (nSet & SET_REVERB_REFLECTIONSDELAY)
		r.flReflectionsDelay = Reverb_Clamp(f.fReflectionsDelay, 0.0f, AL_EAXREVERB_MAX_REFLECTIONS_DELAY);
	if (nSet & SET_REVERB_REVERB)
		r.flLateReverbGain = Reverb_Gain((float)f.lReverb, AL_EAXREVERB_MAX_LATE_REVERB_GAIN);
	if (nSet & SET_REVERB_REVERBDELAY)
		r.flLateReverbDelay = Reverb_Clamp(f.fReverbDelay, 0.0f, AL_EAXREVERB_MAX_LATE_REVERB_DELAY);
	if (nSet & SET_REVERB_DIFFUSION)
		r.flDiffusion = Reverb_Clamp(f.fDiffusion, 0.0f, AL_EAXREVERB_MAX_DIFFUSION);
	// EFX has a density in place of the size, converted as OpenAL Soft's own EAX does
	if (nSet & SET_REVERB_SIZE)
		r.flDensity = Reverb_Clamp(f.fSize * f.fSize * f.fSize / 16.0f, 0.0f, AL_EAXREVERB_MAX_DENSITY);
	if (nSet & SET_REVERB_AIRABSORPTIONHF)
		r.flAirAbsorptionGainHF = Reverb_Clamp(Reverb_Gain(f.fAirAbsorptionHF, 1.0f),
			AL_EAXREVERB_MIN_AIR_ABSORPTION_GAINHF, AL_EAXREVERB_MAX_AIR_ABSORPTION_GAINHF);

	Reverb_Load(r, r.flDecayTime, 1.0f);
}

// EAX 2.0's "Direct": the level of a 3D sound's dry part, which EFX can't raise
static void Reverb_SetDirect(int nMillibels)
{
	g_Reverb.m_bDirect = g_Reverb.m_uiDirectFilter != 0 && nMillibels < 0;
	if (g_Reverb.m_bDirect)
		p_alFilterf(g_Reverb.m_uiDirectFilter, AL_LOWPASS_GAIN, Reverb_Gain((float)nMillibels, 1.0f));
}

// Point a source's first send at the reverb, or at nothing
static void Reverb_SetSend(ALuint uiSource, bool bSend)
{
	if (!g_Reverb.m_bEfx || uiSource == 0)
		return;
	alSourcei(uiSource, AL_DIRECT_FILTER,
		(bSend && g_Reverb.m_bDirect) ? (ALint)g_Reverb.m_uiDirectFilter : (ALint)AL_FILTER_NULL);
	alSource3i(uiSource, AL_AUXILIARY_SEND_FILTER,
		(bSend && g_Reverb.m_bActive) ? (ALint)g_Reverb.m_uiSlot : (ALint)AL_EFFECTSLOT_NULL, 0, (ALint)AL_FILTER_NULL);
}

// ---------------------------------------------------------------------------
// The output device and the window's focus
//
// Windows moves a DirectSound game to a new default output by itself, but OpenAL Soft stays on the one it opened.
// It reports a changed default through ALC_SOFT_system_events and a lost output through ALC_CONNECTED, and
// ALC_SOFT_reopen_device then moves the device with its sources, buffers and effects.
//
// DirectSound also silences a game whose window isn't in front. The listener's gain does that here, so sounds
// keep their time meanwhile. SoundInBackground 1 keeps them audible.
// ---------------------------------------------------------------------------
extern int32 g_nSoundInBackground;

#ifdef _WIN32
// In openal_acm.cpp, where windows.h is
bool openal_WindowInFront();
bool openal_RuntimeLoads();
#endif

namespace
{
	// Spelled out because older OpenAL headers lack them
	const ALCenum OUTPUT_PLAYBACK_DEVICE = 0x19D4;
	const ALCenum OUTPUT_DEFAULT_CHANGED = 0x19D6;
	const ALCenum OUTPUT_CONNECTED = 0x313;
	const ALCenum OUTPUT_MODE = 0x19AC;			// ALC_SOFT_output_mode
	const ALCint OUTPUT_STEREO_BASIC = 0x19AE;
	const ALenum OUTPUT_STOP_SOURCES_ON_DISCONNECT = 0x19AB;
	typedef void (ALC_APIENTRY *OutputEventFn)(ALCenum, ALCenum, ALCdevice*, ALCsizei, const ALCchar*, void*);
	typedef ALCboolean (ALC_APIENTRY *OutputEventControlFn)(ALCsizei, const ALCenum*, ALCboolean);
	typedef void (ALC_APIENTRY *OutputEventCallbackFn)(OutputEventFn, void*);
	typedef ALCboolean (ALC_APIENTRY *OutputReopenFn)(ALCdevice*, const ALCchar*, const ALCint*);

	const uint32 OUTPUT_SETTLE_MS = 100;	// one change can raise several events
	const uint32 OUTPUT_CHECK_MS = 500;		// between looks at ALC_CONNECTED
	const uint32 OUTPUT_RETRY_MS = 1000;	// between tries to reopen
	const int OUTPUT_MAX_TRIES = 5;			// while the old output still plays

	struct OutputState
	{
		OutputReopenFn			m_pReopen;
		OutputEventCallbackFn	m_pEventCallback;
		bool					m_bCanAskConnected;
		bool					m_bAudible;
		bool					m_bPlainStereo;	// two speakers, no headphone or surround mix
		bool					m_bReopen;		// waiting to move
		int						m_nTries;
		uint32					m_dwNext;		// when to look or try again
	};
	OutputState g_Output;

	// Set on OpenAL Soft's own thread, which must not call back into ALC
	std::atomic<bool> g_bDefaultOutputChanged(false);

	void ALC_APIENTRY Output_OnEvent(ALCenum eEvent, ALCenum eDevice, ALCdevice*, ALCsizei, const ALCchar*, void*)
	{
		if (eEvent == OUTPUT_DEFAULT_CHANGED && eDevice == OUTPUT_PLAYBACK_DEVICE)
			g_bDefaultOutputChanged = true;
	}
}

static const char* Output_Name(ALCdevice* pDevice)
{
	const ALCchar* pName = alcGetString(pDevice, ALC_ALL_DEVICES_SPECIFIER);
	if (!pName)
		pName = alcGetString(pDevice, ALC_DEVICE_SPECIFIER);
	return pName ? pName : "unnamed";
}

static bool Output_IsConnected(ALCdevice* pDevice)
{
	ALCint nConnected = ALC_TRUE;
	if (g_Output.m_bCanAskConnected)
		alcGetIntegerv(pDevice, OUTPUT_CONNECTED, 1, &nConnected);
	return nConnected != ALC_FALSE;
}

// SpeakerGain only holds for this kind of output
static bool Output_IsPlainStereo(ALCdevice* pDevice)
{
	ALCint nMode = OUTPUT_STEREO_BASIC;
	if (alcIsExtensionPresent(pDevice, "ALC_SOFT_output_mode"))
		alcGetIntegerv(pDevice, OUTPUT_MODE, 1, &nMode);
	return nMode == OUTPUT_STEREO_BASIC;
}

static void Output_Init(ALCdevice* pDevice)
{
	memset(&g_Output, 0, sizeof(g_Output));
	g_Output.m_bAudible = true;
	g_Output.m_bPlainStereo = Output_IsPlainStereo(pDevice);
	g_Output.m_bCanAskConnected = alcIsExtensionPresent(pDevice, "ALC_EXT_disconnect") != ALC_FALSE;
	if (alcIsExtensionPresent(pDevice, "ALC_SOFT_reopen_device"))
		g_Output.m_pReopen = (OutputReopenFn)alcGetProcAddress(pDevice, "alcReopenDeviceSOFT");

	// Sources stopped by a lost output wouldn't come back with the next one
	if (alIsExtensionPresent("AL_SOFTX_hold_on_disconnect") || alIsExtensionPresent("AL_SOFT_hold_on_disconnect"))
		alDisable(OUTPUT_STOP_SOURCES_ON_DISCONNECT);

	if (g_Output.m_pReopen && alcIsExtensionPresent(NULL, "ALC_SOFT_system_events"))
	{
		OutputEventControlFn pControl = (OutputEventControlFn)alcGetProcAddress(NULL, "alcEventControlSOFT");
		g_Output.m_pEventCallback = (OutputEventCallbackFn)alcGetProcAddress(NULL, "alcEventCallbackSOFT");
		if (pControl && g_Output.m_pEventCallback)
		{
			g_bDefaultOutputChanged = false;
			g_Output.m_pEventCallback(Output_OnEvent, NULL);
			pControl(1, &OUTPUT_DEFAULT_CHANGED, ALC_TRUE);
		}
	}
}

static void Output_Term()
{
	if (g_Output.m_pEventCallback)
		g_Output.m_pEventCallback(NULL, NULL);
	memset(&g_Output, 0, sizeof(g_Output));
}

// Every frame, from the engine's thread
static void Output_Update(ALCdevice* pDevice)
{
#ifdef _WIN32
	const bool bInFront = openal_WindowInFront();
#else
	const bool bInFront = SDL_GetKeyboardFocus() != NULL;
#endif
	const bool bAudible = g_nSoundInBackground || bInFront;
	if (bAudible != g_Output.m_bAudible)
	{
		alListenerf(AL_GAIN, bAudible ? 1.0f : 0.0f);
		g_Output.m_bAudible = bAudible;
	}

	if (!g_Output.m_pReopen)
		return;

	const uint32 dwNow = SDL_GetTicks();
	if (g_bDefaultOutputChanged.exchange(false))
	{
		g_Output.m_bReopen = true;
		g_Output.m_nTries = 0;
		g_Output.m_dwNext = dwNow + OUTPUT_SETTLE_MS;
	}
	if ((int32)(dwNow - g_Output.m_dwNext) < 0)
		return;

	const bool bConnected = Output_IsConnected(pDevice);
	if (!g_Output.m_bReopen)
	{
		g_Output.m_dwNext = dwNow + OUTPUT_CHECK_MS;
		if (bConnected)
			return;
		g_Output.m_bReopen = true;
		g_Output.m_nTries = 0;
	}

	if (g_Output.m_pReopen(pDevice, NULL, NULL))
	{
		g_Output.m_bReopen = false;
		g_Output.m_bPlainStereo = Output_IsPlainStereo(pDevice);
		g_Output.m_dwNext = SDL_GetTicks() + OUTPUT_CHECK_MS;
		dsi_PrintToConsole("OpenAL: output is now '%s' (%u ms)", Output_Name(pDevice), (unsigned)(SDL_GetTicks() - dwNow));
		return;
	}
	alcGetError(pDevice);

	// With no output left, keep trying. With the old one still playing, stay on it after a few tries.
	if (++g_Output.m_nTries == 1)
		dsi_PrintToConsole("OpenAL: the output changed and the new one did not open; trying again");
	if (bConnected && g_Output.m_nTries >= OUTPUT_MAX_TRIES)
		g_Output.m_bReopen = false;
	g_Output.m_dwNext = SDL_GetTicks() + OUTPUT_RETRY_MS;
}

class COpenALSoundSys;
struct COALSource
{
	COALSource()
	{
		alGetError();
		alGenSources(1, &m_hSrc);
		auto error = alGetError();
		if (error != AL_NO_ERROR)
			throw error;
	}
	~COALSource()
	{
		alDeleteSources(1, &m_hSrc);
	}

	void setBuffer(ALint openal_buffer)
	{
		alSourcei(m_hSrc, AL_BUFFER, openal_buffer);
	}
	void setPlayOffset(ALint offset)
	{
		alSourcei(m_hSrc, AL_BYTE_OFFSET, offset);
	}
	void setWorldPosition(const LTVector3f &pos)
	{
		alSource3f(m_hSrc, AL_POSITION, pos.x, pos.y, pos.z);
	}
private:
	ALuint m_hSrc;
};

//! CSample

class CSample
{
public:
	CSample( );
	virtual ~CSample( );
	void Reset( );
	bool Init( int& hResult, void* pDS, uint32 uiNumSamples,
		bool b3DBuffer, WAVEFORMATEX* pWaveFormat = NULL, LTSOUNDFILTERDATA* pFilterData = NULL );
	void Term( );
	void Restore( );
	bool Fill( );
	bool UsesLoopingBlock() { return m_bLoopBlock; }

//	===========================================================================
//	Incorporation of DSMStrm* required functionality
public:
	bool IsPlaying( );
	virtual void SetLooping( COpenALSoundSys* pSoundSys, bool bLoop );
	bool IsLooping( ) { return m_bLooping; }

	bool GetCurrentPosition( unsigned int* pdwPlayPos, unsigned int* pdwWritePos );
	virtual bool SetCurrentPosition( unsigned int dwStartOffset );
	bool Play( );
	bool Stop( bool bReset = true );
	bool Lock( unsigned int dwStartOffset, unsigned int dwLockAmount, void** ppChunk1, unsigned int* pdwChunkSize1,
		void** ppChunk2, unsigned int* pdwChunkSize2, unsigned int dwFlags );
	void Unlock( void* pChunk1, unsigned int dwChunkSize1, void* pChunk2, unsigned int dwChunkSize2 );
	void DisplayError();

	// Loop points are byte offsets in the file's data chunk, which isn't the PCM's length for a compressed sound
	void SetLoopBlock( S32 nStart, S32 nEnd, bool bEnable );
	void SetPan( S32 nPan );
	void SetPitch( float fPitch );
	void ApplyOutput( );
	void ApplyGain( );

private:
	void ApplyLoopPoints( );
	uint32 FrameSize( ) const
	{ return ( uint32 )m_waveFormat.nChannels * m_waveFormat.wBitsPerSample / 8; }


public:
	unsigned int m_dwPlayFlags;
//	===========================================================================

public:
	WAVEFORMATEX			m_waveFormat;
	ALenum					error;
	ALuint					source;
	ALuint					buffer;
	char*					m_pSoundData;
	uint32					m_uiSoundDataLen;
	uintptr_t						m_userData[ MAX_USER_DATA_INDEX + 1 ];
	bool					m_bAllocatedSoundData;
	S32						m_nLoopStart;
	S32						m_nLoopEnd;
	bool					m_bLoopBlock;
	int32					m_nLastPlayPos;
	bool					m_bLooping;
	float					m_fVolume;
	bool					m_bReverbSend;	// Send to the EAX reverb (Reverb_SetSend)
	bool					m_bFilled;		// The buffer holds the sound's data
	uint32					m_uiFileDataLen;	// The data chunk's length in the file, or 0 if it's the PCM's

	// Where and how a source plays, in OpenAL's frame. The engine places a sound before it starts it, but a source
	// only exists from Play() on, so these are kept here and applied to every new source.
	bool					m_b3D;
	float					m_vPos[3];
	float					m_vVel[3];
	float					m_fPanGain;		// Makes up what a mono source's place costs it
	float					m_fPitch;

	static 	LTLink			m_lstSampleLoopHead;
};

LTLink CSample::m_lstSampleLoopHead;

CSample::CSample( )
{
	memset( &m_userData, 0, sizeof( m_userData ));
	m_bLoopBlock = false;
	Reset( );
}

CSample::~CSample( )
{
	Term( );
}

void CSample::Reset( )
{
	m_pSoundData = NULL;
	m_uiSoundDataLen = 0;
	m_bAllocatedSoundData = false;
	m_dwPlayFlags = 0;
	m_nLastPlayPos = 0;
	m_bLooping = false;
	source = 0;
	buffer = 0;
	error = 0;
	m_fVolume = 0.0f;
	m_bReverbSend = false;
	m_bFilled = false;
	m_uiFileDataLen = 0;
	m_nLoopStart = 0;
	m_nLoopEnd = -1;
	m_bLoopBlock = false;
	m_b3D = false;
	m_vPos[0] = m_vPos[1] = m_vPos[2] = 0.0f;
	m_vVel[0] = m_vVel[1] = m_vVel[2] = 0.0f;
	m_fPitch = 1.0f;
	SetPan( 64 );
	alGetError();
}

void CSample::SetLoopBlock( S32 nStart, S32 nEnd, bool bEnable )
{
	m_nLoopStart = nStart;
	m_nLoopEnd = nEnd;
	m_bLoopBlock = bEnable;
}

// Give the buffer its loop points, in sample frames. OpenAL only takes them while no source holds the buffer.
void CSample::ApplyLoopPoints( )
{
	const uint32 uiFrame = FrameSize( );
	if( buffer == 0 || uiFrame == 0 || !alIsExtensionPresent( "AL_SOFT_loop_points" ))
		return;

	const ALint nFrames = ( ALint )( m_uiSoundDataLen / uiFrame );
	ALint aPoints[2] = { 0, nFrames };
	if( m_bLoopBlock && m_nLoopEnd > m_nLoopStart && m_nLoopStart >= 0 )
	{
		const double fScale = m_uiFileDataLen ? ( double )m_uiSoundDataLen / m_uiFileDataLen : 1.0;
		aPoints[0] = ( ALint )( m_nLoopStart * fScale / uiFrame );
		aPoints[1] = ( ALint )( m_nLoopEnd * fScale / uiFrame );
		if( aPoints[1] > nFrames )
			aPoints[1] = nFrames;
		if( aPoints[0] >= aPoints[1] )
		{
			aPoints[0] = 0;
			aPoints[1] = nFrames;
		}
	}
	if( aPoints[1] > aPoints[0] )
		alBufferiv( buffer, AL_LOOP_POINTS_SOFT, aPoints );
}

// The DirectSound driver's pan law (ConvertLinPanToLogPan): the far channel is turned down by up to 33 dB and the
// near one stays at full volume
static float PanToDecibels( S32 nPan )
{
	const float fFromCenter = fabsf(( float )nPan - 64.0f );
	if( fFromCenter <= 1.0f )
		return 0.0f;
	const float t = powf(( 1.0f - 1.0f / fFromCenter ) * ( 64.0f / 63.0f ), 6.0f * sqrtf( 64.0f ));
	return t * 10000.0f / 3.0f / 100.0f;
}

// The listener's last values, in engine coordinates, for the Get3D* calls. The sound manager compares against them
// before every Set3D*, and a local sound on a 3D channel is placed from the listener's orientation.
static LTVector g_vListenerPos(0.0f, 0.0f, 0.0f);
static LTVector g_vListenerVel(0.0f, 0.0f, 0.0f);
static LTVector g_vListenerFace(0.0f, 0.0f, 1.0f);
static LTVector g_vListenerUp(0.0f, 1.0f, 0.0f);

// Every 3D sample, because SpeakerGain changes when the listener turns
static std::vector<CSample*> g_3DSamples;

extern int32 g_bLT1Reverb;

// The nearer channel's gain for a mono 3D source on a stereo output of OpenAL Soft: 0.6 ahead, 1 at the side,
// 0.4 behind, 0.5 above or below. tests/OpenALDriver checks it.
static float SpeakerGain( const float* pPos )
{
	const float fFront = 0.0956627f, fSide = 0.5f, fHalfPi = 1.5707963f;
	const LTVector vDir( -pPos[0] - g_vListenerPos.x, pPos[1] - g_vListenerPos.y, pPos[2] - g_vListenerPos.z );
	const float fAhead = vDir.Dot( g_vListenerFace ), fAbove = vDir.Dot( g_vListenerUp );
	const float fDistSqr = vDir.MagSqr( );
	if( fDistSqr < 0.0001f )
		return 0.5f + fFront;

	const float fAside = sqrtf( LTMAX( fDistSqr - fAhead * fAhead - fAbove * fAbove, 0.0f ));
	const float fLevel = sqrtf(( fAhead * fAhead + fAside * fAside ) / fDistSqr );
	float fAngle = atan2f( fAside, fAhead );
	if( fAngle < fHalfPi )
		fAngle = LTMIN( fAngle * 1.5f, fHalfPi );
	return 0.5f + fLevel * ( fFront * cosf( fAngle ) + fSide * sinf( fAngle ));
}

// OpenAL has no pan, only a place. On a stereo output OpenAL Soft plays a mono source at azimuth a with the gains
//     0.5 + 0.09566 cos(1.5a) +/- 0.5 sin(1.5a)
// This solves for the azimuth whose gains differ by the pan's decibels, and makes up the near one to full volume.
// A stereo sound isn't panned, because OpenAL can't turn one of its channels down.
void CSample::SetPan( S32 nPan )
{
	if( m_b3D )
		return;

	const float fFront = 0.0956627f, fSide = 0.5f;
	const float fRatio = powf( 10.0f, -PanToDecibels( nPan ) / 20.0f );
	const float a = fSide * ( 1.0f + fRatio ), b = fFront * ( 1.0f - fRatio ), c = 0.5f * ( 1.0f - fRatio );
	const float fAngle = asinf( c / sqrtf( a * a + b * b )) + atan2f( b, a );
	const float fNear = 0.5f + fFront * cosf( fAngle ) + fSide * sinf( fAngle );
	const float fAzimuth = fAngle / 1.5f;

	m_vPos[0] = ( nPan < 64 ) ? -sinf( fAzimuth ) : sinf( fAzimuth );
	m_vPos[1] = 0.0f;
	m_vPos[2] = -cosf( fAzimuth );
	m_fPanGain = 1.0f / fNear;
	ApplyOutput( );
}

void CSample::SetPitch( float fPitch )
{
	m_fPitch = ( fPitch > 0.0f ) ? fPitch : 1.0f;
	if( source != 0 )
		alSourcef( source, AL_PITCH, m_fPitch );
}

// Place the source and set its volume. The engine sends the falloff as volume, so OpenAL's own is off.
void CSample::ApplyOutput( )
{
	if( source == 0 )
		return;

	alSourcei( source, AL_SOURCE_RELATIVE, m_b3D ? AL_FALSE : AL_TRUE );
	alSourcef( source, AL_ROLLOFF_FACTOR, 0.0f );
	alSource3f( source, AL_POSITION, m_vPos[0], m_vPos[1], m_vPos[2] );
	alSource3f( source, AL_VELOCITY, m_vVel[0], m_vVel[1], m_vVel[2] );
	ApplyGain( );
}

// A mono source loses volume to its place, which is made up here for 2D sounds. 3D sounds only get it under
// LT1Reverb, because Shogo and Blood 2 use 3D channels for the reverb alone and it shouldn't make their guns quieter.
// Other games' 3D sounds are quieter than 2D ones on DirectSound too.
void CSample::ApplyGain( )
{
	if( source == 0 )
		return;

	float fMakeUp = 1.0f;
	if( m_waveFormat.nChannels == 1 )
	{
		if( !m_b3D )
			fMakeUp = m_fPanGain;
		else if( g_bLT1Reverb && g_Output.m_bPlainStereo )
			fMakeUp = 1.0f / SpeakerGain( m_vPos );
	}
	alSourcef( source, AL_MAX_GAIN, fMakeUp );
	alSourcef( source, AL_GAIN, m_fVolume * fMakeUp );
}

// The listener moved or turned, so every 3D sound's place against it changed
static void ListenerMoved( )
{
	if( !g_bLT1Reverb )
		return;
	for( CSample* pSample : g_3DSamples )
		pSample->ApplyGain( );
}

void CSample::DisplayError()
{
	switch (error) {
	case AL_NO_ERROR: break;
	case AL_INVALID_NAME:
		std::cout << "OpenAL invalid name\n";
		break;
	case AL_INVALID_ENUM:
		std::cout << "OpenAL invalid Enum\n";
		break;
	case AL_INVALID_VALUE:
		std::cout << "OpenAL invalid Value\n";
		break;
	case AL_INVALID_OPERATION:
		std::cout << "OpenAL invalid Operation\n";
		break;
	case AL_OUT_OF_MEMORY:
		std::cout << "OpenAL Out of Memory\n";
		break;
	}
}

void CSample::Term( )
{
	// A sample that never played has no source, and deleting 0 is an OpenAL error
	if (source != 0)
	alDeleteSources(1, &source);
	alDeleteBuffers(1, &buffer);

	if( m_bAllocatedSoundData && m_pSoundData != NULL )
		delete[] m_pSoundData;

	Reset();
}

bool CSample::Init( int& hResult, void* pDS, uint32 uiNumSamples,
		bool b3DBuffer, WAVEFORMATEX* pWaveFormat, LTSOUNDFILTERDATA* pFilterData )
{
	bool bUseFilter;

	Term( );
	m_fVolume = 0.0f;

	if( pWaveFormat == NULL )
	{
		m_waveFormat.nBlockAlign = ( m_waveFormat.nChannels * m_waveFormat.wBitsPerSample ) >> 3;
		m_waveFormat.nAvgBytesPerSec = m_waveFormat.nSamplesPerSec * m_waveFormat.nBlockAlign;
	}
	else
	{
		memcpy( &m_waveFormat, pWaveFormat, sizeof( WAVEFORMATEX ) );
	}

	if (buffer == 0)
	{
		alGenBuffers(1, &buffer);
		if (error != AL_NO_ERROR) {
			std::cout << "genBuffers ";
			DisplayError();
			Term();
			return false;
		}
	}

	return true;
}

bool CSample::IsPlaying( )
{
	int status;
	if( source == 0 )
		return false;

	alGetSourcei(source, AL_SOURCE_STATE, &status);
	if (status == AL_PLAYING)
	{
		return true;
	}
	return false;
}

void CSample::SetLooping( COpenALSoundSys* pSoundSys, bool bLoop )
{
	// With no source yet, Play() applies m_bLooping. A playing source changes in place and keeps its position.
	m_bLooping = bLoop;
	if (source != 0)
	alSourcei(source, AL_LOOPING, m_bLooping ? AL_TRUE : AL_FALSE);
}

bool CSample::GetCurrentPosition( unsigned int* pdwPlayPos, unsigned int* pdwWritePos )
{
	if( source == 0 )
		return false;

	PRINTSTUB;
	return true;
}

bool CSample::SetCurrentPosition( unsigned int dwStartOffset )
{
	// Set the last play pos to zero, because doing this on a playing sound
	// seems to not really set it to exactly dwStartOffset anyway.
	// It is kept with no source yet, because Play() creates the source and starts it here.
	m_nLastPlayPos = dwStartOffset;

	if( source != 0 )
		alSourcei(source, AL_BYTE_OFFSET, dwStartOffset);

	return true;
}

bool CSample::Play( )
{
	if( buffer == 0 )
		return false;

	if (source == 0)
	{
		alGetError(); // clear errors, prior to create a new source
		alGenSources(1, &source);
		error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cout << "CSample::Play genSources: ";
			DisplayError();
			return false;
		}
	}

	alSourcei(source, AL_BUFFER, 0);
	if (m_bLooping)
		ApplyLoopPoints();
	alSourcei(source, AL_BUFFER, buffer);
	alSourcei(source, AL_BYTE_OFFSET, m_nLastPlayPos);
	alSourcei(source, AL_LOOPING, m_bLooping ? AL_TRUE : AL_FALSE);
	alSourcef(source, AL_PITCH, m_fPitch);
	ApplyOutput();
	Reverb_SetSend(source, m_bReverbSend);
	alSourcePlay(source);
	error = alGetError();
	if (error != AL_NO_ERROR){
		std::cout << "CSample::Play: ";
		DisplayError();
	}
	return true;
}

bool CSample::Stop( bool bReset )
{
	if( source == 0 )
		return false;

	alSourceStop(source);

	alGetSourcei(source, AL_BYTE_OFFSET, &m_nLastPlayPos);
	if( bReset )
	{
		m_nLastPlayPos = 0;

	}
	if (! m_bLooping )
	{
		alDeleteSources(1, &source);
		source = 0;
	}
	return true;
}

void CSample::Restore( )
{
	// An OpenAL buffer never loses its data, and OpenAL refuses new data while a source holds the buffer
	if( buffer == 0 || m_bFilled )
		return;

	Fill( );
}

bool CSample::Fill( )
{
	ALenum fmt;
	if( m_pSoundData == NULL)
	{
		printf("Error in Fill - data is null!\n");
		return false;
	}
	if( m_uiSoundDataLen == 0)
	{
		printf("Error in Fill - m_uiSoundDataLen is zero!\n");
		return false;
	}
	if(buffer == 0 )
	{
		printf("Error in Fill - buffer is zero!\n");
		return false;
	}

	// Make sure we're stopped.  Shouldn't get here, since buffer's are stopped
	// when the sound ends.
	if( IsPlaying( ))
	{
		error = alGetError();
		DisplayError();
		if (error != AL_NO_ERROR)
			ASSERT( !"CSample::Fill:  Buffer should have been stopped before reaching fill." );
	}

	if (m_waveFormat.nChannels != 1 && m_waveFormat.nChannels != 2)
	{
		ASSERT(!"CSample::Fill: Invalid number of channels.");
	}

	switch (m_waveFormat.wBitsPerSample)
	{
	case 8:
		fmt = m_waveFormat.nChannels == 2 ? AL_FORMAT_STEREO8 : AL_FORMAT_MONO8;
		break;
	case 16:
		fmt = m_waveFormat.nChannels == 2 ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16;
		break;
	default:
		printf("Error in %s:%i: bps is invalid, got %i!\n", __FILE__, __LINE__, m_waveFormat.wBitsPerSample);
		return false;
	}

	alBufferData(buffer, fmt, m_pSoundData, m_uiSoundDataLen, m_waveFormat.nSamplesPerSec);
	m_bFilled = true;

	return true;
}

//! I3DObject

class I3DObject
{
public:
	I3DObject( );
	virtual ~I3DObject( );
	void Reset( );
	bool Init( );
	void Term( );
	virtual void SetPosition( LTVector& pos );
	virtual void SetVelocity( LTVector& vel );
	virtual void SetOrientation( LTVector& up, LTVector& face );

public:
	LTVector	m_position;
	LTVector	m_velocity;
	LTVector	m_up;
	LTVector	m_face;
	uintptr_t			m_userData[ MAX_USER_DATA_INDEX + 1 ];
};

I3DObject::I3DObject( )
{
	Reset( );
	memset( &m_userData, 0, sizeof( m_userData ));
}

I3DObject::~I3DObject( )
{
	Term( );
}

void I3DObject::Reset( )
{
	m_position = LTVector( 0.0f, 0.0f, 0.0f );
	m_velocity = LTVector( 0.0f, 0.0f, 0.0f );
	m_up = LTVector( 0.0f, 0.0f, 0.0f );
	m_face = LTVector( 0.0f, 0.0f, 0.0f );
//	for( S32 i = 0; i < MAX_USER_DATA_INDEX + 1; m_userData[ i++ ] = 0 );
}

bool I3DObject::Init( )
{
	Term( );
	return true;
}

void I3DObject::Term( )
{
	Reset( );
}

void I3DObject::SetPosition( LTVector& pos )
{
	m_position = pos;
}

void I3DObject::SetVelocity( LTVector& vel )
{
	m_velocity = vel;
}

void I3DObject::SetOrientation( LTVector& up, LTVector& face )
{
	m_up = up;
	m_face = face;
}

//! C3DSample

class C3DSample : public I3DObject
{
public:
	C3DSample( );
	virtual ~C3DSample( );
	void Reset( );
	bool Init( int& hResult, void* pDS, uint32 uiNumSamples, WAVEFORMATEX* pWaveFormat, LTSOUNDFILTERDATA* pFilterData );

	void Term( );
	virtual void SetPosition( LTVector& pos );
	virtual void SetVelocity( LTVector& vel );
	virtual void SetOrientation( LTVector& up, LTVector& face );
	virtual void SetRadiusData( float& fInnerRadius, float& fOuterRadius );
	virtual void GetRadiusData( float* fInnerRadius, float* fInnerRadiusSquared );
	virtual void SetDSMinDist( float& fDSMinDist ) { m_DSMinDist = fDSMinDist; }
	virtual void GetDSMinDist( float* fDSMinDist ) { *fDSMinDist = m_DSMinDist; }
public:
	float					m_innerRadius;
	float					m_outerRadius;
	float					m_innerRadiusSquared;
	float					m_DSMinDist;
	U32						m_status;
	CSample					m_sample;
};

C3DSample::C3DSample( )
{
	Reset( );
}

C3DSample::~C3DSample( )
{
	Term( );
}

void C3DSample::Reset( )
{
	I3DObject::Reset( );
	m_sample.Reset( );
	m_status = LS_DONE;
}

bool C3DSample::Init( int& hResult, void* pDS, uint32 uiNumSamples, WAVEFORMATEX* pWaveFormat, LTSOUNDFILTERDATA* pFilterData )
{
	Term( );

	if( !I3DObject::Init( ) )
	{
		return false;
	}

	if( !m_sample.Init( hResult, pDS, uiNumSamples, true, pWaveFormat, pFilterData ))
		return false;

	// A 3D sample reverberates until the engine sets its mix to 0, as an EAX buffer did
	m_sample.m_bReverbSend = true;
	m_sample.m_b3D = true;
	m_sample.m_vPos[0] = m_sample.m_vPos[1] = m_sample.m_vPos[2] = 0.0f;
	g_3DSamples.push_back( &m_sample );
	return true;
}

void C3DSample::Term( )
{
	g_3DSamples.erase( std::remove( g_3DSamples.begin( ), g_3DSamples.end( ), &m_sample ), g_3DSamples.end( ));
	m_sample.Term( );
	I3DObject::Term( );

	Reset( );
}

// OpenAL's x axis runs the other way from the engine's, so x is negated here and for the listener
void C3DSample::SetPosition( LTVector& pos )
{
	I3DObject::SetPosition(	pos );
	m_sample.m_vPos[0] = -pos.x;
	m_sample.m_vPos[1] = pos.y;
	m_sample.m_vPos[2] = pos.z;
	m_sample.ApplyOutput( );
}

// A velocity in meters per second with x negated, as OpenAL takes it. The engine gets it from two frames' places,
// so a camera cut or a teleport reads as faster than sound and counts as no motion.
static LTVector Doppler_Velocity( const LTVector& vel )
{
	const float fSpeedOfSound = 343.3f;		// AL_SPEED_OF_SOUND's default
	if( vel.MagSqr() >= fSpeedOfSound * fSpeedOfSound )
		return LTVector( 0.0f, 0.0f, 0.0f );
	return LTVector( -vel.x, vel.y, vel.z );
}

void C3DSample::SetVelocity( LTVector& vel )
{
	I3DObject::SetVelocity( vel );
	const LTVector v = Doppler_Velocity( vel );
	m_sample.m_vVel[0] = v.x;
	m_sample.m_vVel[1] = v.y;
	m_sample.m_vVel[2] = v.z;
	m_sample.ApplyOutput( );
}

void C3DSample::SetOrientation( LTVector& up, LTVector& face )
{
	I3DObject::SetOrientation( up, face );
	PRINTSTUB;
}

void C3DSample::SetRadiusData( float& fInnerRadius, float& fOuterRadius )
{
	m_innerRadius = fInnerRadius;
	m_outerRadius = fOuterRadius;
	m_innerRadiusSquared = fInnerRadius * fInnerRadius;
}

void C3DSample::GetRadiusData( float* fInnerRadius, float* fInnerRadiusSquared )
{
	*fInnerRadius = m_innerRadius;
	*fInnerRadiusSquared = m_innerRadiusSquared;
}

#define STR_BUFFER_SIZE			8192

class WaveFile
{
public:
    WaveFile (void);
    ~WaveFile (void);
	void Clear(void);
    bool Open (char* pszFilename, uint32 nFilePos);
	void Close(void);
    bool Cue (void);
	bool IsMP3() { return m_bMP3Compressed; }
    unsigned int Read (unsigned char * pbDest, unsigned int cbSize);
	unsigned int ReadCompressed( unsigned char* pbDest, unsigned int cbSize, unsigned char* pCompressedBuffer, unsigned char* pbDecompressedBuffer );
    unsigned int GetAvgDataRate (void) { return (m_nAvgDataRate); }
    unsigned int GetDataSize (void) { return (m_nDataSize); }
    unsigned int GetNumBytesRead (void) { return (m_nBytesRead); }
	unsigned int GetNumBytesCopied( ) { return m_nBytesCopied; }
	unsigned int GetMaxBytesRead( ) { return m_nMaxBytesRead; }
	unsigned int GetMaxBytesCopied( ) { return m_nMaxBytesCopied; }
    unsigned int GetDuration (void) { return (m_nDuration); }
    unsigned char GetSilenceData (void);
	void SetBytesPerSample( unsigned int nBytesPerSample ) { m_nBytesPerSample = nBytesPerSample; }

	unsigned int SeekFromStart( uint32 nBytes );
	unsigned int SeekFromStartCompressed( uint32 nBytes );

	// Integration functions
	bool IsActive()	{ return (m_hStream) ? true : false;  }
	void SetStream(LHSTREAM hStream) { m_hStream = hStream; }
	LHSTREAM GetStream() { return m_hStream;  }

	// decompression related functions
	void SetSrcBufferSize( unsigned long ulSrcBufferSize ) { m_ulSrcBufferSize = ulSrcBufferSize; }

    WAVEFORMATEX m_wfmt;

protected:
	uint32 m_nFilePos;			// Offset from the beginning of the file where the wav is.
	unsigned int m_nDuration;           // duration of sound in msec
	unsigned int m_nBlockAlign;         // wave data block alignment spec
	unsigned int m_nAvgDataRate;        // average wave data rate
	unsigned int m_nDataSize;           // size of data chunk
	unsigned int m_nBytesRead;			// Number of uncompressed bytes read.
	unsigned int m_nMaxBytesRead;		// Maximum number of bytes read, regardless of looping back.
	unsigned int m_nBytesCopied;		// Number of uncompressed bytes copied.
	unsigned int m_nMaxBytesCopied;		// Maximum number of bytes copied, regardless of looping back.
	unsigned int m_nBytesPerSample;		// number of bytes in each sample


	// Integration data
	LHSTREAM m_hStream;

	// for files that need to be decompressed
	bool m_bMP3Compressed;
	unsigned long m_ulSrcBufferSize;
	unsigned int m_nRemainderBytes;
	unsigned int m_nRemainderOffset;
	unsigned char m_RemainderBuffer[STR_BUFFER_SIZE];
};

// WaveFile class implementation
//
////////////////////////////////////////////////////////////


// Constructor
WaveFile::WaveFile (void)
{
	Clear();
}

// Destructor
WaveFile::~WaveFile (void)
{
	Close();
}


void WaveFile::Clear()
{
    // Init data members
    m_nBlockAlign= 0;
    m_nAvgDataRate = 0;
    m_nDataSize = 0;
    m_nBytesRead = 0;
	m_nMaxBytesRead = 0;
    m_nBytesCopied = 0;
	m_nMaxBytesCopied = 0;
    m_nDuration = 0;
	m_nBytesPerSample = 0;
	m_hStream = NULL;
	m_bMP3Compressed = false;
	m_ulSrcBufferSize = 0;
	m_nRemainderBytes = 0;
	m_nRemainderOffset = 0;
}


void WaveFile::Close()
{
	m_hStream = NULL;

	Clear( );
}

// Open
bool WaveFile::Open (char* pszFilename, uint32 nFilePos)
{
    return false;
}

// Cue
//
bool WaveFile::Cue (void)
{
   return true;
}

unsigned int WaveFile::Read (unsigned char* pbDest, unsigned int cbSize)
{
    return 0;
}

unsigned int WaveFile::SeekFromStart( uint32 nBytes )
{
	if( !Cue( ))
		return 0;

	return Read( NULL, nBytes );
}

unsigned int WaveFile::ReadCompressed( unsigned char* pbDest, unsigned int cbSize, unsigned char* pCompressedBuffer, unsigned char* pDecompressedBuffer )
{
	return 0;
}


unsigned int WaveFile::SeekFromStartCompressed( uint32 nBytes )
{
	return 0;
}


unsigned char WaveFile::GetSilenceData (void)
{
    return 0;
}

//! CStream

class CStream : public CSample
{
public:
	CStream( CStream* pPrev, CStream* pNext );
	virtual ~CStream( );
	void HandleUpdate( COpenALSoundSys* pSoundSys );
	uint32 FillBuffer( COpenALSoundSys* pSoundSys );

	// Indicates whether sound is finished playing.
	bool		IsDone( );

	void ReadStreamIntoBuffer( COpenALSoundSys* pSoundSys, unsigned char* pBuffer, int32 nBufferSize );

	bool SetCurrentPosition( unsigned int dwStartOffset );

public:
	streamBufferParams_t m_streamBufferParams;
	uint32		m_uiNextWriteOffset;
	uint32		m_uiBufferSize;
	uint32		m_uiLastPlayPos;
	uint32		m_uiTotalPlayed;
	CStream*	m_pPrev;
	CStream*	m_pNext;
	WaveFile*   m_pWaveFile;
	int8		m_nEventNum;
	uint32		m_uiHeaderRate;		// The file header's rate, which the engine's rate is a multiple of
};

CStream::CStream( CStream* pPrev, CStream* pNext ) :
	CSample( ), m_pPrev( pPrev ), m_pNext( pNext )
{
	if( m_pPrev != NULL )
	{
		m_pNext = m_pPrev->m_pNext;
		m_pPrev->m_pNext = this;
	}

	if( m_pNext != NULL )
	{
		m_pPrev = m_pNext->m_pPrev;
		m_pNext->m_pPrev = this;
	}

	m_uiBufferSize = 0;
	m_uiNextWriteOffset = 0;
	m_uiLastPlayPos = 0;
	m_uiTotalPlayed = 0;
	m_pWaveFile = NULL;
	m_nEventNum = -1;
	m_uiHeaderRate = 0;
}

CStream::~CStream( )
{
	if( m_pPrev != NULL )
		m_pPrev->m_pNext = m_pNext;

	if( m_pNext != NULL )
		m_pNext->m_pPrev = m_pPrev;
}


void CStream::ReadStreamIntoBuffer( COpenALSoundSys* pSoundSys, unsigned char* pBuffer, int32 nBufferSize )
{
	PRINTSTUB;
}


// stream in more data when we get an
// update event
void CStream::HandleUpdate( COpenALSoundSys* pSoundSys )
{
	//TODO: Maybe use mpg123
	PRINTSTUB;
}

bool CStream::IsDone( )
{
	// Looping sounds are never done.
	if( IsLooping( ))
		return false;

	if( m_uiTotalPlayed < m_pWaveFile->GetMaxBytesCopied( ))
		return false;

	return true;
}

// fills in stream at current update location
uint32 CStream::FillBuffer( COpenALSoundSys* pSoundSys )
{
    ALenum fmt;
	if( m_pSoundData == NULL)
	{
		printf("Error in Fill - data is null!\n");
		return false;
	}
	if( m_uiSoundDataLen == 0)
	{
		printf("Error in Fill - m_uiSoundDataLen is zero!\n");
		return false;
	}
	if(buffer == 0 )
	{
		printf("Error in Fill - buffer is zero!\n");
		return false;
	}

	// Make sure we're stopped.  Shouldn't get here, since buffer's are stopped
	// when the sound ends.
	if( IsPlaying( ))
	{
		ASSERT( !"CSample::Fill:  Buffer should have been stopped before reaching fill." );
	}

	if (m_waveFormat.nChannels != 1 && m_waveFormat.nChannels != 2)
	{
		ASSERT(!"CStream::FillBuffer: Invalid number of channels.");
	}

	switch (m_pWaveFile->m_wfmt.wBitsPerSample)
	{
	case 8:
		fmt = m_waveFormat.nChannels == 2 ? AL_FORMAT_STEREO8 : AL_FORMAT_MONO8;
		break;
	case 16:
		fmt = m_waveFormat.nChannels == 2 ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16;
		break;
	default:
		printf("Error in %s:%i: bps is invalid, got %i!\n", __FILE__, __LINE__, m_waveFormat.wBitsPerSample);
		return false;
	}

	alBufferData(buffer, fmt, m_pSoundData, m_uiSoundDataLen, m_pWaveFile->m_wfmt.nSamplesPerSec);
	m_bFilled = true;

	return 1;
}

bool CStream::SetCurrentPosition( unsigned int dwStartOffset )
{
	if( source == 0 )
		return false;

	alSourcef(source, AL_BYTE_OFFSET, dwStartOffset);

	// Set the last play pos to zero, because doing this on a playing sound
	// seems to not really set it to exactly dwStartOffset anyway.
	m_nLastPlayPos = 0;

	m_uiNextWriteOffset = 0;
	m_uiLastPlayPos = 0;
	m_uiTotalPlayed = dwStartOffset;

	return true;
}

//! COpenALSoundSys

class COpenALSoundSys : public ILTSoundSys
{
    char error[1024];
public:
	COpenALSoundSys( ) {
        memset(error, 0, sizeof(error));
        strncpy(error, "no error", sizeof(error));
        alcontext = NULL;
        aldevice = NULL;
    }
	virtual ~COpenALSoundSys( ) {}

public:
	virtual bool		Init( );
	virtual void		Term( );

public:
	virtual void*		GetDDInterface( uint uiDDInterfaceId );

public:
	// system wide functions
	virtual void		Lock( void );
	virtual void		Unlock( void );
	virtual S32			Startup( void );
	virtual void		Shutdown( void );
	virtual U32			MsCount( void );
	virtual S32			SetPreference( U32 uiNumber, S32 siValue );
	virtual S32			GetPreference( U32 uiNumber );
	virtual void		MemFreeLock( void* ptr );
	virtual void*		MemAllocLock( U32 uiSize );
	virtual char*	    LastError( void );

	// digital sound driver functions
	virtual S32			WaveOutOpen( LHDIGDRIVER* phDriver, PHWAVEOUT* pphWaveOut,
		S32 siDeviceId, void* pWaveFormat );
	virtual void		WaveOutClose( LHDIGDRIVER hDriver );
	virtual void		SetDigitalMasterVolume( LHDIGDRIVER hDig, S32 siMasterVolume );
	virtual S32			GetDigitalMasterVolume( LHDIGDRIVER hDig );
	virtual S32			DigitalHandleRelease( LHDIGDRIVER hDriver );
	virtual S32			DigitalHandleReacquire( LHDIGDRIVER hDriver );
	virtual bool		SetEAX20Filter( bool bEnable, LTSOUNDFILTERDATA* pFilterData );
	virtual bool		SupportsEAX20Filter() { return g_Reverb.m_bEfx; }
	virtual bool		SetEAX20BufferSettings( LH3DSAMPLE h3DSample, LTSOUNDFILTERDATA* pFilterData );

	// 3d sound provider functions
    virtual void        Set3DProviderMinBuffers(uint32 uiMinBuffers){};
	virtual sint32      Open3DProvider( LHPROVIDER hLib );
	virtual void		Close3DProvider( LHPROVIDER hLib );
	virtual void		Set3DProviderPreference( LHPROVIDER hLib, char* sName, void* pVal );
	virtual void		Get3DProviderAttribute( LHPROVIDER hLib, char* sName, void* pVal );
	virtual S32			Enumerate3DProviders( LHPROENUM* phNext, LHPROVIDER* phDest, const char** psName);
	virtual S32			Get3DRoomType( LHPROVIDER hLib );
	virtual void		Set3DRoomType( LHPROVIDER hLib, S32 siRoomType );

	// 3d listener functions
	virtual LH3DPOBJECT	Open3DListener( LHPROVIDER hLib );
	virtual void		Close3DListener( LH3DPOBJECT hListener );
	virtual void		SetListenerDoppler( LH3DPOBJECT hListener, float fDoppler );
	virtual void		CommitDeferred() {};

	// 3d sound object functions
	virtual void		Set3DPosition( LH3DPOBJECT hObj, float fX, float fY, float fZ);
	virtual void		Set3DVelocityVector( LH3DPOBJECT hObj, float fDX_per_ms, float fDY_per_ms, float fDZ_per_ms );
	virtual void		Set3DOrientation( LH3DPOBJECT hObj, float fX_face, float fY_face, float fZ_face, float fX_up, float fY_up, float fZ_up );
	virtual void		Set3DUserData( LH3DPOBJECT hObj, U32 uiIndex, uintptr_t siValue );
	virtual void		Get3DPosition( LH3DPOBJECT hObj, float* pfX, float* pfY, float* pfZ);
	virtual void		Get3DVelocity( LH3DPOBJECT hObj, float* pfDX_per_ms, float* pfDY_per_ms, float* pfDZ_per_ms );
	virtual void		Get3DOrientation( LH3DPOBJECT hObj, float* pfX_face, float* pfY_face, float* pfZ_face, float* pfX_up, float* pfY_up, float* pfZ_up );
	virtual uintptr_t			Get3DUserData( LH3DPOBJECT hObj, U32 uiIndex);

	// 3d sound sample functions
	virtual LH3DSAMPLE	Allocate3DSampleHandle( LHPROVIDER hLib );
	virtual void		Release3DSampleHandle( LH3DSAMPLE hS );
	virtual void		Stop3DSample( LH3DSAMPLE hS );
	virtual void		Start3DSample( LH3DSAMPLE hS );
	virtual void		Resume3DSample( LH3DSAMPLE hS );
	virtual void		End3DSample( LH3DSAMPLE hS );
	virtual sint32		Init3DSampleFromAddress( LH3DSAMPLE hS, void* pStart,
		uint32 uiLen, void* pWaveFormat, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData  );
	virtual sint32		Init3DSampleFromFile( LH3DSAMPLE hS, void* pFile_image,
		sint32 siBlock, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData );
	virtual sint32		Get3DSampleVolume( LH3DSAMPLE hS ) {return 0;};
	virtual void		Set3DSampleVolume( LH3DSAMPLE hS, S32 siVolume );
	virtual U32			Get3DSampleStatus( LH3DSAMPLE hS );
	virtual void		Set3DSampleMsPosition( LHSAMPLE hS, sint32 siMilliseconds );
	virtual S32			Set3DSampleInfo( LH3DSAMPLE hS, LTSOUNDINFO* pInfo );
	virtual void		Set3DSamplePlaybackRate( LH3DSAMPLE hS, S32 siPlayback_rate );
	virtual void		Set3DSampleDistances( LH3DSAMPLE hS, float fMax_dist, float fMin_dist );
	virtual void		Set3DSamplePreference( LH3DSAMPLE hSample, char* sName, void* pVal );
	virtual void		Set3DSampleLoopBlock( LH3DSAMPLE hS, sint32 siLoop_start_offset, sint32 siLoop_end_offset, bool bEnable );
	virtual void		Set3DSampleLoop( LH3DSAMPLE hS, bool bLoop );
	virtual void		Set3DSampleObstruction( LH3DSAMPLE hS, float fObstruction );
	virtual float		Get3DSampleObstruction( LH3DSAMPLE hS );
	virtual void		Set3DSampleOcclusion( LH3DSAMPLE hS, float fOcclusion );
	virtual float		Get3DSampleOcclusion( LH3DSAMPLE hS );

	// 2d sound sample functions
	virtual LHSAMPLE	AllocateSampleHandle( LHDIGDRIVER hDig );
	virtual void		ReleaseSampleHandle( LHSAMPLE hS );
	virtual void		InitSample( LHSAMPLE hS );
	virtual sint32		InitSampleFromAddress( LHSAMPLE hS, void* pStart, uint32 uiLen, void* pWaveFormat, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData );
	virtual sint32		InitSampleFromFile( LHSAMPLE hS, void* pFile_image, sint32 siBlock, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData );
	virtual void		StopSample( LHSAMPLE hS );
	virtual void		StartSample( LHSAMPLE hS );
	virtual void		ResumeSample( LHSAMPLE hS );
	virtual void		EndSample( LHSAMPLE hS );
	virtual void		SetSampleVolume( LHSAMPLE hS, S32 siVolume );
	virtual void		SetSamplePan( LHSAMPLE hS, S32 siPan );
	virtual sint32		GetSampleVolume( LHSAMPLE hS );
	virtual sint32		GetSamplePan( LHSAMPLE hS );
	virtual void		SetSampleUserData( LHSAMPLE hS, U32 uiIndex, uintptr_t siValue );
	virtual void		GetDirectSoundInfo( LHSAMPLE hS, PTDIRECTSOUND* ppDS, PTDIRECTSOUNDBUFFER* ppDSB );
	virtual void		SetSampleType( LHSAMPLE hS, S32 siFormat, U32 uiFlags );
	virtual void		SetSampleReverb( LHSAMPLE hS, float fReverb_level, float fReverb_reflect_time, float fReverb_decay_time );
	virtual void		SetSampleAddress( LHSAMPLE hS, void* pStart, U32 uiLen );
	virtual sint32		SetSampleFile( LHSAMPLE hS, void* pFile_image, S32 siBlock );
	virtual void		SetSamplePlaybackRate( LHSAMPLE hS, S32 siPlayback_rate );
	virtual void		SetSampleLoopBlock( LHSAMPLE hS, S32 siLoop_start_offset, S32 siLoop_end_offset, bool bEnable);
	virtual void		SetSampleLoop( LHSAMPLE hS, bool bLoop );
	virtual void		SetSampleMsPosition( LHSAMPLE hS, S32 siMilliseconds );
	virtual uintptr_t		GetSampleUserData( LHSAMPLE hS, U32 uiIndex );
	virtual uint32		GetSampleStatus( LHSAMPLE hS );

	// old 2d sound stream functions
	virtual LHSTREAM	OpenStream( char* sFilename, uint32 nOffset, LHDIGDRIVER hDig, char* sStream, S32 siStream_mem );
	virtual void		SetStreamLoop( LHSTREAM hStream, bool bLoop );
	virtual void		SetStreamPlaybackRate( LHSTREAM hStream, S32 siRate );
	virtual void		SetStreamMsPosition( LHSTREAM hS, S32 siMilliseconds );
	virtual void		SetStreamUserData( LHSTREAM hS, U32 uiIndex, S32 siValue);
	virtual S32			GetStreamUserData( LHSTREAM hS, U32 uiIndex);

	// new 2d sound stream functions
	virtual void		CloseStream( LHSTREAM hStream );
	virtual void		StartStream( LHSTREAM hStream );
	virtual void		PauseStream( LHSTREAM hStream, sint32 siOnOff );
	virtual void		ResetStream( LHSTREAM hStream );
	virtual void		SetStreamVolume( LHSTREAM hStream, sint32 siVolume );
	virtual void		SetStreamPan( LHSTREAM hStream, sint32 siPan );
	virtual sint32		GetStreamVolume( LHSTREAM hStream );
	virtual sint32		GetStreamPan( LHSTREAM hStream );
	virtual uint32		GetStreamStatus( LHSTREAM hStream );
	virtual sint32		GetStreamBufferParam( LHSTREAM hStream, uint32 uiParam );
	virtual void		ClearStreamBuffer( LHSTREAM hStream, bool bClearStreamDataQueue = true);
	virtual bool		QueueStreamData( LHSTREAM, uint8* pucPCMSoundData, uint uiNumBytes );
	virtual	sint32		GetStreamDataQueueSize( LHSTREAM hStream );

	// wave file decompression functons
	virtual S32			DecompressADPCM( LTSOUNDINFO* pInfo, void** ppOutData, U32* puiOutSize );
	virtual S32			DecompressASI( void* pInData, U32 uiInSize, char* sFilename_ext, void** ppWav, U32* puiWavSize, LTLENGTHYCB fnCallback );

	// Gets the ticks spent in sound thread.
	virtual uint32		GetThreadedSoundTicks( ) {return 0;};

	virtual bool		HasOnBoardMemory( ){return false;};

public:
	bool SetSampleNotify( CSample* pSample, bool bEnable );
	static COpenALSoundSys m_OpenALSoundSys;
	static const char*	m_pCOpenALSoundSysDesc;
	WAVEFORMATEX		sys_waveFormat;
	ALCdevice* aldevice;
	ALCcontext* alcontext;
	int m_hResult;
	WaveFile			m_WaveStream[MAX_WAVE_STREAMS];
	CStream*			m_pStreams;
};

bool COpenALSoundSys::Init( )
{
	LT_MEM_TRACK_ALLOC(m_pStreams = new CStream( NULL, NULL ),LT_MEM_TYPE_SOUND);
	return true;
}

void COpenALSoundSys::Term( )
{
}

void* COpenALSoundSys::GetDDInterface( uint uiDDInterfaceId )
{
	return NULL;
}

// system wide functions
void COpenALSoundSys::Lock( void )
{
}

void COpenALSoundSys::Unlock( void )
{
}

S32	COpenALSoundSys::Startup( void )
{
	int mpg_error;
	if (alcontext != NULL)
	{
		return 0;
	}

	aldevice = alcOpenDevice(0);
	alcontext = aldevice ? alcCreateContext(aldevice, 0) : NULL;
	const ALCboolean bCurrent = alcontext ? alcMakeContextCurrent(alcontext) : ALC_FALSE;

	// So a silent game says whether it has an output at all
	if (aldevice)
		printf("OpenAL: output '%s', context %s\n", Output_Name(aldevice),
			bCurrent ? "current" : "NOT CURRENT");
	else
		printf("OpenAL: no output device could be opened (alcOpenDevice failed)\n");
	fflush(stdout);

#ifdef _WIN32
	// Fail so the engine falls back to DirectSound. "No Output" is OpenAL Soft's silent device, which it opens
	// when it finds no other.
	if (!bCurrent || strstr(Output_Name(aldevice), "No Output"))
	{
		dsi_PrintToConsole("OpenAL: no output device could be opened");
		Shutdown();
		return LS_ERROR;
	}
	dsi_PrintToConsole("OpenAL: output '%s'", Output_Name(aldevice));
#endif

	if (bCurrent)
	{
		Output_Init(aldevice);
		Reverb_Init(aldevice);
	}

#ifndef _WIN32
	mpg_error = mpg123_init();

	if (mpg_error != MPG123_OK)
	{
		printf("Couldn't init MPG123!\n");
	}
#endif

	return 0;
}

void COpenALSoundSys::Shutdown( void )
{
	Output_Term();
	Reverb_Term();
	alcMakeContextCurrent(0);
	if (alcontext)
	{
		alcDestroyContext(alcontext);
		alcontext = NULL;
	}
	if (aldevice)
	{
		alcCloseDevice(aldevice);
		aldevice = NULL;
	}

	while( m_pStreams != NULL )
	{
		CStream* pStream = m_pStreams;
		m_pStreams = m_pStreams->m_pNext;
		delete pStream;
	}

#ifndef _WIN32
	mpg123_exit();
#endif
}

U32	COpenALSoundSys::MsCount( void )
{
	return SDL_GetTicks();
}

S32	COpenALSoundSys::SetPreference( U32 uiNumber, S32 siValue )
{
	return 0;
}

S32	COpenALSoundSys::GetPreference( U32 uiNumber )
{
	return 0;
}

void COpenALSoundSys::MemFreeLock( void* ptr )
{
	LTMemFree( ptr );
}

void* COpenALSoundSys::MemAllocLock( U32 uiSize )
{
	void* p;
	LT_MEM_TRACK_ALLOC(p = LTMemAlloc( uiSize ),LT_MEM_TYPE_SOUND);
	return p;
}

char* COpenALSoundSys::LastError( void )
{
	return error;
}

// digital sound driver functions
S32	COpenALSoundSys::WaveOutOpen( LHDIGDRIVER* phDriver, PHWAVEOUT* pphWaveOut,
	S32 siDeviceId, void* pWaveFormat )
{
	*phDriver = alcontext;
	return 0;
}

void COpenALSoundSys::WaveOutClose( LHDIGDRIVER hDriver )
{
}

#define DSBVOLUME_MAX 0
#define DSBVOLUME_MIN -10000

#define MAX_MASTER_VOLUME	127.0f
#define MIN_MASTER_VOLUME	1.0f
#define DEL_MASTER_VOLUME	( float )( MAX_MASTER_VOLUME - MIN_MASTER_VOLUME )

#define DSBVOLUME_DEL		( float )( DSBVOLUME_MAX - DSBVOLUME_MIN )

#define LOG_ATTENUATION		( float )sqrt( MAX_MASTER_VOLUME )
#define LOG_INVATTENUATION	( 1.0f / LOG_ATTENUATION )

#define CONVERT_LIN_VOL_TO_LOG_VOL( linVol, logVol )	\
	{	\
		float t = ( 1.0f - ( MIN_MASTER_VOLUME / ( float )linVol ) ) * ( MAX_MASTER_VOLUME / DEL_MASTER_VOLUME );	\
		t = ( float )pow( t, LOG_ATTENUATION );	\
		logVol = DSBVOLUME_MIN + ( long )( t * DSBVOLUME_DEL );	\
	}	\

#define CONVERT_LOG_VOL_TO_LIN_VOL( logVol, linVol )	\
	{	\
		float t = ( float )( logVol - DSBVOLUME_MIN ) / DSBVOLUME_DEL;	\
		t = ( float )pow( t, LOG_INVATTENUATION );	\
		linVol = ( S32 )( ( MAX_MASTER_VOLUME * MIN_MASTER_VOLUME ) / ( MAX_MASTER_VOLUME - ( t * DEL_MASTER_VOLUME ) ) );	\
	}	\

void COpenALSoundSys::SetDigitalMasterVolume( LHDIGDRIVER hDig, S32 siMasterVolume )
{
}

S32	COpenALSoundSys::GetDigitalMasterVolume( LHDIGDRIVER hDig )
{
	return 0;
}

S32	COpenALSoundSys::DigitalHandleRelease( LHDIGDRIVER hDriver )
{
	return 0;
}

S32	COpenALSoundSys::DigitalHandleReacquire( LHDIGDRIVER hDriver )
{
	return 0;
}

// 3d sound provider functions
sint32 COpenALSoundSys::Open3DProvider( LHPROVIDER hLib )
{
	return LTTRUE;
}

void COpenALSoundSys::Close3DProvider( LHPROVIDER hLib )
{
}

// NOLF2's room filters
bool COpenALSoundSys::SetEAX20Filter( bool bEnable, LTSOUNDFILTERDATA* pFilterData )
{
	if( !g_Reverb.m_bEfx || pFilterData == NULL || pFilterData->uiFilterType != FilterReverb || pFilterData->pSoundFilter == NULL )
		return false;

	LTFILTERREVERB* pReverb = ( LTFILTERREVERB* )pFilterData->pSoundFilter;
	if( bEnable )
	{
		Reverb_ApplyListener( *pReverb );
	}
	else
	{
		p_alAuxiliaryEffectSlotf( g_Reverb.m_uiSlot, AL_EFFECTSLOT_GAIN, 0.0f );
		pReverb->lDirect = 0;
	}
	Reverb_SetDirect(( pReverb->uiFilterParamFlags & SET_REVERB_DIRECT ) ? pReverb->lDirect : 0 );
	return true;
}

bool COpenALSoundSys::SetEAX20BufferSettings( LH3DSAMPLE h3DSample, LTSOUNDFILTERDATA* pFilterData )
{
	if( h3DSample == NULL )
		return false;
	CSample* pSample = &(( C3DSample* )h3DSample )->m_sample;
	Reverb_SetSend( pSample->source, pSample->m_bReverbSend );
	return true;
}

// The provider names LT1 set the room's reverb by
void COpenALSoundSys::Set3DProviderPreference( LHPROVIDER hLib, char* sName, void* pVal )
{
	if (!sName || !pVal || !g_Reverb.m_bEfx)
		return;

	if (strcmp(sName, "EAX environment selection") == 0)
	{
		g_Reverb.m_nEnvironment = *(int32*)pVal;
		g_Reverb.m_bRoomType = false;
	}
	// LT2ReverbRoomType's, for Miles' room type call
	else if (strcmp(sName, "Room type") == 0)
	{
		g_Reverb.m_nEnvironment = *(int32*)pVal;
		g_Reverb.m_bRoomType = true;
	}
	else if (strcmp(sName, "EAX effect volume") == 0)
		g_Reverb.m_fVolume = *(float*)pVal;
	else if (strcmp(sName, "EAX decay time") == 0)
		g_Reverb.m_fDecayTime = *(float*)pVal;
	else
		return;

	Reverb_Apply();
}

void COpenALSoundSys::Get3DProviderAttribute( LHPROVIDER hLib, char* sName, void* pVal )
{
	int *pnVal = (int*) pVal;
    if (strcmp(sName, "Max samples") == 0)
	{
		*pnVal =  64;
	}
	// -1 is Miles' answer for a provider without EAX
	else if (strcmp(sName, "EAX environment selection") == 0)
	{
		*pnVal = g_Reverb.m_bEfx ? g_Reverb.m_nEnvironment : -1;
	}
}

S32	COpenALSoundSys::Enumerate3DProviders( LHPROENUM* phNext, LHPROVIDER* phDest, const char** psName)
{
	int nCur = *phNext;
	phNext[0] += 1;

	if (nCur == NUM_PROVIDERS)
	{
		*psName = NULL;
		*phDest = 0;
		return 0;
	}

	switch (nCur)
	{
		case 0:
			//done to make CGameClientShell::InitSound happy and make CSoundMgr
			//think we have a 3D sound provider
			*psName = "DirectSound Hardware";
			*phDest = 1;
		break;
	}

	return 1;
}

S32	COpenALSoundSys::Get3DRoomType( LHPROVIDER hLib )
{
	return 0;
}

void COpenALSoundSys::Set3DRoomType( LHPROVIDER hLib, S32 siRoomType )
{
}

// 3d listener functions
LH3DPOBJECT	COpenALSoundSys::Open3DListener( LHPROVIDER hLib )
{
	return alcontext;
}

void COpenALSoundSys::Close3DListener( LH3DPOBJECT hListener )
{
}

// How strongly motion changes a sound's pitch, 1 being real. The range is DirectSound's.
void COpenALSoundSys::SetListenerDoppler( LH3DPOBJECT hListener, float fDoppler )
{
	alDopplerFactor( LTCLAMP( fDoppler, 0.0f, 10.0f ));
}

// 3d sound object functions
void COpenALSoundSys::Set3DPosition( LH3DPOBJECT hObj, float fX, float fY, float fZ)
{
	if (hObj == alcontext)
	{
		g_vListenerPos.Init(fX, fY, fZ);
		alListener3f(AL_POSITION, -fX, fY, fZ);
		ListenerMoved();
	}
	else
	{
		C3DSample *p3dSample = (C3DSample*)hObj;
		LTVector pos{fX,fY,fZ};
		p3dSample->SetPosition(pos);
		//printf("STUB: Set3DPosition for a non-listener\n");
	}
}

void COpenALSoundSys::Set3DVelocityVector( LH3DPOBJECT hObj, float fDX_per_ms, float fDY_per_ms, float fDZ_per_ms )
{
	if (hObj == alcontext)
	{
		g_vListenerVel.Init(fDX_per_ms, fDY_per_ms, fDZ_per_ms);
		const LTVector v = Doppler_Velocity(g_vListenerVel);
		alListener3f(AL_VELOCITY, v.x, v.y, v.z);
		return;
	}

	C3DSample *p3dSample = (C3DSample*)hObj;
	LTVector vel{fDX_per_ms,fDY_per_ms,fDZ_per_ms};
	p3dSample->SetVelocity(vel);		
}

void COpenALSoundSys::Set3DOrientation( LH3DPOBJECT hObj, float fX_face, float fY_face, float fZ_face, float fX_up, float fY_up, float fZ_up )
{
	// Only the listener has an orientation here, with x negated like the positions
	if (hObj != alcontext)
		return;
	g_vListenerFace.Init(fX_face, fY_face, fZ_face);
	g_vListenerUp.Init(fX_up, fY_up, fZ_up);
	ALfloat ori[6];
	ori[0] = -fX_face;
	ori[1] = fY_face;
	ori[2] = fZ_face;
	ori[3] = -fX_up;
	ori[4] = fY_up;
	ori[5] = fZ_up;
	alListenerfv(AL_ORIENTATION, ori);
	ListenerMoved();
}

void COpenALSoundSys::Set3DUserData( LH3DPOBJECT hObj, U32 uiIndex, uintptr_t siValue )
{
	if( hObj == NULL || uiIndex > MAX_USER_DATA_INDEX )
		return;

	I3DObject* p3DObject = ( I3DObject* )hObj;
	p3DObject->m_userData[ uiIndex ] = siValue;
}

void COpenALSoundSys::Get3DPosition( LH3DPOBJECT hObj, float* pfX, float* pfY, float* pfZ)
{
	LTVector v = (hObj == alcontext) ? g_vListenerPos : hObj ? ((I3DObject*)hObj)->m_position : LTVector(0.0f, 0.0f, 0.0f);
	*pfX = v.x; *pfY = v.y; *pfZ = v.z;
}

void COpenALSoundSys::Get3DVelocity( LH3DPOBJECT hObj, float* pfDX_per_ms, float* pfDY_per_ms, float* pfDZ_per_ms )
{
	LTVector v = (hObj == alcontext) ? g_vListenerVel : hObj ? ((I3DObject*)hObj)->m_velocity : LTVector(0.0f, 0.0f, 0.0f);
	*pfDX_per_ms = v.x; *pfDY_per_ms = v.y; *pfDZ_per_ms = v.z;
}

void COpenALSoundSys::Get3DOrientation( LH3DPOBJECT hObj, float* pfX_face, float* pfY_face, float* pfZ_face, float* pfX_up, float* pfY_up, float* pfZ_up )
{
	LTVector vFace = g_vListenerFace, vUp = g_vListenerUp;
	if (hObj != alcontext && hObj)
	{
		vFace = ((I3DObject*)hObj)->m_face;
		vUp = ((I3DObject*)hObj)->m_up;
	}
	*pfX_face = vFace.x; *pfY_face = vFace.y; *pfZ_face = vFace.z;
	*pfX_up = vUp.x; *pfY_up = vUp.y; *pfZ_up = vUp.z;
}

uintptr_t	COpenALSoundSys::Get3DUserData( LH3DPOBJECT hObj, U32 uiIndex)
{
	if( hObj == NULL || uiIndex > MAX_USER_DATA_INDEX )
		return 0;

	I3DObject* p3DObject = ( I3DObject* )hObj;
	return p3DObject->m_userData[ uiIndex ];
}

// 3d sound sample functions
LH3DSAMPLE COpenALSoundSys::Allocate3DSampleHandle( LHPROVIDER hLib )
{
	C3DSample* p3DSample;
	LT_MEM_TRACK_ALLOC(p3DSample = new C3DSample,LT_MEM_TYPE_SOUND);

	// 3d sounds must be mono
	CSample* pSample = &p3DSample->m_sample;
	pSample->m_waveFormat.nChannels = 1;

    // Create buffer.
	p3DSample->Init( m_hResult, NULL, 44100, &pSample->m_waveFormat, NULL );


	return p3DSample;
}

void COpenALSoundSys::Release3DSampleHandle( LH3DSAMPLE hS )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	delete p3DSample;
}

void COpenALSoundSys::Stop3DSample( LH3DSAMPLE hS )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	CSample* pSample = &p3DSample->m_sample;
	StopSample(pSample);
}

void COpenALSoundSys::Start3DSample( LH3DSAMPLE hS )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	CSample* pSample = &p3DSample->m_sample;
	ResumeSample(pSample);
}

void COpenALSoundSys::Resume3DSample( LH3DSAMPLE hS )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	p3DSample->m_sample.Restore( );

	p3DSample->m_sample.Play( );
	p3DSample->m_status = LS_PLAYING;
	char* m_pcLastError = LastError( );
}

void COpenALSoundSys::End3DSample( LH3DSAMPLE hS )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	p3DSample->m_sample.Restore( );

	if( p3DSample->m_sample.buffer != 0 )
	{
		m_hResult = p3DSample->m_sample.Stop( true );
	}
	p3DSample->m_status = LS_DONE;

	SetSampleNotify( &p3DSample->m_sample, false );
	char* m_pcLastError = LastError( );
}

sint32 COpenALSoundSys::Init3DSampleFromAddress( LH3DSAMPLE hS, void* pStart,
	uint32 uiLen, void* pWaveFormat, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData  )
{
	WAVEFORMATEX* cast = (WAVEFORMATEX*)pWaveFormat;
	if( hS == NULL || pStart == NULL || uiLen == 0 || pWaveFormat == NULL )
		return LTFALSE;

	C3DSample* p3DSample = ( C3DSample* )hS;
	CSample* pSample = &p3DSample->m_sample;

	// Modify the pitch.
	WAVEFORMATEX waveFormat = *cast;
	waveFormat.nSamplesPerSec = siPlaybackRate;
	waveFormat.nAvgBytesPerSec = waveFormat.nBlockAlign * waveFormat.nSamplesPerSec;

	if ( !p3DSample->Init( m_hResult, NULL, uiLen, ( WAVEFORMATEX* )&waveFormat, pFilterData ) )
		return LTFALSE;

	pSample->m_pSoundData = (char*)pStart;
	pSample->m_uiSoundDataLen = uiLen;

	if( !pSample->Fill( ))
	{
		p3DSample->Term( );
		return LTFALSE;
	}

	// set up new looping, if appropriate
	if  ( !SetSampleNotify( pSample, true ) )
		return LTFALSE;

	return LTTRUE;
}

static bool ParseWaveFile( void* pWaveFileBlock, void*& rpWaveFormat, uint32& ruiWaveFormatSize,
	void*& rpSampleData, uint32& ruiSampleDataSize, uint32& numFactSamples )
{

	ruiSampleDataSize = ruiWaveFormatSize = 0;
	rpSampleData = rpWaveFormat = NULL;

	uint8* pucFileBlock = ( uint8* )pWaveFileBlock;

	bool bFinished = false;
	while( !bFinished )
	{

		uint32 uiChunkId = *( ( uint32* )pucFileBlock );
		pucFileBlock += sizeof( uint32 );

		switch( uiChunkId )
		{
			case CHUNK_ID_RIFF:
			{
				uint32 uiRiffSize = *( ( uint32* )pucFileBlock );
				pucFileBlock += sizeof( uint32 );
				break;
			}

			case CHUNK_ID_WAVE:
			{
				// skip this
				break;
//				uint32 uiFmtWord = *( ( uint32* )pucFileBlock );
//				pucFileBlock += sizeof( uint32 );

			}

			case CHUNK_ID_FACT:
			{
				uint32 uiFactSize = *( ( uint32* )pucFileBlock );
				pucFileBlock += sizeof( uint32 );

				numFactSamples = *( uint32* )pucFileBlock;
				pucFileBlock += uiFactSize;
				break;
			}

			case CHUNK_ID_DATA:
			{
				uint32 uiDataSize = *( ( uint32* )pucFileBlock );
				pucFileBlock += sizeof( uint32 );

				rpSampleData = ( void* )pucFileBlock;
				ruiSampleDataSize = uiDataSize;
				pucFileBlock += uiDataSize;

				bFinished = true;
				break;
			}

			case CHUNK_ID_WAVH:
			case CHUNK_ID_GUID:
			{
				// just skip these
				uint32 uiSkipSize = *( ( uint32* )pucFileBlock );
				pucFileBlock += sizeof( uint32 );

				uint32* pucSkipData = ( uint32* )pucFileBlock;
				pucFileBlock += uiSkipSize;
				break;
			}

			case CHUNK_ID_FMT:
			{
				uint32 uiFmtSize = *( ( uint32* )pucFileBlock );
				pucFileBlock += sizeof( uint32 );

				rpWaveFormat = ( void* )pucFileBlock;
				ruiWaveFormatSize = uiFmtSize;
				pucFileBlock += uiFmtSize;
				break;
			}

			default:
			{
				return false;
			}
		}
	}

	bool bSuccess = ( ( rpWaveFormat != NULL ) && ( rpSampleData != NULL ) );
	return bSuccess;

}

#define DECOMPRESSION_BUFFER_PAD	16384

sint32	COpenALSoundSys::Init3DSampleFromFile( LH3DSAMPLE hS, void* pFile_image,
	sint32 siBlock, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData )
{
	if( hS == NULL )
		return LTFALSE;

	C3DSample* p3DSample = ( C3DSample* ) hS;
	CSample* pSample = &p3DSample->m_sample;
	WaveFile wave;
	char* PCM;
	unsigned int uncompressedSize;

	bool bSuccess = false;

	uint32 uiWaveFormatSize = 0;
	uint32 uiSampleDataSize = 0;
	uint32 num_fact_samples = 0;

	void* pWaveFormat = NULL;
	void* pSampleData = NULL;

	bSuccess = ParseWaveFile( pFile_image, pWaveFormat, uiWaveFormatSize,
		pSampleData, uiSampleDataSize, num_fact_samples );
	if( !bSuccess )
		return LTFALSE;

	// check if we're a PCM format and convert the compressed data
	// to PCM if not

	WAVEFORMATEX* pWaveFormatEx = ( WAVEFORMATEX* )pWaveFormat;

	// if we have more than one channel, we fail
	// 3D sounds can't be stereo
	if ( pWaveFormatEx->nChannels > 1 )
	{
		printf("3D sample has too many channels!\n");
		return LTFALSE;
	}

	if( pWaveFormatEx->wFormatTag == WAVE_FORMAT_PCM )
	{
		return Init3DSampleFromAddress( hS, pSampleData, uiSampleDataSize, pWaveFormatEx, siPlaybackRate, pFilterData  );
	}
	else if (pWaveFormatEx->wFormatTag == WAVE_FORMAT_IMA_ADPCM)
	{
		uint32 dwSamplesPerBlock = 4 << ( pWaveFormatEx->nChannels / 2 );
		uint32 dwSamples;
		dwSamplesPerBlock = 1 + ( pWaveFormatEx->nBlockAlign - dwSamplesPerBlock ) * 8 / dwSamplesPerBlock;
		dwSamples = (( uiSampleDataSize + pWaveFormatEx->nBlockAlign - 1 ) /
			pWaveFormatEx->nBlockAlign ) * dwSamplesPerBlock;

		PCM = adpcm_decode_data(pSampleData, uiSampleDataSize, pWaveFormatEx->nChannels, dwSamples, pWaveFormatEx->nBlockAlign);
		if (!PCM)
			return LTFALSE;
		pWaveFormatEx->wBitsPerSample = 16;
		if (num_fact_samples < dwSamples && num_fact_samples > dwSamples - dwSamplesPerBlock)
		{
			dwSamples = num_fact_samples;
		}
		const uint32 uiFileDataLen = uiSampleDataSize;
		uiSampleDataSize = dwSamples * 2 * pWaveFormatEx->nChannels;
		pSampleData = PCM;

		if ( !Init3DSampleFromAddress( hS, pSampleData, uiSampleDataSize, pWaveFormatEx, siPlaybackRate, pFilterData ) )
		{
			delete [] PCM;
			return LTFALSE;
		}
		pSample->m_bAllocatedSoundData = true;
		pSample->m_uiFileDataLen = uiFileDataLen;
	}
	else if( pWaveFormatEx->wFormatTag == WAVE_FORMAT_MPEGLAYER3 )
	{
		// The decoder writes the PCM's format, so give it a copy and keep the file's own header
		WAVEFORMATEX pcmFormat = *pWaveFormatEx;
		const uint32 uiHeaderRate = pWaveFormatEx->nSamplesPerSec;
		PCM = mpeg3_decode ((char*)pFile_image, uiSampleDataSize, &uncompressedSize, &pcmFormat);
		if( !PCM )
			return LTFALSE;
		if( siPlaybackRate > 0 && uiHeaderRate != 0 )
			pcmFormat.nSamplesPerSec = ( uint32 )(( double )pcmFormat.nSamplesPerSec * siPlaybackRate / uiHeaderRate + 0.5 );

		if( !p3DSample->Init( m_hResult, NULL, uncompressedSize, &pcmFormat, pFilterData ) )
		{
			delete [] PCM;
			return LTFALSE;
		}

		pSample->m_pSoundData = PCM;
		pSample->m_bAllocatedSoundData = true;
		pSample->m_uiSoundDataLen = uncompressedSize;
		pSample->m_uiFileDataLen = uiSampleDataSize;

		if( !pSample->Fill( ))
		{
			p3DSample->Term( );
			return LTFALSE;
		}

		// set up new looping, if appropriate
		if  ( !SetSampleNotify( pSample, true ) )
			return LTFALSE;
	}
	else
	{
		printf("error in Init3DSampleFromFile - format tag %i not handled yet!\n", pWaveFormatEx->wFormatTag);
	}

	return LTTRUE;
}

// The DirectSound driver's volume curve, which is in hundredths of a decibel
static float GetOpenALVolume(S32 siVolume)
{
	if( siVolume < ( S32 )MIN_MASTER_VOLUME )
		siVolume = ( S32 )MIN_MASTER_VOLUME;

	if( siVolume > ( S32 )MAX_MASTER_VOLUME )
		siVolume = ( S32 )MAX_MASTER_VOLUME;

	long lDSVolume;
	CONVERT_LIN_VOL_TO_LOG_VOL( siVolume, lDSVolume );
	if( lDSVolume <= DSBVOLUME_MIN )
		return 0.0f;
	return powf( 10.0f, ( float )lDSVolume / 2000.0f );
}

void COpenALSoundSys::Set3DSampleVolume( LH3DSAMPLE hS, S32 siVolume )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	// p3DSample->m_sample.Restore( );

	p3DSample->m_sample.m_fVolume = GetOpenALVolume(siVolume);

	p3DSample->m_sample.ApplyOutput();
}

U32	COpenALSoundSys::Get3DSampleStatus( LH3DSAMPLE hS )
{
	C3DSample* p3DSample = (C3DSample*) hS;
	return ( p3DSample->m_sample.IsPlaying( ) ? LS_PLAYING : LS_STOPPED );
}

void COpenALSoundSys::Set3DSampleMsPosition( LHSAMPLE hS, sint32 siMilliseconds )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	SetSampleMsPosition(( LHSAMPLE )&p3DSample->m_sample, siMilliseconds );
}

S32	COpenALSoundSys::Set3DSampleInfo( LH3DSAMPLE hS, LTSOUNDINFO* pInfo )
{
	return 0;
}

void COpenALSoundSys::Set3DSamplePlaybackRate( LH3DSAMPLE hS, S32 siPlayback_rate )
{
}

// The engine attenuates by volume itself, so there's nothing to set
void COpenALSoundSys::Set3DSampleDistances( LH3DSAMPLE hS, float fMax_dist, float fMin_dist )
{
}

void COpenALSoundSys::Set3DSamplePreference( LH3DSAMPLE hSample, char* sName, void* pVal )
{
	if( hSample == NULL || sName == NULL || pVal == NULL )
		return;

	// EAX's reverb mix for one sample. LT1 only sets 0, which is none, so any other value is a full send.
	if( strcmp( sName, "EAX sample reverb mix" ) == 0 )
	{
		CSample* pSample = &(( C3DSample* )hSample )->m_sample;
		pSample->m_bReverbSend = ( *( float* )pVal != 0.0f );
		Reverb_SetSend( pSample->source, pSample->m_bReverbSend );
	}
}

void COpenALSoundSys::Set3DSampleLoopBlock( LH3DSAMPLE hS, sint32 siLoop_start_offset, sint32 siLoop_end_offset, bool bEnable )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	p3DSample->m_sample.SetLoopBlock( siLoop_start_offset, siLoop_end_offset, bEnable );
}

void COpenALSoundSys::Set3DSampleLoop( LH3DSAMPLE hS, bool bLoop )
{
	if( hS == NULL )
		return;

	C3DSample* p3DSample = ( C3DSample* )hS;
	p3DSample->m_sample.Restore( );

	p3DSample->m_sample.SetLooping( this, bLoop );
}


void COpenALSoundSys::Set3DSampleObstruction( LH3DSAMPLE hS, float fObstruction )
{
}

float COpenALSoundSys::Get3DSampleObstruction( LH3DSAMPLE hS )
{
	return 0;
}

void COpenALSoundSys::Set3DSampleOcclusion( LH3DSAMPLE hS, float fOcclusion )
{
}

float COpenALSoundSys::Get3DSampleOcclusion( LH3DSAMPLE hS )
{
	return 0;
}

// 2d sound sample functions
LHSAMPLE COpenALSoundSys::AllocateSampleHandle( LHDIGDRIVER hDig )
{
	CSample* pSample;
	LT_MEM_TRACK_ALLOC(pSample = new CSample,LT_MEM_TYPE_SOUND);

    // Create buffer.
	pSample->Init( m_hResult, NULL, 44100, false );

	SetSampleNotify( pSample, true );

	return pSample;
}

void COpenALSoundSys::ReleaseSampleHandle( LHSAMPLE hS )
{
	if( hS == NULL )
		return;

	CSample* pSample = ( CSample* )hS;

	delete pSample;
}

void COpenALSoundSys::InitSample( LHSAMPLE hS )
{
}

void COpenALSoundSys::StopSample( LHSAMPLE hS )
{
	if( hS == NULL )
		return;

	CSample* pSample = ( CSample* )hS;
	// pSample->Restore( );
	m_hResult = pSample->Stop( true );

	SetSampleNotify( pSample, false );
	char* m_pcLastError = LastError( );
}

void COpenALSoundSys::StartSample( LHSAMPLE hS )
{
	if (hS == nullptr)
		return;

	CSample* pSample = ( CSample* )hS;
	pSample->Restore( );

	m_hResult = pSample->Stop( true );
	m_hResult = pSample->Play( );

	char* m_pcLastError = LastError( );

}

void COpenALSoundSys::ResumeSample( LHSAMPLE hS )
{
	//	LOG_WRITE( g_pLogFile, "ResumeSample( %x )\n", hS );

	if( hS == NULL )
		return;

	CSample* pSample = ( CSample* )hS;
	pSample->Restore( );

	m_hResult = pSample->Play( );
	char* m_pcLastError = LastError( );
}

void COpenALSoundSys::EndSample( LHSAMPLE hS )
{
}

void COpenALSoundSys::SetSampleVolume( LHSAMPLE hS, S32 siVolume )
{
	if( hS == NULL )
		return;

	CSample* pSample = ( CSample* )hS;
	// pSample->Restore( );

	pSample->m_fVolume = GetOpenALVolume(siVolume);

	pSample->ApplyOutput();
}

void COpenALSoundSys::SetSamplePan( LHSAMPLE hS, S32 siPan )
{
	if( hS != NULL )
		(( CSample* )hS )->SetPan( siPan );
}

S32	COpenALSoundSys::GetSampleVolume( LHSAMPLE hS )
{
	return 0;
}

S32	COpenALSoundSys::GetSamplePan( LHSAMPLE hS )
{
	return 0;
}

void COpenALSoundSys::SetSampleUserData( LHSAMPLE hS, U32 uiIndex, uintptr_t siValue )
{
	if( hS == NULL || uiIndex > MAX_USER_DATA_INDEX )
		return;

	CSample* pSample = ( CSample* )hS;
	pSample->m_userData[ uiIndex ] = siValue;
}

void COpenALSoundSys::GetDirectSoundInfo( LHSAMPLE hS, PTDIRECTSOUND* ppDS, PTDIRECTSOUNDBUFFER* ppDSB )
{
}

void COpenALSoundSys::SetSampleType( LHSAMPLE hS, S32 siFormat, U32 uiFlags )
{
}

void COpenALSoundSys::SetSampleReverb( LHSAMPLE hS, float fReverb_level, float fReverb_reflect_time, float fReverb_decay_time )
{
}

void COpenALSoundSys::SetSampleAddress( LHSAMPLE hS, void* pStart, U32 uiLen )
{
}

S32	COpenALSoundSys::SetSampleFile( LHSAMPLE hS, void* pFile_image, S32 siBlock )
{
	return 0;
}

void COpenALSoundSys::SetSamplePlaybackRate( LHSAMPLE hS, S32 siPlayback_rate )
{
}

void COpenALSoundSys::SetSampleLoopBlock( LHSAMPLE hS, S32 siLoop_start_offset, S32 siLoop_end_offset, bool bEnable )
{
	if( hS == NULL )
		return;

	CSample* pSample = ( CSample* )hS;
	pSample->SetLoopBlock( siLoop_start_offset, siLoop_end_offset, bEnable );
}

void COpenALSoundSys::SetSampleLoop( LHSAMPLE hS, bool bLoop )
{
	if( hS == NULL )
		return;

	CSample* pSample = ( CSample* )hS;
	pSample->Restore( );

	pSample->SetLooping( this, bLoop );
}

void COpenALSoundSys::SetSampleMsPosition( LHSAMPLE hS, S32 siMilliseconds )
{
	if( hS == NULL )
		return;

	CSample* pSample = ( CSample* )hS;
	pSample->Restore( );

	if( siMilliseconds < 0 )
		siMilliseconds = 0;

	ALint sizeInBytes;
	ALint channels;
	ALint bits;
	ALint frequency;
	float durationInMilliseconds;
	float offset_frac;
	int byte_offset;
	int lengthInSamples;

	alGetBufferi(pSample->buffer, AL_SIZE, &sizeInBytes);
	alGetBufferi(pSample->buffer, AL_CHANNELS, &channels);
	alGetBufferi(pSample->buffer, AL_BITS, &bits);
	alGetBufferi(pSample->buffer, AL_FREQUENCY, &frequency);

	lengthInSamples = sizeInBytes * 8 / (channels * bits);
	durationInMilliseconds = ((float)lengthInSamples / (float)frequency) * 1000.0f;
	offset_frac = (float)siMilliseconds / durationInMilliseconds;
	byte_offset = offset_frac * sizeInBytes;

	// On a whole sample frame and inside the buffer, because OpenAL refuses an offset at or past the end
	{
		int nFrame = channels * bits / 8;
		if (nFrame > 0)
		{
			byte_offset -= byte_offset % nFrame;
			if (byte_offset >= sizeInBytes)
				byte_offset = sizeInBytes > nFrame ? sizeInBytes - nFrame : 0;
		}
		if (byte_offset < 0)
			byte_offset = 0;
	}

	m_hResult = pSample->SetCurrentPosition( byte_offset );

	char* m_pcLastError = LastError( );
}

uintptr_t	COpenALSoundSys::GetSampleUserData( LHSAMPLE hS, U32 uiIndex )
{
	if( hS == NULL || uiIndex > MAX_USER_DATA_INDEX )
		return 0;

	CSample* pSample = ( CSample* )hS;
	return pSample->m_userData[ uiIndex ];
}

uint32		COpenALSoundSys::GetSampleStatus( LHSAMPLE hS )
{
	CSample* pSample = ( CSample* )hS;
	sint32 siStatus = ( pSample->IsPlaying( ) ? LS_PLAYING : LS_STOPPED );
	return siStatus;
}

// old 2d sound stream functions
LHSTREAM COpenALSoundSys::OpenStream( char* sFilename, uint32 nOffset, LHDIGDRIVER hDig, char* sStream, S32 siStream_mem )
{
	LHSTREAM hStream = NULL;
	WaveFile* pWaveFile;
	char* PCM;
	int i;
	bool bSuccess = false;
	unsigned int uncompressedSize;

	uint32 uiWaveFormatSize = 0;
	uint32 uiSampleDataSize = 0;
	uint32 num_fact_samples = 0;

	void* pWaveFormat = NULL;
	void* pSampleData = NULL;

	bSuccess = ParseWaveFile( sStream, pWaveFormat, uiWaveFormatSize,
		pSampleData, uiSampleDataSize, num_fact_samples );
	if( !bSuccess )
		return NULL;

	WAVEFORMATEX* pWaveFormatEx = ( WAVEFORMATEX* )pWaveFormat;

	for(i = 0; i < MAX_WAVE_STREAMS; i++)
	{
		if(!m_WaveStream[i].IsActive())
		{
			PCM = NULL;
			if( pWaveFormatEx->wFormatTag == WAVE_FORMAT_MPEGLAYER3 )
			{
				PCM = mpeg3_decode (sStream, siStream_mem, &uncompressedSize, &m_WaveStream[i].m_wfmt);
			}
			// Miles' AIL_open_stream plays PCM and IMA ADPCM too. The whole file is in memory, so it's decoded up
			// front like the MP3s. The data is copied since the caller frees the file image
			else if( pWaveFormatEx->wFormatTag == WAVE_FORMAT_PCM )
			{
				if (pWaveFormatEx->wBitsPerSample == 8 || pWaveFormatEx->wBitsPerSample == 16)
				{
					PCM = new char[uiSampleDataSize ? uiSampleDataSize : 1];
					memcpy(PCM, pSampleData, uiSampleDataSize);
					uncompressedSize = uiSampleDataSize;
					m_WaveStream[i].m_wfmt = *pWaveFormatEx;
					m_WaveStream[i].m_wfmt.cbSize = 0;
				}
				else
				{
					printf("error in OpenStream for %s - %i-bit PCM not handled\n",
						sFilename, (int)pWaveFormatEx->wBitsPerSample);
				}
			}
			else if (pWaveFormatEx->wFormatTag == WAVE_FORMAT_IMA_ADPCM &&
				(pWaveFormatEx->nChannels < 1 || pWaveFormatEx->nChannels > 2 ||
				 pWaveFormatEx->nBlockAlign <= 4 * pWaveFormatEx->nChannels))
			{
				printf("error in OpenStream for %s - malformed IMA ADPCM header\n", sFilename);
			}
			else if (pWaveFormatEx->wFormatTag == WAVE_FORMAT_IMA_ADPCM)
			{
				// The sample count, as InitSampleFromFile computes it
				uint32 dwSamplesPerBlock = 4 << ( pWaveFormatEx->nChannels / 2 );
				dwSamplesPerBlock = 1 + ( pWaveFormatEx->nBlockAlign - dwSamplesPerBlock ) * 8 / dwSamplesPerBlock;
				uint32 dwSamples = (( uiSampleDataSize + pWaveFormatEx->nBlockAlign - 1 ) /
					pWaveFormatEx->nBlockAlign ) * dwSamplesPerBlock;

				PCM = adpcm_decode_data(pSampleData, uiSampleDataSize, pWaveFormatEx->nChannels,
					dwSamples, pWaveFormatEx->nBlockAlign);
				if (PCM)
				{
					if (num_fact_samples < dwSamples && num_fact_samples > dwSamples - dwSamplesPerBlock)
						dwSamples = num_fact_samples;
					uncompressedSize = dwSamples * 2 * pWaveFormatEx->nChannels;
					WAVEFORMATEX &wf = m_WaveStream[i].m_wfmt;
					wf = *pWaveFormatEx;
					wf.wFormatTag      = WAVE_FORMAT_PCM;
					wf.wBitsPerSample  = 16;
					wf.nBlockAlign     = (uint16)(2 * wf.nChannels);
					wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;
					wf.cbSize          = 0;
				}
			}
			else
			{
				printf("error in OpenStream for %s - format %i not handled yet!\n", sFilename, pWaveFormatEx->wFormatTag);
			}

			if(PCM == NULL)
			{
				return NULL;
			}
			else
			{
				break;
			}
		}
	}

	// Error: all streams are full (max = MAX_WAVE_STREAMS)
	if(i == MAX_WAVE_STREAMS)
		return NULL;

	pWaveFile = &m_WaveStream[i];

	CStream* pStream;
	LT_MEM_TRACK_ALLOC(pStream = new CStream( m_pStreams, NULL ),LT_MEM_TYPE_SOUND);

	pStream->Reset();

	pStream->Init( m_hResult, NULL, uncompressedSize, false, NULL );
	pStream->m_pSoundData = PCM;
	// Every branch above allocates PCM, and CSample::Term frees it
	pStream->m_bAllocatedSoundData = true;
	pStream->m_uiSoundDataLen = uncompressedSize;
	pStream->m_pWaveFile = pWaveFile;
	pStream->m_uiHeaderRate = pWaveFormatEx->nSamplesPerSec;
	pStream->m_uiNextWriteOffset = 0;
	pStream->m_uiLastPlayPos = 0;
	pStream->m_uiTotalPlayed = 0;
	pStream->m_waveFormat = pWaveFile->m_wfmt;

	if ( !pStream->FillBuffer( this ) )
	{
		delete pStream;
		return NULL;
	}

	hStream = ( LHSTREAM )pStream;

	return hStream;
}

void COpenALSoundSys::SetStreamLoop( LHSTREAM hStream, bool bLoop )
{
	if( hStream != NULL )
		(( CStream* )hStream )->SetLooping( this, bLoop );
}

// The rate is the file header's times the sound's pitch shift
void COpenALSoundSys::SetStreamPlaybackRate( LHSTREAM hStream, S32 siRate )
{
	CStream* pStream = ( CStream* )hStream;
	if( pStream != NULL && siRate > 0 && pStream->m_uiHeaderRate != 0 )
		pStream->SetPitch(( float )siRate / ( float )pStream->m_uiHeaderRate );
}

void COpenALSoundSys::SetStreamMsPosition( LHSTREAM hS, S32 siMilliseconds )
{
	if( hS == NULL )
		return;

	if( siMilliseconds < 0 )
		siMilliseconds = 0;

	CStream* pStream = ( CStream* )hS;
	ALint sizeInBytes;
	ALint channels;
	ALint bits;
	ALint frequency;
	float durationInMilliseconds;
	float offset_frac;
	int byte_offset;
	int lengthInSamples;

	alGetBufferi(pStream->buffer, AL_SIZE, &sizeInBytes);
	alGetBufferi(pStream->buffer, AL_CHANNELS, &channels);
	alGetBufferi(pStream->buffer, AL_BITS, &bits);
	alGetBufferi(pStream->buffer, AL_FREQUENCY, &frequency);

	lengthInSamples = sizeInBytes * 8 / (channels * bits);
	durationInMilliseconds = ((float)lengthInSamples / (float)frequency) * 1000.0f;
	offset_frac = (float)siMilliseconds / durationInMilliseconds;
	byte_offset = offset_frac * sizeInBytes;

	m_hResult = pStream->SetCurrentPosition( byte_offset );
	char* m_pcLastError = LastError( );
}

void COpenALSoundSys::SetStreamUserData( LHSTREAM hS, U32 uiIndex, S32 siValue)
{
}

S32	COpenALSoundSys::GetStreamUserData( LHSTREAM hS, U32 uiIndex)
{
	return 0;
}

// new 2d sound stream functions
void COpenALSoundSys::CloseStream( LHSTREAM hStream )
{
	PauseStream( hStream, 1 );
	for(int i = 0; i < MAX_WAVE_STREAMS; i++)
	{
		if(m_WaveStream[i].GetStream() == hStream)
		{
			m_WaveStream[i].Close();
			break;
		}
	}
	CStream* pStream = ( CStream* )hStream;
	delete pStream;
}

void COpenALSoundSys::StartStream( LHSTREAM hStream )
{
	CStream* pStream = ( CStream* )hStream;
	pStream->Stop( true );
	pStream->Play( );
}

void COpenALSoundSys::PauseStream( LHSTREAM hStream, S32 siOnOff )
{
	CStream* pStream = ( CStream* )hStream;
	if( siOnOff == 1 )
		pStream->Stop( false );
	else
	{
		pStream->Play( );
	}
}

void COpenALSoundSys::ResetStream( LHSTREAM hStream )
{
}

void COpenALSoundSys::SetStreamVolume( LHSTREAM hStream, S32 siVolume )
{
	SetSampleVolume(hStream, siVolume);
}

void COpenALSoundSys::SetStreamPan( LHSTREAM hStream, S32 siPan )
{
	if( hStream != NULL )
		(( CStream* )hStream )->SetPan( siPan );
}

S32	COpenALSoundSys::GetStreamVolume( LHSTREAM hStream )
{
	return 0;
}

S32	COpenALSoundSys::GetStreamPan( LHSTREAM hStream )
{
	return 0;
}

uint32 COpenALSoundSys::GetStreamStatus( LHSTREAM hStream )
{
	if( hStream == NULL )
		return LS_DONE;
	return (( CStream* )hStream )->IsPlaying( ) ? LS_PLAYING : LS_STOPPED;
}

sint32 COpenALSoundSys::GetStreamBufferParam( LHSTREAM hStream, uint32 uiParam )
{
	return 0;
}

void COpenALSoundSys::ClearStreamBuffer( LHSTREAM hStream, bool bClearStreamDataQueue )
{
}

bool COpenALSoundSys::QueueStreamData( LHSTREAM, uint8* pucPCMSoundData, uint uiNumBytes )
{
	return false;
}

sint32 COpenALSoundSys::GetStreamDataQueueSize( LHSTREAM hStream )
{
	return 0;
}

// wave file decompression functons
// As Miles' AIL_decompress_ADPCM: a whole .wav image, which CSoundBuffer::InitFromCompressed parses
// for the lip sync
S32	COpenALSoundSys::DecompressADPCM( LTSOUNDINFO* pInfo, void** ppOutData, U32* puiOutSize )
{
	if (!pInfo || !ppOutData || !puiOutSize || !pInfo->data_ptr || !pInfo->data_len)
		return 0;
	if (pInfo->format != WAVE_FORMAT_IMA_ADPCM || pInfo->channels < 1 || pInfo->channels > 2)
		return 0;

	const uint32 nChannels = (uint32)pInfo->channels;
	const uint32 nBlockAlign = pInfo->block_size;
	uint32 dwSamplesPerBlock = 4 << (nChannels / 2);
	if (nBlockAlign <= nChannels * 4)
		return 0;
	dwSamplesPerBlock = 1 + (nBlockAlign - dwSamplesPerBlock) * 8 / dwSamplesPerBlock;
	uint32 dwSamples = ((pInfo->data_len + nBlockAlign - 1) / nBlockAlign) * dwSamplesPerBlock;

	char* PCM = adpcm_decode_data(pInfo->data_ptr, pInfo->data_len, (int)nChannels,
		dwSamples, (int)nBlockAlign);
	if (!PCM)
		return 0;

	// The fact chunk's count, when it only trims the last block's padding
	if (pInfo->samples < dwSamples && pInfo->samples > dwSamples - dwSamplesPerBlock)
		dwSamples = pInfo->samples;

	const uint32 dwDataSize = dwSamples * 2 * nChannels;
	const uint32 dwFileSize = 46 + dwDataSize;
	uint8* pOut = (uint8*)MemAllocLock(dwFileSize);
	if (!pOut)
	{
		delete [] PCM;
	return 0;
}

	uint8* p = pOut;
	auto put32 = [&p](uint32 v) { p[0] = (uint8)v; p[1] = (uint8)(v >> 8); p[2] = (uint8)(v >> 16); p[3] = (uint8)(v >> 24); p += 4; };
	auto put16 = [&p](uint32 v) { p[0] = (uint8)v; p[1] = (uint8)(v >> 8); p += 2; };
	auto tag = [&p](const char* s) { memcpy(p, s, 4); p += 4; };

	tag("RIFF"); put32(dwFileSize - 8); tag("WAVE");
	tag("fmt "); put32(18);
	put16(WAVE_FORMAT_PCM); put16(nChannels); put32(pInfo->rate);
	put32(pInfo->rate * nChannels * 2); put16(nChannels * 2); put16(16); put16(0);
	tag("data"); put32(dwDataSize);
	memcpy(p, PCM, dwDataSize);
	delete [] PCM;

	*ppOutData = pOut;
	*puiOutSize = dwFileSize;
	return 1;
}

// The same for Miles' AIL_decompress_ASI (MP3). InitFromCompressed passes the start of the file with the
// data chunk's length, so a RIFF image is resolved to its data chunk here
S32	COpenALSoundSys::DecompressASI( void* pInData, U32 uiInSize, char* sFilename_ext, void** ppWav, U32* puiWavSize, LTLENGTHYCB fnCallback )
{
	if (!pInData || !uiInSize || !ppWav || !puiWavSize)
	return 0;

	char* pData = (char*)pInData;
	uint32 dwData = uiInSize;
#ifndef _WIN32	// Windows' decoder takes the RIFF image whole, because it needs its format
	if (uiInSize >= 12 && !memcmp(pData, "RIFF", 4) && !memcmp(pData + 8, "WAVE", 4))
	{
		uint32 dwRiff = 0;
		memcpy(&dwRiff, pData + 4, 4);
		uint32 pos = 12;
		const uint32 end = dwRiff + 8;
		while (pos + 8 <= end)
		{
			uint32 dwLen = 0;
			memcpy(&dwLen, pData + pos + 4, 4);
			if (!memcmp(pData + pos, "data", 4))
			{
				if (dwLen > end - pos - 8)
					dwLen = end - pos - 8;
				pData += pos + 8;
				dwData = dwLen;
				break;
			}
			pos += 8 + dwLen + (dwLen & 1);
		}
	}
#endif

	WAVEFORMATEX wfmt;
	memset(&wfmt, 0, sizeof(wfmt));
	unsigned int dwPCM = 0;
	char* PCM = mpeg3_decode(pData, dwData, &dwPCM, &wfmt);
	if (!PCM)
		return 0;
	if (wfmt.wBitsPerSample != 16 || wfmt.nChannels < 1 || wfmt.nChannels > 2 || !wfmt.nSamplesPerSec)
	{
		delete [] PCM;
		return 0;
	}

	const uint32 nChannels = wfmt.nChannels;
	const uint32 dwDataSize = dwPCM - dwPCM % (2 * nChannels);
	const uint32 dwFileSize = 46 + dwDataSize;
	uint8* pOut = (uint8*)MemAllocLock(dwFileSize);
	if (!pOut)
	{
		delete [] PCM;
		return 0;
	}

	uint8* p = pOut;
	auto put32 = [&p](uint32 v) { p[0] = (uint8)v; p[1] = (uint8)(v >> 8); p[2] = (uint8)(v >> 16); p[3] = (uint8)(v >> 24); p += 4; };
	auto put16 = [&p](uint32 v) { p[0] = (uint8)v; p[1] = (uint8)(v >> 8); p += 2; };
	auto tag = [&p](const char* s) { memcpy(p, s, 4); p += 4; };

	tag("RIFF"); put32(dwFileSize - 8); tag("WAVE");
	tag("fmt "); put32(18);
	put16(WAVE_FORMAT_PCM); put16(nChannels); put32(wfmt.nSamplesPerSec);
	put32(wfmt.nSamplesPerSec * nChannels * 2); put16(nChannels * 2); put16(16); put16(0);
	tag("data"); put32(dwDataSize);
	memcpy(p, PCM, dwDataSize);
	delete [] PCM;

	*ppWav = pOut;
	*puiWavSize = dwFileSize;
	return 1;
}

bool COpenALSoundSys::SetSampleNotify( CSample* pSample, bool bEnable )
{

	return true;
}

sint32 COpenALSoundSys::InitSampleFromAddress( LHSAMPLE hS, void* pStart, uint32 uiLen, void* pWaveFormat, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData )
{
//	LOG_WRITE( g_pLogFile, "InitSampleFromAddress( %x, %x, %d )\n", hS, pStart, uiLen );
	WAVEFORMATEX* cast = (WAVEFORMATEX*)pWaveFormat;
	if( hS == NULL || pStart == NULL || uiLen == 0 || !pWaveFormat )
		return LTFALSE;

	// Modify the pitch.
	WAVEFORMATEX waveFormat = *cast;
	waveFormat.nSamplesPerSec = siPlaybackRate;
	waveFormat.nAvgBytesPerSec = waveFormat.nBlockAlign * waveFormat.nSamplesPerSec;
	CSample* pSample = ( CSample* )hS;
	if( !pSample->Init( m_hResult, NULL, uiLen, false, ( WAVEFORMATEX* )&waveFormat, pFilterData ))
		return LTFALSE;

	pSample->m_pSoundData = (char*)pStart;
	pSample->m_uiSoundDataLen = uiLen;

	if( !pSample->Fill( ))
	{
		pSample->Term( );
		return LTFALSE;
	}

	SetSampleNotify( pSample, true );

	return LTTRUE;
}

sint32 COpenALSoundSys::InitSampleFromFile( LHSAMPLE hS, void* pFile_image, sint32 siBlock, sint32 siPlaybackRate, LTSOUNDFILTERDATA* pFilterData )
{
	if( hS == NULL )
		return LTFALSE;

	CSample* pSample = ( CSample* ) hS;
	WaveFile wave;
	char* PCM;

	bool bSuccess = false;
	unsigned int uncompressedSize;

	uint32 uiWaveFormatSize = 0;
	uint32 uiSampleDataSize = 0;
	uint32 num_fact_samples = 0;

	void* pWaveFormat = NULL;
	void* pSampleData = NULL;

	bSuccess = ParseWaveFile( pFile_image, pWaveFormat, uiWaveFormatSize,
		pSampleData, uiSampleDataSize, num_fact_samples );
	if( !bSuccess )
		return LTFALSE;

	WAVEFORMATEX* pWaveFormatEx = ( WAVEFORMATEX* )pWaveFormat;

	if( pWaveFormatEx->wFormatTag == WAVE_FORMAT_MPEGLAYER3 )
	{
		// The decoder writes the PCM's format, so give it a copy and keep the file's own header
		WAVEFORMATEX pcmFormat = *pWaveFormatEx;
		const uint32 uiHeaderRate = pWaveFormatEx->nSamplesPerSec;
		PCM = mpeg3_decode ((char*)pFile_image, uiSampleDataSize, &uncompressedSize, &pcmFormat);
		if( !PCM )
			return LTFALSE;
		if( siPlaybackRate > 0 && uiHeaderRate != 0 )
			pcmFormat.nSamplesPerSec = ( uint32 )(( double )pcmFormat.nSamplesPerSec * siPlaybackRate / uiHeaderRate + 0.5 );

		if( !pSample->Init( m_hResult, NULL, uncompressedSize, false, &pcmFormat, pFilterData ) )
		{
			delete [] PCM;
			return LTFALSE;
		}

		pSample->m_pSoundData = PCM;
		pSample->m_bAllocatedSoundData = true;
		pSample->m_uiSoundDataLen = uncompressedSize;
		pSample->m_uiFileDataLen = uiSampleDataSize;

		if( !pSample->Fill( ))
		{
			pSample->Term( );
			return LTFALSE;
		}

		// set up new looping, if appropriate
		if  ( !SetSampleNotify( pSample, true ) )
			return LTFALSE;
	}
	else if( pWaveFormatEx->wFormatTag == WAVE_FORMAT_PCM )
	{
		return InitSampleFromAddress(hS, pSampleData, uiSampleDataSize, pWaveFormatEx, siPlaybackRate, pFilterData);
	}
	else if (pWaveFormatEx->wFormatTag == WAVE_FORMAT_IMA_ADPCM)
	{
		uint32 dwSamplesPerBlock = 4 << ( pWaveFormatEx->nChannels / 2 );
		uint32 dwSamples;
		dwSamplesPerBlock = 1 + ( pWaveFormatEx->nBlockAlign - dwSamplesPerBlock ) * 8 / dwSamplesPerBlock;
		dwSamples = (( uiSampleDataSize + pWaveFormatEx->nBlockAlign - 1 ) /
			pWaveFormatEx->nBlockAlign ) * dwSamplesPerBlock;

		PCM = adpcm_decode_data(pSampleData, uiSampleDataSize, pWaveFormatEx->nChannels, dwSamples, pWaveFormatEx->nBlockAlign);
		if (!PCM)
			return LTFALSE;

		pWaveFormatEx->wBitsPerSample = 16;
		if (num_fact_samples < dwSamples && num_fact_samples > dwSamples - dwSamplesPerBlock)
		{
			dwSamples = num_fact_samples;
		}
		const uint32 uiFileDataLen = uiSampleDataSize;
		uiSampleDataSize = dwSamples * 2 * pWaveFormatEx->nChannels;
		pSampleData = PCM;

		if ( !InitSampleFromAddress( hS, pSampleData, uiSampleDataSize, pWaveFormatEx, siPlaybackRate, pFilterData ) )
		{
			delete [] PCM;
			return LTFALSE;
		}
		pSample->m_bAllocatedSoundData = true;
		pSample->m_uiFileDataLen = uiFileDataLen;
	}
	else
	{
		printf("error in InitSampleFromFile - format tag %i not handled yet!\n", pWaveFormatEx->wFormatTag);
		return LTFALSE;
	}

	return LTTRUE;
}

COpenALSoundSys COpenALSoundSys::m_OpenALSoundSys;
const char* COpenALSoundSys::m_pCOpenALSoundSysDesc = "OpenAL Soft";

const char* copenal_GetSoundDesc()
{
	return COpenALSoundSys::m_pCOpenALSoundSysDesc;
}

ILTSoundSys* copenal_MakeSoundSys()
{
	return &COpenALSoundSys::m_OpenALSoundSys;
}

bool copenal_IsSoundSys( ILTSoundSys* pSoundSys )
{
	return pSoundSys == &COpenALSoundSys::m_OpenALSoundSys;
}

void copenal_Update( ILTSoundSys* pSoundSys )
{
	COpenALSoundSys& sys = COpenALSoundSys::m_OpenALSoundSys;
	if( pSoundSys == &sys && sys.alcontext != NULL )
		Output_Update( sys.aldevice );
}

#ifdef _WIN32
// The driver with its output already open, or NULL when the engine should use the DirectSound driver:
// SoundDriver asks for it, OpenAL32.dll isn't there, or no output opens
ILTSoundSys* copenal_OpenSoundSys( )
{
	extern const char* g_CV_SoundDriver;
	if( g_CV_SoundDriver && _stricmp( g_CV_SoundDriver, "DirectSound" ) == 0 )
	{
		dsi_PrintToConsole( "Sound driver: DirectSound, as SoundDriver asks" );
		return NULL;
	}
	if( !openal_RuntimeLoads( ))
	{
		dsi_PrintToConsole( "Sound driver: DirectSound, because OpenAL32.dll does not load" );
		return NULL;
	}
	if( COpenALSoundSys::m_OpenALSoundSys.Startup( ) != LS_OK )
	{
		dsi_PrintToConsole( "Sound driver: DirectSound, because OpenAL has no output" );
		return NULL;
	}
	return &COpenALSoundSys::m_OpenALSoundSys;
}
#endif
