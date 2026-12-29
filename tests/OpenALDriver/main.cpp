// The OpenAL sound driver checked on its output. The driver is compiled in whole, with its device replaced by
// OpenAL Soft's loopback device, so nothing is played and the levels it would send can be read back.
//
//     testOpenALDriver [mp3.wav]
//     testOpenALDriver --device
//
// The calls come in soundinstance.cpp's order, and the expected levels from the volume and pan laws in s_dx8.cpp.
// An MP3 in a .wav, from any LithTech 2 game, adds the MP3 pitch check.
//
// --device plays silence on this machine's real outputs. It moves the driver to another output, reports a changed
// default to it, and checks that the driver comes back with its sounds playing.

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>	// WAVEFORMATEX
#endif

#ifdef _LINUX
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alext.h>
#else
#include <al.h>
#include <alc.h>
#include <alext.h>
#endif

#include "SDL.h"

static const int kRate = 48000;
static ALCdevice* g_pLoopback;
static bool g_bRealDevice;

static ALCdevice* Test_OpenDevice()
{
	if (g_bRealDevice)
		return g_pLoopback = alcOpenDevice(NULL);
	LPALCLOOPBACKOPENDEVICESOFT pOpen = (LPALCLOOPBACKOPENDEVICESOFT)alcGetProcAddress(NULL, "alcLoopbackOpenDeviceSOFT");
	g_pLoopback = pOpen ? pOpen(NULL) : NULL;
	return g_pLoopback;
}

static ALCcontext* Test_CreateContext(ALCdevice* pDevice)
{
	if (g_bRealDevice)
		return alcCreateContext(pDevice, NULL);
	const ALCint aAttrs[] = { ALC_FREQUENCY, kRate, ALC_FORMAT_CHANNELS_SOFT, ALC_STEREO_SOFT,
		ALC_FORMAT_TYPE_SOFT, ALC_FLOAT_SOFT, ALC_HRTF_SOFT, ALC_FALSE, 0 };
	return alcCreateContext(pDevice, aAttrs);
}

// The world outside the driver: the clock, the output and its events. The loopback device has no events, so the
// test plays that part.
static uint32_t g_nTicks;
static ALCint g_nConnected = ALC_TRUE;
static ALCboolean g_bReopenWorks = ALC_TRUE;
static int g_nReopens;
typedef void (ALC_APIENTRY *TestEventFn)(ALCenum, ALCenum, ALCdevice*, ALCsizei, const ALCchar*, void*);
static TestEventFn g_pOnEvent;

static ALCboolean ALC_APIENTRY Test_Reopen(ALCdevice* pDevice, const ALCchar* pName, const ALCint* pAttrs)
{
	g_nReopens++;
	if (g_bRealDevice)
	{
		typedef ALCboolean (ALC_APIENTRY *ReopenFn)(ALCdevice*, const ALCchar*, const ALCint*);
		return ((ReopenFn)alcGetProcAddress(pDevice, "alcReopenDeviceSOFT"))(pDevice, pName, pAttrs);
	}
	if (g_bReopenWorks)
		g_nConnected = ALC_TRUE;
	return g_bReopenWorks;
}
static ALCboolean ALC_APIENTRY Test_EventControl(ALCsizei, const ALCenum*, ALCboolean) { return ALC_TRUE; }
static void ALC_APIENTRY Test_EventCallback(TestEventFn pFn, void*) { g_pOnEvent = pFn; }
static void* Test_GetProc(ALCdevice* pDevice, const ALCchar* pName)
{
	if (strcmp(pName, "alcReopenDeviceSOFT") == 0) return (void*)Test_Reopen;
	if (strcmp(pName, "alcEventControlSOFT") == 0) return (void*)Test_EventControl;
	if (strcmp(pName, "alcEventCallbackSOFT") == 0) return (void*)Test_EventCallback;
	return (void*)alcGetProcAddress(pDevice, pName);
}
static ALCboolean Test_IsExtension(ALCdevice* pDevice, const ALCchar* pName)
{
	if (strcmp(pName, "ALC_SOFT_reopen_device") == 0 || strcmp(pName, "ALC_SOFT_system_events") == 0 ||
		strcmp(pName, "ALC_EXT_disconnect") == 0)
		return ALC_TRUE;
	return alcIsExtensionPresent(pDevice, pName);
}
static void Test_GetIntegerv(ALCdevice* pDevice, ALCenum eParam, ALCsizei nSize, ALCint* pValues)
{
	if (eParam == 0x313 && !g_bRealDevice)
		*pValues = g_nConnected;
	else
		alcGetIntegerv(pDevice, eParam, nSize, pValues);
}
static uint32_t Test_Ticks() { return g_nTicks; }

#ifndef OPENAL_DRIVER_CPP
#define OPENAL_DRIVER_CPP "openal.cpp"
#endif
#define alcOpenDevice(name) Test_OpenDevice()
#define alcCreateContext(device, attrs) Test_CreateContext(device)
#define alcGetProcAddress(device, name) Test_GetProc(device, name)
#define alcIsExtensionPresent(device, name) Test_IsExtension(device, name)
#define alcGetIntegerv(device, param, size, values) Test_GetIntegerv(device, param, size, values)
#define SDL_GetTicks() Test_Ticks()
#include OPENAL_DRIVER_CPP
#undef alcOpenDevice
#undef alcCreateContext
#undef alcGetProcAddress
#undef alcIsExtensionPresent
#undef alcGetIntegerv
#undef SDL_GetTicks
#undef main

// What the driver needs of the engine
int32 g_nSoundDebugLevel = 0;
int32 g_nSoundInBackground = 1;		// This test's window is never in front
int32 g_bLT1Reverb = 0;
const char* g_CV_SoundDriver = NULL;
void dsi_PrintToConsole(const char* pMsg, ...) {}
void* LTMemAlloc(size_t nSize) { return malloc(nSize); }
void LTMemFree(void* pMem) { free(pMem); }

