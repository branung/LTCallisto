// MP3 to 16-bit PCM through Windows' ACM for the OpenAL driver, as the DirectSound driver decodes it.
// It's apart from openal.cpp because msacm.h and the engine's types collide, and the driver's questions to Windows
// are here for the same reason.
#ifdef _WIN32
#include <windows.h>
#include <mmreg.h>
#include <msacm.h>
#include <cstring>
#include <vector>

// Whether the window in front belongs to this game, which is DirectSound's rule for whether it's heard
bool openal_WindowInFront()
{
	DWORD nPid = 0;
	if (HWND hWnd = GetForegroundWindow())
		GetWindowThreadProcessId(hWnd, &nPid);
	return nPid == GetCurrentProcessId();
}

// OpenAL32.dll loads on its first call, which is an exception when the DLL is missing, so ask before that
bool openal_RuntimeLoads()
{
	static const HMODULE hModule = LoadLibraryA("OpenAL32.dll");
	return hModule != NULL;
}

// p is a whole WAV file in memory, or bare MPEG frames that pWaveFormatEx describes.
// Returns the sound as 16-bit PCM allocated with new[], or NULL when no codec decodes it.
char* openal_AcmDecodeMp3(const char* p, unsigned int length, const void* pWaveFormatEx,
	unsigned short* pnChannels, unsigned long* pnRate, unsigned int* pnOutLen)
{
	const BYTE* pData = (const BYTE*)p;
	DWORD uiData = length;
	MPEGLAYER3WAVEFORMAT mp3;
	memset(&mp3, 0, sizeof(mp3));
	bool bHaveFmt = false;

	if (!p || !pWaveFormatEx || length < 4)
		return NULL;

	if (length >= 12 && memcmp(p, "RIFF", 4) == 0 && memcmp(p + 8, "WAVE", 4) == 0)
	{
		const BYTE* pCur = (const BYTE*)p + 12;
		const BYTE* pEnd = (const BYTE*)p + 8 + *(const DWORD*)(p + 4);
		pData = NULL;
		while (pCur + 8 <= pEnd)
		{
			const DWORD uiId = *(const DWORD*)pCur;
			const DWORD uiSize = *(const DWORD*)(pCur + 4);
			if (uiId == 0x20746d66)			// 'fmt '
			{
				memcpy(&mp3, pCur + 8, uiSize < sizeof(mp3) ? uiSize : sizeof(mp3));
				bHaveFmt = true;
			}
			else if (uiId == 0x61746164)	// 'data'
			{
				pData = pCur + 8;
				uiData = (pData + uiSize <= pEnd) ? uiSize : (DWORD)(pEnd - pData);
			}
			pCur += 8 + uiSize + (uiSize & 1);
		}
		if (!pData)
			return NULL;
	}

	if (!bHaveFmt)
		memcpy(&mp3.wfx, pWaveFormatEx, sizeof(WAVEFORMATEX));
	if (!bHaveFmt || mp3.wfx.cbSize < MPEGLAYER3_WFX_EXTRA_BYTES)
	{
		mp3.wfx.cbSize = MPEGLAYER3_WFX_EXTRA_BYTES;
		mp3.wID = MPEGLAYER3_ID_MPEG;
		mp3.fdwFlags = MPEGLAYER3_FLAG_PADDING_OFF;
		mp3.nBlockSize = mp3.wfx.nBlockAlign ? mp3.wfx.nBlockAlign : 1;
		mp3.nFramesPerBlock = 1;
		mp3.nCodecDelay = 1393;
	}
	mp3.wfx.wFormatTag = WAVE_FORMAT_MPEGLAYER3;

	WAVEFORMATEX pcm;
	memset(&pcm, 0, sizeof(pcm));
	pcm.wFormatTag = WAVE_FORMAT_PCM;
	pcm.nChannels = mp3.wfx.nChannels;
	pcm.nSamplesPerSec = mp3.wfx.nSamplesPerSec;
	pcm.wBitsPerSample = 16;
	pcm.nBlockAlign = (WORD)(pcm.nChannels * 2);
	pcm.nAvgBytesPerSec = pcm.nSamplesPerSec * pcm.nBlockAlign;

	HACMSTREAM hStream = NULL;
	if (acmStreamOpen(&hStream, NULL, &mp3.wfx, &pcm, NULL, 0, 0, ACM_STREAMOPENF_NONREALTIME) != 0)
		return NULL;

	// The codec can stop short of the end of its input, so feed it until it takes nothing more
	std::vector<char> out;
	std::vector<char> chunk(64 * 1024);
	DWORD uiDone = 0;
	DWORD dwFlags = ACM_STREAMCONVERTF_START;
	while (uiDone < uiData)
	{
		ACMSTREAMHEADER hdr;
		memset(&hdr, 0, sizeof(hdr));
		hdr.cbStruct = sizeof(hdr);
		hdr.pbSrc = (LPBYTE)(pData + uiDone);
		hdr.cbSrcLength = uiData - uiDone;
		hdr.pbDst = (LPBYTE)chunk.data();
		hdr.cbDstLength = (DWORD)chunk.size();
		if (acmStreamPrepareHeader(hStream, &hdr, 0) != 0)
			break;
		const MMRESULT mr = acmStreamConvert(hStream, &hdr, dwFlags | ACM_STREAMCONVERTF_BLOCKALIGN);
		acmStreamUnprepareHeader(hStream, &hdr, 0);
		dwFlags = 0;
		if (mr != 0 || (hdr.cbSrcLengthUsed == 0 && hdr.cbDstLengthUsed == 0))
			break;
		out.insert(out.end(), chunk.data(), chunk.data() + hdr.cbDstLengthUsed);
		uiDone += hdr.cbSrcLengthUsed;
	}
	acmStreamClose(hStream, 0);

	if (out.empty())
		return NULL;

	char* pPcm = new char[out.size()];
	memcpy(pPcm, out.data(), out.size());
	*pnChannels = pcm.nChannels;
	*pnRate = pcm.nSamplesPerSec;
	*pnOutLen = (unsigned int)out.size();
	return pPcm;
}
#endif // _WIN32