void LTFILTERREVERB::SetParam(const char*, float) {}	// In iltsound.cpp, but the test sets the fields

static int g_nFailed, g_nPassed;

static void Check(bool bOk, const char* pFmt, ...)
{
	va_list args;
	va_start(args, pFmt);
	printf("%s  ", bOk ? "ok  " : "FAIL");
	vprintf(pFmt, args);
	printf("\n");
	va_end(args);
	if (bOk) g_nPassed++; else g_nFailed++;
}

struct Level { double l, r; };	// RMS in decibels below a source at full volume

static const double kAmplitude = 0.5;

// Render fMs of output and measure its last half, past any fade
static Level Render(double fMs)
{
	static LPALCRENDERSAMPLESSOFT pRender = (LPALCRENDERSAMPLESSOFT)alcGetProcAddress(g_pLoopback, "alcRenderSamplesSOFT");
	const int nFrames = (int)(kRate * fMs / 1000.0);
	std::vector<float> out(nFrames * 2);
	pRender(g_pLoopback, out.data(), nFrames);
	double fSum[2] = { 0.0, 0.0 };
	for (int i = nFrames / 2; i < nFrames; i++)
		for (int c = 0; c < 2; c++)
			fSum[c] += (double)out[i * 2 + c] * out[i * 2 + c];
	double fDb[2];
	for (int c = 0; c < 2; c++)
		fDb[c] = 20.0 * log10(sqrt(fSum[c] / (nFrames - nFrames / 2)) / (kAmplitude / sqrt(2.0)) + 1e-9);
	Level lev = { fDb[0], fDb[1] };
	return lev;
}

static bool Near(double a, double b, double fTolerance) { return fabs(a - b) <= fTolerance; }

static WAVEFORMATEX Format(int nChannels)
{
	WAVEFORMATEX fmt;
	memset(&fmt, 0, sizeof(fmt));
	fmt.wFormatTag = WAVE_FORMAT_PCM;
	fmt.nChannels = (uint16)nChannels;
	fmt.nSamplesPerSec = kRate;
	fmt.wBitsPerSample = 16;
	fmt.nBlockAlign = (uint16)(nChannels * 2);
	fmt.nAvgBytesPerSec = kRate * fmt.nBlockAlign;
	return fmt;
}

// A 480 Hz tone. fScale lets a sound carry marked sections.
static void Tone(std::vector<int16>& pcm, double fMs, double fScale)
{
	const int nFrames = (int)(kRate * fMs / 1000.0);
	for (int i = 0; i < nFrames; i++)
		pcm.push_back((int16)(32767.0 * kAmplitude * fScale * sin(2.0 * 3.14159265358979 * 480.0 * i / kRate)));
}

static std::vector<char> WaveFileOf(const std::vector<int16>& pcm)
{
	const WAVEFORMATEX fmt = Format(1);
	const uint32 uiData = (uint32)(pcm.size() * 2), uiFmt = 16, uiRiff = 4 + 8 + uiFmt + 8 + uiData;
	std::vector<char> f;
	auto put = [&](const void* p, size_t n) { f.insert(f.end(), (const char*)p, (const char*)p + n); };
	put("RIFF", 4); put(&uiRiff, 4); put("WAVE", 4);
	put("fmt ", 4); put(&uiFmt, 4); put(&fmt, 16);
	put("data", 4); put(&uiData, 4); put(pcm.data(), uiData);
	return f;
}

// DirectSound's levels, from s_dx8.cpp
static double DirectSoundVolume(int v)
{
	return v <= 1 ? -100.0 : -100.0 + 100.0 * pow((1.0 - 1.0 / v) * 127.0 / 126.0, sqrt(127.0));
}
static double DirectSoundPan(int nPan)
{
	const double d = fabs(nPan - 64.0);
	return d <= 1.0 ? 0.0 : -pow((1.0 - 1.0 / d) * 64.0 / 63.0, 48.0) * 100.0 / 3.0;
}

// Run the driver's update every frame for a stretch of its own clock
static void Frames(ILTSoundSys* pSys, int nMs)
{
	for (int i = 0; i < nMs; i += 10)
	{
		g_nTicks += 10;
		copenal_Update(pSys);
	}
}

// The pitch of what is playing, against the 480 Hz tone's own
static double Pitch()
{
	static LPALCRENDERSAMPLESSOFT pRender = (LPALCRENDERSAMPLESSOFT)alcGetProcAddress(g_pLoopback, "alcRenderSamplesSOFT");
	Render(100.0);		// past the change
	std::vector<float> out(kRate);
	pRender(g_pLoopback, out.data(), kRate / 2);
	double fFirst = -1.0, fLast = 0.0;
	int nCycles = -1;
	for (int i = 1; i < kRate / 2; i++)
	{
		const double a = out[i * 2 - 2] + out[i * 2 - 1], b = out[i * 2] + out[i * 2 + 1];
		if (a >= 0.0 || b < 0.0)
			continue;
		fLast = i - b / (b - a);
		if (nCycles++ < 0)
			fFirst = fLast;
	}
	return nCycles > 0 ? nCycles * kRate / (fLast - fFirst) / 480.0 : 0.0;
}

// The listener's motion and the sound's, each a tenth of the speed of sound, by the formula both libraries
// document: (c - listener) / (c - sound)
static void Doppler(ILTSoundSys* pSys, LHDIGDRIVER hDig, LH3DPOBJECT hListener)
{
	WAVEFORMATEX fmt = Format(1);
	std::vector<int16> tone;
	Tone(tone, 1000.0, 1.0);
	const float v = 34.33f;
	const uint32 uiLen = (uint32)tone.size() * 2;
	pSys->Set3DOrientation(hListener, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
	LH3DSAMPLE h = pSys->Allocate3DSampleHandle(1);
	pSys->Init3DSampleFromAddress(h, tone.data(), uiLen, &fmt, kRate, NULL);
	pSys->Set3DSampleVolume(h, 127);
	pSys->Set3DSampleLoop(h, true);
	pSys->Set3DPosition(h, 0.0f, 0.0f, 500.0f);
	pSys->Start3DSample(h);
	struct { const char* pName; float x, listener[3], sound[3], factor; double fPitch; } aCase[] =
	{
		{ "nothing moves",							0, {0, 0, 0},		{0, 0, 0},	1.0f, 1.0 },
		{ "the player runs toward a sound",			0, {0, 0, v},		{0, 0, 0},	1.0f, 1.1 },
		{ "the player runs away from it",			0, {0, 0, -v},		{0, 0, 0},	1.0f, 0.9 },
		{ "the sound comes toward the player",		0, {0, 0, 0},		{0, 0, -v},	1.0f, 1.0 / 0.9 },
		{ "the sound moves along with the player",	0, {0, 0, v},		{0, 0, v},	1.0f, 1.0 },
		{ "the player runs across it",				0, {v, 0, 0},		{0, 0, 0},	1.0f, 1.0 },
		{ "the player runs right, to a sound there", 500, {v, 0, 0},	{0, 0, 0},	1.0f, 1.1 },
		{ "a Doppler factor of 2",					0, {0, 0, v},		{0, 0, 0},	2.0f, 1.2 },
		{ "a Doppler factor of 0",					0, {0, 0, v},		{0, 0, 0},	0.0f, 1.0 },
		{ "a camera cut, faster than sound",		0, {0, 0, 5000},	{0, 0, 0},	1.0f, 1.0 },
		{ "a sound that jumps, faster than sound",	0, {0, 0, 0},		{0, 0, -5000}, 1.0f, 1.0 },
	};
	for (auto& c : aCase)
	{
		pSys->SetListenerDoppler(hListener, c.factor);
		pSys->Set3DPosition(h, c.x, 0.0f, c.x ? 0.0f : 500.0f);
		pSys->Set3DVelocityVector(hListener, c.listener[0], c.listener[1], c.listener[2]);
		pSys->Set3DVelocityVector(h, c.sound[0], c.sound[1], c.sound[2]);
		const double fPitch = Pitch();
		Check(Near(fPitch, c.fPitch, 0.002), "%s: pitch %.3f (%.3f)", c.pName, fPitch, c.fPitch);
	}
	pSys->Stop3DSample(h);
	pSys->Release3DSampleHandle(h);
	pSys->SetListenerDoppler(hListener, 1.0f);

	pSys->Set3DVelocityVector(hListener, 0.0f, 0.0f, v);
	LHSAMPLE h2D = pSys->AllocateSampleHandle(hDig);
	pSys->InitSampleFromAddress(h2D, tone.data(), uiLen, &fmt, kRate, NULL);
	pSys->SetSampleLoop(h2D, true);
	pSys->SetSampleVolume(h2D, 127);
	pSys->SetSamplePan(h2D, 127);
	pSys->ResumeSample(h2D);
	const double fPitch = Pitch();
	Check(Near(fPitch, 1.0, 0.002), "a 2D sound while the player runs: pitch %.3f", fPitch);
	pSys->StopSample(h2D);
	pSys->ReleaseSampleHandle(h2D);
	pSys->Set3DVelocityVector(hListener, 0.0f, 0.0f, 0.0f);
	Render(200.0);
}

// What a burst of noise leaves behind: its own level, and the tail's at two times 400 ms apart
struct Tail { double fDry, fEarly, fLate; };

static Tail Burst(ILTSoundSys* pSys, LHDIGDRIVER hDig, bool b3D)
{
	WAVEFORMATEX fmt = Format(1);
	std::vector<int16> noise(kRate * 3 / 10);
	uint32_t nSeed = 1;
	for (size_t i = 0; i < noise.size(); i++)
	{
		nSeed = nSeed * 1664525u + 1013904223u;
		noise[i] = (int16)((int)(nSeed >> 17) - 16384);
	}
	const uint32 uiLen = (uint32)(noise.size() * 2);
	LHSAMPLE h = b3D ? (LHSAMPLE)pSys->Allocate3DSampleHandle(1) : pSys->AllocateSampleHandle(hDig);
	if (b3D)
	{
		pSys->Init3DSampleFromAddress(h, noise.data(), uiLen, &fmt, kRate, NULL);
		pSys->Set3DSampleVolume(h, 127);
		pSys->Set3DPosition(h, 0.0f, 0.0f, 500.0f);
		pSys->Set3DSampleLoop(h, false);
		pSys->Start3DSample(h);
	}
	else
	{
		pSys->InitSampleFromAddress(h, noise.data(), uiLen, &fmt, kRate, NULL);
		pSys->SetSampleLoop(h, false);
		pSys->SetSampleVolume(h, 127);
		pSys->ResumeSample(h);
	}
	auto both = [](Level lev) { return 10.0 * log10((pow(10.0, lev.l / 10.0) + pow(10.0, lev.r / 10.0)) / 2.0); };
	Tail t;
	t.fDry = both(Render(280.0));
	Render(220.0);
	t.fEarly = both(Render(400.0));
	t.fLate = both(Render(400.0));
	if (b3D)
	{
		pSys->Stop3DSample(h);
		pSys->Release3DSampleHandle(h);
	}
	else
	{
		pSys->StopSample(h);
		pSys->ReleaseSampleHandle(h);
	}
	Render(9000.0);		// let the room fall silent
	return t;
}

static void RoomFilters(ILTSoundSys* pSys, LHDIGDRIVER hDig)
{
	LTFILTERREVERB f;
	f.uiFilterParamFlags = (1 << 14) - 1 - SET_REVERB_ENVIRONMENT;	// as NOLF2's filters: all but the environment
	f.lEnvironment = 0;
	f.lRoom = 0; f.lRoomHF = 0; f.fRoomRolloffFactor = 0.0f;
	f.fDecayTime = 2.0f; f.fDecayHFRatio = 1.0f;
	f.lReflections = -10000; f.fReflectionsDelay = 0.007f;
	f.lReverb = 0; f.fReverbDelay = 0.011f;
	f.fDiffusion = 1.0f; f.fSize = 7.5f; f.fAirAbsorptionHF = 0.0f; f.lDirect = 0;
	LTSOUNDFILTERDATA data = { true, FilterReverb, &f };

	Check(pSys->SupportsEAX20Filter(), "room filters are supported");
	const Tail none = Burst(pSys, hDig, true);
	Check(none.fEarly < -90.0, "no filter: no tail");

	alGetError();
	pSys->SetEAX20Filter(true, &data);
	const Tail room = Burst(pSys, hDig, true);
	Check(room.fEarly > -50.0, "a filter: a tail at %.1f dB", room.fEarly);
	Check(Near(room.fEarly - room.fLate, 12.0, 1.0), "a decay time of 2 s: the tail falls %.1f dB in 0.4 s (12)", room.fEarly - room.fLate);
	const Tail flat = Burst(pSys, hDig, false);
	Check(flat.fEarly < -90.0, "a 2D sound has no tail");

	f.lRoom = -1000;
	pSys->SetEAX20Filter(true, &data);
	Tail t = Burst(pSys, hDig, true);
	Check(Near(t.fEarly - room.fEarly, -10.0, 0.2), "Room -1000: the tail is %.2f dB lower", room.fEarly - t.fEarly);
	f.lRoom = 0; f.lReverb = -600;
	pSys->SetEAX20Filter(true, &data);
	t = Burst(pSys, hDig, true);
	Check(Near(t.fEarly - room.fEarly, -6.0, 0.2), "Reverb -600: the tail is %.2f dB lower", room.fEarly - t.fEarly);

	f.lReverb = 0; f.lRoom = -10000; f.lDirect = -600;
	pSys->SetEAX20Filter(true, &data);
	t = Burst(pSys, hDig, true);
	Check(Near(t.fDry - none.fDry, -6.0, 0.1) && t.fEarly < -90.0, "Direct -600 and no room: the sound itself is %.2f dB lower", none.fDry - t.fDry);

	// The ends of what NOLF2's filters ask for, each at or past an EFX limit
	f.lRoom = 0; f.lRoomHF = -4000; f.fDecayTime = 0.1f; f.fDecayHFRatio = 0.1f; f.lReflections = 1000;
	f.fReflectionsDelay = 0.3f; f.lReverb = 774; f.fReverbDelay = 0.1f; f.fDiffusion = 0.27f; f.fSize = 100.0f; f.fAirAbsorptionHF = -100.0f;
	pSys->SetEAX20Filter(true, &data);
	Check(alGetError() == AL_NO_ERROR, "NOLF2's extremes are all accepted");

	pSys->SetEAX20Filter(false, &data);
	t = Burst(pSys, hDig, true);
	Check(t.fEarly < -90.0 && Near(t.fDry, none.fDry, 0.01), "the filter off: no tail, and the sound at its own level");
}

// LT1's reverb, and what its 3D channels cost a sound
static void LT1Reverb(ILTSoundSys* pSys, LHDIGDRIVER hDig, LH3DPOBJECT hListener)
{
	printf("-- LT1's reverb: 3D sounds at a 2D sound's level\n");
	WAVEFORMATEX fmt = Format(1);
	std::vector<int16> tone;
	Tone(tone, 1000.0, 1.0);
	pSys->Set3DOrientation(hListener, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
	LH3DSAMPLE h = pSys->Allocate3DSampleHandle(1);
	pSys->Init3DSampleFromAddress(h, tone.data(), (uint32)(tone.size() * 2), &fmt, kRate, NULL);
	pSys->Set3DSampleVolume(h, 127);
	pSys->Set3DSampleLoop(h, true);
	pSys->Set3DPosition(h, 0.0f, 0.0f, 50.0f);
	pSys->Start3DSample(h);

	auto nearer = [](Level lev) { return lev.l > lev.r ? lev.l : lev.r; };
	Render(100.0);
	const double fPlain = nearer(Render(100.0));
	Check(Near(fPlain, -4.5, 0.05), "without it, a sound ahead keeps OpenAL Soft's level (%.2f dB)", fPlain);

	g_bLT1Reverb = 1;
	double fWorst = 0.0;
	int nPlaces = 0;
	for (int nPitch = -90; nPitch <= 90; nPitch += 15)
		for (int nYaw = 0; nYaw < 360; nYaw += 15, nPlaces++)
		{
			const double y = nYaw * 0.0174532925, p = nPitch * 0.0174532925;
			pSys->Set3DPosition(h, (float)(50 * sin(y) * cos(p)), (float)(50 * sin(p)), (float)(50 * cos(y) * cos(p)));
			Render(40.0);
			const double fNear = nearer(Render(40.0));
			if (fabs(fNear) > fabs(fWorst))
				fWorst = fNear;
		}
	Check(fabs(fWorst) < 0.1, "the nearer channel is at full volume in %d places (worst %.3f dB)", nPlaces, fWorst);

	pSys->Set3DPosition(h, 0.0f, 0.0f, 0.0f);
	Render(40.0);
	const double fAt = nearer(Render(40.0));
	Check(Near(fAt, 0.0, 0.1), "and at the listener (%.2f dB)", fAt);

	// The engine leaves a sound that hasn't moved alone while the player turns
	pSys->Set3DPosition(h, 30.0f, -20.0f, 40.0f);
	fWorst = 0.0;
	for (int nYaw = 0; nYaw < 360; nYaw += 20)
	{
		const float y = nYaw * 0.0174532925f, p = 0.5f;
		pSys->Set3DOrientation(hListener, sinf(y) * cosf(p), -sinf(p), cosf(y) * cosf(p), sinf(y) * sinf(p), cosf(p), cosf(y) * sinf(p));
		Render(40.0);
		const double fNear = nearer(Render(40.0));
		if (fabs(fNear) > fabs(fWorst))
			fWorst = fNear;
	}
	Check(fabs(fWorst) < 0.1, "and while the listener turns, looking down (worst %.3f dB)", fWorst);
	pSys->Stop3DSample(h);
	pSys->Release3DSampleHandle(h);
	Check(g_3DSamples.empty(), "a released sound is forgotten");
	pSys->Set3DOrientation(hListener, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);

	printf("-- LT1's reverb: its volume\n");
	char szRoom[] = "EAX environment selection", szVolume[] = "EAX effect volume", szDecay[] = "EAX decay time";
	int32 nHall = 7;
	float fDecay = 2.2f;
	auto tail = [&](float fVolume) {
		pSys->Set3DProviderPreference(1, szRoom, &nHall);
		pSys->Set3DProviderPreference(1, szVolume, &fVolume);
		pSys->Set3DProviderPreference(1, szDecay, &fDecay);
		return Burst(pSys, hDig, true).fEarly;
	};
	const double fHalf = tail(0.5f), fTenth = tail(0.1f), fFull = tail(1.0f), fOff = tail(0.0f);
	Check(fHalf > -50.0 && fOff < -90.0, "a concert hall at its default volume: a tail at %.1f dB, and none at 0", fHalf);
	Check(Near(fTenth - fHalf, -13.98, 0.2), "a fifth of the default is %.2f dB lower", fHalf - fTenth);
	Check(Near(fFull - fHalf, 6.02, 0.2), "twice the default is %.2f dB higher", fFull - fHalf);
	tail(0.0f);

	printf("-- LT2's reverb: the room's own strength, and NOLF's six\n");
	char szRoomType[] = "Room type";
	auto roomTail = [&](int32 nRoom, float fVolume) {
		pSys->Set3DProviderPreference(1, szVolume, &fVolume);
		pSys->Set3DProviderPreference(1, szRoomType, &nRoom);
		return Burst(pSys, hDig, true).fEarly;
	};
	const double fRoom = roomTail(7, 1.0f);
	fDecay = g_aEaxEnvironments[7].flDecayTime;
	const double fDesigned = tail(g_aEaxDefaultVolumes[7]);
	Check(Near(fRoom, fDesigned, 0.1), "1 is the concert hall as designed (%.2f dB, against %.2f)", fRoom, fDesigned);
	const struct { float fLevel; double fDb; } aLevels[] = { { 0.3f, -10.46 }, { 0.6f, -4.44 }, { 1.25f, 1.94 }, { 1.5f, 3.52 } };
	for (const auto& level : aLevels)
	{
		const double fDb = roomTail(7, level.fLevel) - fRoom;
		Check(Near(fDb, level.fDb, 0.2), "%.2f is %+.2f dB", level.fLevel, fDb);
	}
	const double fSilent = roomTail(7, 0.0f);
	Check(fSilent < -90.0, "0 is silent (%.1f dB)", fSilent);
	int32 nRoomEnvironment = 0;
	pSys->Set3DProviderPreference(1, szRoom, &nRoomEnvironment);
	g_bLT1Reverb = 0;
}

static int DeviceTest()
{
	g_bRealDevice = true;
	ILTSoundSys* pSys = copenal_MakeSoundSys();
	pSys->Init();
	if (pSys->Startup() != 0 || !g_pLoopback)
	{
		printf("SKIP: no output device\n");
		return 77;
	}
	typedef ALCboolean (ALC_APIENTRY *ReopenFn)(ALCdevice*, const ALCchar*, const ALCint*);
	ReopenFn pReopen = (ReopenFn)alcGetProcAddress(g_pLoopback, "alcReopenDeviceSOFT");
	const std::string sDefault = alcGetString(g_pLoopback, ALC_ALL_DEVICES_SPECIFIER);
	std::string sOther;
	for (const ALCchar* p = alcGetString(NULL, ALC_ALL_DEVICES_SPECIFIER); p && *p; p += strlen(p) + 1)
		if (sDefault != p && (sOther.empty() || strstr(p, "Virtual")))
			sOther = p;
	printf("-- a real output: '%s', and '%s'\n", sDefault.c_str(), sOther.c_str());
	Check(alGetEnumValue("AL_STOP_SOURCES_ON_DISCONNECT_SOFT") == 0x19AB && !alIsEnabled(0x19AB), "a lost output will not stop the sounds");
	typedef ALCenum (ALC_APIENTRY *EventSupportedFn)(ALCenum, ALCenum);
	EventSupportedFn pSupported = (EventSupportedFn)alcGetProcAddress(NULL, "alcEventIsSupportedSOFT");
	Check(pSupported && pSupported(0x19D6, 0x19D4) == 0x19D9, "this system reports a changed default output");
	if (!pReopen || sOther.empty())
	{
		printf("SKIP: one output, or no reopening\n");
		return 77;
	}

	WAVEFORMATEX fmt = Format(1);
	std::vector<int16> tone;
	Tone(tone, 5000.0, 1.0);
	LHDIGDRIVER hDig = NULL;
	pSys->WaveOutOpen(&hDig, NULL, 0, NULL);
	CSample* aSamples[2];
	for (int i = 0; i < 2; i++)
	{
		aSamples[i] = (CSample*)pSys->AllocateSampleHandle(hDig);
		pSys->InitSampleFromAddress(aSamples[i], tone.data(), (uint32)(tone.size() * 2), &fmt, kRate, NULL);
		pSys->SetSampleLoop(aSamples[i], i == 1);
		pSys->SetSampleVolume(aSamples[i], 1);		// silent
		pSys->ResumeSample(aSamples[i]);
	}
	ALfloat aBefore[2], aAfter[2], aLater[2];
	auto offsets = [&](ALfloat* p) { for (int i = 0; i < 2; i++) alGetSourcef(aSamples[i]->source, AL_SEC_OFFSET, &p[i]); };
	SDL_Delay(500);

	Check(pReopen(g_pLoopback, sOther.c_str(), NULL) != ALC_FALSE && sOther == alcGetString(g_pLoopback, ALC_ALL_DEVICES_SPECIFIER), "moved to the other output");
	SDL_Delay(300);
	offsets(aBefore);
	g_nReopens = 0;
	g_pOnEvent(0x19D6, 0x19D4, NULL, 0, "", NULL);
	const Uint32 dwStart = SDL_GetTicks();
	Frames(pSys, 300);
	const Uint32 dwTook = SDL_GetTicks() - dwStart;
	offsets(aAfter);
	SDL_Delay(300);
	offsets(aLater);
	Check(g_nReopens == 1 && sDefault == alcGetString(g_pLoopback, ALC_ALL_DEVICES_SPECIFIER), "a changed default moves the driver to it, once, in %u ms", (unsigned)dwTook);
	for (int i = 0; i < 2; i++)
		Check(pSys->GetSampleStatus(aSamples[i]) == LS_PLAYING && aAfter[i] >= aBefore[i] && aAfter[i] < aBefore[i] + 1.0f && aLater[i] > aAfter[i] + 0.1f,
			"%s sound plays on: %.2f s before, %.2f s after, %.2f s a little later", i ? "a looping" : "a single", aBefore[i], aAfter[i], aLater[i]);
	pSys->Shutdown();
	printf("passed %d, failed %d\n", g_nPassed, g_nFailed);
	return g_nFailed ? 1 : 0;
}

int main(int argc, char** argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);	// A pipe can lose the buffered lines on Windows

	if (argc > 1 && strcmp(argv[1], "--device") == 0)
		return DeviceTest();

	if (!alcIsExtensionPresent(NULL, "ALC_SOFT_loopback"))
	{
		printf("SKIP: this OpenAL has no loopback device\n");
		return 77;
	}

	ILTSoundSys* pSys = copenal_MakeSoundSys();
	pSys->Init();
	pSys->Startup();
	LHDIGDRIVER hDig = NULL;
	pSys->WaveOutOpen(&hDig, NULL, 0, NULL);
	LH3DPOBJECT hListener = pSys->Open3DListener(1);
	pSys->Set3DPosition(hListener, 0.0f, 0.0f, 0.0f);

	WAVEFORMATEX fmt = Format(1);
	std::vector<int16> tone;
	Tone(tone, 1000.0, 1.0);
	const uint32 uiTone = (uint32)(tone.size() * 2);

	printf("-- where a 3D sound starts\n");
	// Placed once, before it starts, as the engine does when nothing moves.
	// The listener looks along each axis in turn, so a mirrored frame shows.
	static const struct { float face[3], right[3]; const char* pName; } aLook[] = {
		{ { 0, 0, 1 }, { 1, 0, 0 }, "+z" }, { { 1, 0, 0 }, { 0, 0, -1 }, "+x" },
		{ { 0, 0, -1 }, { -1, 0, 0 }, "-z" }, { { -1, 0, 0 }, { 0, 0, 1 }, "-x" } };
	for (int i = 0; i < 4; i++)
	{
		pSys->Set3DOrientation(hListener, aLook[i].face[0], aLook[i].face[1], aLook[i].face[2], 0.0f, 1.0f, 0.0f);
		for (int nSide = -1; nSide <= 1; nSide += 2)
		{
			LH3DSAMPLE h = pSys->Allocate3DSampleHandle(1);
			pSys->Init3DSampleFromAddress(h, tone.data(), uiTone, &fmt, kRate, NULL);
			pSys->Set3DSampleDistances(h, 3000.0f, 500.0f);
			pSys->Set3DSampleVolume(h, 127);
			const float d = 2500.0f * nSide;
			pSys->Set3DPosition(h, aLook[i].right[0] * d, aLook[i].right[1] * d, aLook[i].right[2] * d);
			pSys->Set3DSampleLoop(h, false);
			pSys->Start3DSample(h);
			const Level lev = Render(200.0);
			const double fNear = nSide > 0 ? lev.r : lev.l, fFar = nSide > 0 ? lev.l : lev.r;
			Check(fNear > -1.0 && fFar < -20.0, "looking %s, sound to the %-5s left %7.2f dB, right %7.2f dB",
				aLook[i].pName, nSide > 0 ? "right" : "left", lev.l, lev.r);
			pSys->Stop3DSample(h);
			pSys->Release3DSampleHandle(h);
		}
	}

	// The listener still looks along -x, which the pan doesn't depend on
	printf("-- pan, 2D sounds and streams\n");
	static const int aPans[] = { 0, 16, 32, 48, 64, 80, 96, 112, 128 };
	std::vector<char> wave = WaveFileOf(tone);
	char szName[] = "test";
	for (int nStream = 0; nStream < 2; nStream++)
	{
		for (size_t i = 0; i < sizeof(aPans) / sizeof(aPans[0]); i++)
		{
			const int nPan = aPans[i];
			Level lev;
			if (nStream)
			{
				LHSTREAM h = pSys->OpenStream(szName, 0, hDig, wave.data(), (S32)wave.size());
				pSys->SetStreamPan(h, 64);
				pSys->SetStreamVolume(h, 127);
				pSys->SetStreamPan(h, nPan);
				pSys->StartStream(h);
				lev = Render(200.0);
				pSys->CloseStream(h);
			}
			else
			{
				LHSAMPLE h = pSys->AllocateSampleHandle(hDig);
				pSys->InitSampleFromAddress(h, tone.data(), uiTone, &fmt, kRate, NULL);
				pSys->SetSamplePan(h, 64);
				pSys->SetSampleVolume(h, 127);
				pSys->SetSampleMsPosition(h, 0);
				pSys->ResumeSample(h);
				Render(100.0);
				pSys->SetSamplePan(h, nPan);	// while it plays, as a moving sound's changes
				lev = Render(200.0);
				pSys->StopSample(h);
				pSys->ReleaseSampleHandle(h);
			}
			const double fWantL = nPan > 64 ? DirectSoundPan(nPan) : 0.0;
			const double fWantR = nPan < 64 ? DirectSoundPan(nPan) : 0.0;
			Check(Near(lev.l, fWantL, 0.3) && Near(lev.r, fWantR, 0.3),
				"%s pan %3d: left %7.2f (want %7.2f), right %7.2f (want %7.2f)",
				nStream ? "stream" : "2D    ", nPan, lev.l, fWantL, lev.r, fWantR);
		}
	}

	printf("-- volume\n");
	static const int aVolumes[] = { 127, 100, 64, 32, 20, 1 };
	for (size_t i = 0; i < sizeof(aVolumes) / sizeof(aVolumes[0]); i++)
	{
		LHSAMPLE h = pSys->AllocateSampleHandle(hDig);
		pSys->InitSampleFromAddress(h, tone.data(), uiTone, &fmt, kRate, NULL);
		pSys->SetSampleVolume(h, aVolumes[i]);
		pSys->ResumeSample(h);
		const Level lev = Render(200.0);
		const double fWant = DirectSoundVolume(aVolumes[i]);
		Check(fWant <= -99.0 ? lev.l < -90.0 : Near(lev.l, fWant, 0.3), "volume %3d: %7.2f dB (want %7.2f)",
			aVolumes[i], lev.l, fWant);
		pSys->StopSample(h);
		pSys->ReleaseSampleHandle(h);
	}

	printf("-- loops\n");
	{
		std::vector<int16> shortTone;
		Tone(shortTone, 200.0, 1.0);
		std::vector<char> shortWave = WaveFileOf(shortTone);
		LHSTREAM h = pSys->OpenStream(szName, 0, hDig, shortWave.data(), (S32)shortWave.size());
		pSys->SetStreamLoop(h, true);
		pSys->SetStreamVolume(h, 127);
		pSys->StartStream(h);
		Render(1000.0);
		Level lev = Render(100.0);
		Check(Near(lev.l, 0.0, 0.5) && pSys->GetStreamStatus(h) == LS_PLAYING,
			"a 200 ms looping stream still plays after 1 s: %.2f dB, status %u", lev.l, (unsigned)pSys->GetStreamStatus(h));
		pSys->SetStreamLoop(h, false);
		Render(400.0);
		Check(pSys->GetStreamStatus(h) == LS_STOPPED, "and stops once its loop is ended: status %u", (unsigned)pSys->GetStreamStatus(h));
		pSys->CloseStream(h);
	}
	for (int n3D = 0; n3D < 2; n3D++)
	{
		// An intro at 0 dB, a loop at -12 and a tail at -24, 200 ms each
		std::vector<int16> marked;
		Tone(marked, 200.0, 1.0);
		Tone(marked, 200.0, pow(10.0, -12.0 / 20.0));
		Tone(marked, 200.0, pow(10.0, -24.0 / 20.0));
		const uint32 uiLen = (uint32)(marked.size() * 2);
		const S32 nPos1 = (S32)(uiLen / 3), nPos2 = (S32)(uiLen / 3 * 2);
		const char* pKind = n3D ? "3D" : "2D";
		pSys->Set3DOrientation(hListener, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
		void* h = n3D ? (void*)pSys->Allocate3DSampleHandle(1) : (void*)pSys->AllocateSampleHandle(hDig);
		if (n3D)
		{
			pSys->Init3DSampleFromAddress(h, marked.data(), uiLen, &fmt, kRate, NULL);
			pSys->Set3DSampleVolume(h, 127);
			pSys->Set3DPosition(h, 100.0f, 0.0f, 0.0f);
			pSys->Set3DSampleLoopBlock(h, nPos1, nPos2, true);
			pSys->Set3DSampleLoop(h, true);
			pSys->Start3DSample(h);
		}
		else
		{
			pSys->InitSampleFromAddress(h, marked.data(), uiLen, &fmt, kRate, NULL);
			pSys->SetSampleLoopBlock(h, nPos1, nPos2, true);
			pSys->SetSampleLoop(h, true);
			pSys->SetSampleVolume(h, 127);
			pSys->SetSampleMsPosition(h, 0);
			pSys->ResumeSample(h);
		}
		const Level intro = Render(180.0);
		Render(420.0);
		bool bLoops = true;
		double fWorst = -12.0;
		for (int i = 0; i < 20; i++)
		{
			const Level lev = Render(50.0);
			if (!Near(lev.r, -12.0, 1.0)) { bLoops = false; fWorst = lev.r; }
		}
		Check(Near(intro.r, 0.0, 1.0) && bLoops, "%s: the intro once (%.2f dB), then only the marked loop (%.2f dB)", pKind, intro.r, fWorst);
		if (n3D)
		{
			pSys->Set3DSampleLoopBlock(h, 0, -1, false);
			pSys->Set3DSampleLoop(h, false);
		}
		else
		{
			pSys->SetSampleLoopBlock(h, 0, -1, false);
			pSys->SetSampleLoop(h, false);
		}
		bool bTail = false;
		for (int i = 0; i < 10; i++)
			bTail |= Near(Render(50.0).r, -24.0, 1.0);
		const uint32 uiStatus = n3D ? pSys->Get3DSampleStatus(h) : pSys->GetSampleStatus(h);
		Check(bTail && uiStatus != LS_PLAYING, "%s: ending the loop plays the tail (%s) and stops (status %u)", pKind, bTail ? "heard" : "not heard", (unsigned)uiStatus);
		if (n3D) { pSys->Stop3DSample(h); pSys->Release3DSampleHandle(h); }
		else { pSys->StopSample(h); pSys->ReleaseSampleHandle(h); }
	}

	printf("-- pitch\n");
	{
		// Twice the rate is half the length, so 1 s has ended by 600 ms
		LHSTREAM h = pSys->OpenStream(szName, 0, hDig, wave.data(), (S32)wave.size());
		pSys->SetStreamPlaybackRate(h, kRate * 2);
		pSys->SetStreamVolume(h, 127);
		pSys->StartStream(h);
		const Level lev = Render(400.0);
		Render(200.0);
		Check(Near(lev.l, 0.0, 0.5) && pSys->GetStreamStatus(h) != LS_PLAYING, "a stream at twice its rate ends in half its time");
		pSys->CloseStream(h);
	}
	if (argc > 1)
	{
		std::vector<char> mp3;
		if (FILE* fp = fopen(argv[1], "rb"))
		{
			char buf[4096];
			size_t n;
			while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) mp3.insert(mp3.end(), buf, buf + n);
			fclose(fp);
		}
		void* pFmt = NULL; void* pData = NULL; uint32 uiFmt = 0, uiData = 0, uiFact = 0;
		if (mp3.empty() || !ParseWaveFile(mp3.data(), pFmt, uiFmt, pData, uiData, uiFact) || ((WAVEFORMATEX*)pFmt)->wFormatTag != WAVE_FORMAT_MPEGLAYER3)
			Check(false, "%s is not an MP3 in a .wav", argv[1]);
		else
		{
			// The same file image each time, as the engine keeps one
			const int nRate = (int)((WAVEFORMATEX*)pFmt)->nSamplesPerSec;
			double fMs[3];
			for (int i = 0; i < 3; i++)
			{
				LHSAMPLE h = pSys->AllocateSampleHandle(hDig);
				pSys->InitSampleFromFile(h, mp3.data(), 0, i == 1 ? nRate * 2 : nRate, NULL);
				pSys->SetSampleVolume(h, 127);
				pSys->ResumeSample(h);
				fMs[i] = 0.0;
				while (pSys->GetSampleStatus(h) == LS_PLAYING && fMs[i] < 60000.0) { Render(10.0); fMs[i] += 10.0; }
				pSys->ReleaseSampleHandle(h);
			}
			Check(fMs[0] > 100.0 && Near(fMs[1], fMs[0] / 2.0, 20.0) && Near(fMs[2], fMs[0], 10.0),
				"MP3: %.0f ms as recorded, %.0f ms at twice the rate, %.0f ms as recorded again", fMs[0], fMs[1], fMs[2]);

			// As InitFromCompressed asks for it, with the whole file and the data chunk's length
			char szExt[] = ".mp3";
			void* pWav = NULL;
			uint32 uiWav = 0;
			double fDecoded = 0.0;
			if (pSys->DecompressASI(mp3.data(), uiData, szExt, &pWav, &uiWav, NULL) && uiWav > 46)
			{
				const WAVEFORMATEX* pPcm = (const WAVEFORMATEX*)((const char*)pWav + 20);
				fDecoded = (uiWav - 46) * 1000.0 / (pPcm->nSamplesPerSec * pPcm->nChannels * 2.0);
				pSys->MemFreeLock(pWav);
			}
			Check(Near(fDecoded, fMs[0], 30.0), "MP3: decoded whole for NOLF2's lip sync, %.0f ms", fDecoded);
		}
	}

	printf("-- Doppler\n");
	Doppler(pSys, hDig, hListener);

	LT1Reverb(pSys, hDig, hListener);

	printf("-- room filters (EAX 2.0)\n");
	RoomFilters(pSys, hDig);

	printf("-- the output and the window\n");
	{
		LHSAMPLE h = pSys->AllocateSampleHandle(hDig);
		pSys->InitSampleFromAddress(h, tone.data(), uiTone, &fmt, kRate, NULL);
		pSys->SetSampleLoop(h, true);
		pSys->SetSampleVolume(h, 127);
		pSys->ResumeSample(h);

		g_nSoundInBackground = 0;
		Frames(pSys, 10);
		Level lev = Render(200.0);
		Check(lev.l < -90.0 && pSys->GetSampleStatus(h) == LS_PLAYING, "another window in front: silent, and still playing");
		g_nSoundInBackground = 1;
		Frames(pSys, 10);
		lev = Render(200.0);
		Check(Near(lev.l, 0.0, 0.1), "SoundInBackground 1: heard again (%.2f dB)", lev.l);

		Frames(pSys, 5000);
		Check(g_nReopens == 0, "nothing changed: the output is left alone");
		for (int i = 0; i < 3; i++)
			g_pOnEvent(0x19D6, 0x19D4, NULL, 0, "", NULL);
		g_pOnEvent(0x19D6, 0x19D5, NULL, 0, "", NULL);
		Frames(pSys, 5000);
		Check(g_nReopens == 1, "a new default output, reported three times: moved once (%d)", g_nReopens);
		g_pOnEvent(0x19D6, 0x19D5, NULL, 0, "", NULL);
		Frames(pSys, 5000);
		Check(g_nReopens == 1, "a new default microphone: not moved");

		g_nReopens = 0;
		g_bReopenWorks = ALC_FALSE;
		g_pOnEvent(0x19D6, 0x19D4, NULL, 0, "", NULL);
		Frames(pSys, 20000);
		Check(g_nReopens == 5, "a new output that does not open, the old one playing: gives up after 5 tries (%d)", g_nReopens);

		g_nReopens = 0;
		g_nConnected = ALC_FALSE;
		Frames(pSys, 20000);
		Check(g_nReopens >= 19 && g_nReopens <= 21, "no output left: tries once a second (%d in 20 s)", g_nReopens);
		g_bReopenWorks = ALC_TRUE;
		g_nReopens = 0;
		Frames(pSys, 5000);
		lev = Render(200.0);
		Check(g_nReopens == 1 && Near(lev.l, 0.0, 0.1), "an output again: moved to it, the sound still playing (%.2f dB)", lev.l);
		pSys->StopSample(h);
		pSys->ReleaseSampleHandle(h);
	}

	pSys->Shutdown();
	Check(g_pOnEvent == NULL, "shut down: no longer listening for events");
	printf("passed %d, failed %d\n", g_nPassed, g_nFailed);
	return g_nFailed ? 1 : 0;
}
