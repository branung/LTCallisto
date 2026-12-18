// The credits parser's text helpers and the footstep music player, which drives SoundMAX.dll's
// "MasterFootsteps" synth with one preset per surface

#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>
#include "ltbasedefs.h"
#include "iltclient.h"

extern ILTClient* g_pLTClient;

// SoundMAX.dll's exports, by ordinal
extern "C"
{
int		SoundMAX_30(void* pEngineDesc, void* pWindowDesc);
int		SoundMAX_4(void* pSynthDesc, uint32* phEngine);
int		SoundMAX_2(uint32* phDesc, uint32* phSound);
int		SoundMAX_6(uint32 hSound);
int		SoundMAX_50();
int		SoundMAX_31(uint32 hSound, char* szFile, char* szPath);
int		SoundMAX_44(uint32 hEngine, int n, uint32 hSound, char* szName);
int		SoundMAX_18(uint32 hEngine, int n, char* szName, uint32* phParam);
int		SoundMAX_41(uint32 hEngine, int n, uint32 hParam, char* szFile);
int		SoundMAX_49(uint32 hEngine, int nVolume);
int		SoundMAX_67(uint32 hEngine, int n, uint32 hParam, double fValue);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DH_ReadTextLine
//
//	PURPOSE:	Copy the next line of text, without its /* */ comments and
//				leading white space, and answer whether a line was ended
//
// ----------------------------------------------------------------------- //

int DH_ReadTextLine(char** ppData, char* szOut, int* pnLeft, int* pnLines)
{
	char* p = *ppData;
	int nLeft = *pnLeft;
	int nLines = *pnLines;
	int bText = 0;
	int bResult = 0;
	int bComment = 0;

	while (1)
	{
		if (!(nLeft > 0)) goto done;

		char c = *p;

		if (c == '/' && p[1] == '*')
		{
			if (bComment) return 0;
			bComment = 1;
		}

		if (c == '*' && p[1] == '/')
		{
			if (!bComment) return 0;
			p += 2;
			nLeft -= 2;
			bComment = 0;
			continue;
		}

		if (c == '\n')
		{
			p++;
			nLeft--;

			if (*p == '\r')
			{
				p++;
				nLeft--;
			}

			if (*p == '\t')
			{
				p++;
				nLeft--;
			}

			bResult = !bComment;
			if (bResult) goto done;

			if (!bText) nLines++;
			continue;
		}

		if (bComment)
		{
			p++;
			nLeft--;
			continue;
		}

		if (!bText)
		{
			if (isspace(c))
			{
				p++;
				nLeft--;
				continue;
			}

			bText = 1;
		}

		*szOut++ = c;
		p++;
		nLeft--;
	}

done:
	*szOut = '\0';
	*ppData = p;
	*pnLeft = nLeft;
	*pnLines = nLines;

	return bResult;
}

int DH_ParseInt(char* szText, int* pnOut)
{
	*pnOut = atoi(szText);
	return 1;
}

int DH_ParseVector(char* szText, LTVector* pvOut)
{
	char* pSep = strchr(szText, ',');
	if (!pSep)
	{
		pSep = strchr(szText, ' ');
		if (!pSep) return 0;
	}

	*pSep = '\0';
	pvOut->x = (float)atof(szText);
	pvOut = (LTVector*)&pvOut->y;	// the output walks: x, then y and z of the moved pointer

	char* pNext = pSep + 1;

	pSep = strchr(pNext, ',');
	if (!pSep)
	{
		pSep = strchr(pNext, ' ');
		if (!pSep) return 0;
	}

	*pSep = '\0';
	pvOut->x = (float)atof(pNext);
	pSep++;
	pvOut->y = (float)atof(pSep);

	return 1;
}

// ----------------------------------------------------------------------- //
//	The footstep player
// ----------------------------------------------------------------------- //

// SoundMAX's 256-character string.
struct DHSMXSTRING
{
	char	sz[256];
};

// The synthesizer description, and the engine description that wraps it after its size and a version
struct DHSMXSYNTHDESC
{
	uint32		dw00;
	uint32		dw04;
	DHSMXSTRING	str08;
	DHSMXSTRING	str108;
	uint32		dw208;
	float		f20c;
	uint32		dw210;
	uint32		dw214;
	uint32		dw218;
	DHSMXSTRING	str21c;
	DHSMXSTRING	str31c;
};

struct DHSMXENGINEDESC
{
	uint32			dwSize;
	uint32			dwVersion;
	DHSMXSYNTHDESC	Synth;
};

struct DHSMXWINDOWDESC
{
	HWND		hWnd;
	uint32		dw04;
	GUID		guid;
	uint32		dw18;
};

#include "Footsteps_dh.h"

CDHFootsteps::CDHFootsteps(HWND hWnd)
{
	char szPath[256] = "";

	strcpy(m_szFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.dla");
	strcpy(m_szSynth, "MasterFootsteps");
	strcpy(m_szDLS, "MasterFootsteps.data\\nakatomi2.dls");
	strcpy(m_szPresetFile, "");
	strcpy(m_szPreset, "");
	strcpy(m_szAutoStep, "autostep");
	strcpy(m_szDLSFile, "dlsFile");
	strcpy(m_szManualStep, "manualStep");
	strcpy(m_szJump, "jump");
	strcpy(m_szSpeed, "Speed");

	DHSMXENGINEDESC engine;
	DHSMXWINDOWDESC window;
	DHSMXSTRING strEmpty;
	DHSMXSYNTHDESC synth;
	uint32 hDesc;

	memset(&engine, 0, sizeof(engine));
	memset(&window, 0, sizeof(window));
	memset(&strEmpty, 0, sizeof(strEmpty));
	memset(&synth, 0, sizeof(synth));
	memset(&hDesc, 0, sizeof(hDesc));

	engine.dwVersion = 0x5622;
	engine.Synth.dw208 = 0;
	engine.Synth.f20c = 0.0f;
	engine.Synth.dw210 = 2;
	engine.Synth.dw214 = 0;
	engine.Synth.dw218 = 0;
	engine.Synth.str21c = strEmpty;
	engine.Synth.str31c = strEmpty;
	engine.Synth.dw04 = 0;
	engine.Synth.dw00 = 0;
	engine.Synth.str08 = strEmpty;
	engine.Synth.str108 = strEmpty;
	window.hWnd = hWnd;
	window.dw04 = 0;
	window.guid = GUID_NULL;
	window.dw18 = 0;

	if (SoundMAX_30(&engine, &window)) return;

	synth.dw208 = 0;
	synth.f20c = 0.0f;
	synth.dw210 = 2;
	synth.dw214 = 0;
	synth.dw218 = 0;
	synth.str21c = strEmpty;
	synth.str31c = strEmpty;
	synth.dw04 = 0;
	synth.dw00 = 0;
	synth.str08 = strEmpty;
	synth.str108 = strEmpty;

	if (SoundMAX_4(&synth, &m_hEngine)) return;
	if (SoundMAX_2(&hDesc, &m_hSound)) return;

	SoundMAX_31(m_hSound, m_szFile, szPath);
	SoundMAX_44(m_hEngine, 1, m_hSound, m_szSynth);
	SoundMAX_18(m_hEngine, 1, m_szDLSFile, &m_hDLSFile);
	SoundMAX_18(m_hEngine, 1, m_szAutoStep, &m_hAutoStep);
	SoundMAX_18(m_hEngine, 1, m_szManualStep, &m_hManualStep);
	SoundMAX_18(m_hEngine, 1, m_szJump, &m_hJump);
	SoundMAX_18(m_hEngine, 1, m_szSpeed, &m_hSpeed);
	SoundMAX_41(m_hEngine, 1, m_hDLSFile, m_szDLS);
}

CDHFootsteps::~CDHFootsteps()
{
	SoundMAX_6(m_hSound);
	SoundMAX_50();
}

void CDHFootsteps::SetVolume(uint32 nVolume)
{
	float fVolume = nVolume * 0.01f;
	SoundMAX_49(m_hEngine, (int)ceil(fVolume * 127.0f));
}

// The surface's preset. Surfaces 7, 8 and 12 are concrete, 9 and 10 metal, 14
// carpet, 15 a vent and 16 a grate (which keeps the name "bareMetal"); any
// other is wood.
void CDHFootsteps::SetSurface(int nSurface)
{
	char szPath[256] = "";

	switch (nSurface)
	{
		case 7:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareConcrete.dla");
			strcpy(m_szPreset, "bareConcrete");
		}
		break;

		case 8:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareConcrete.dla");
			strcpy(m_szPreset, "bareConcrete");
		}
		break;

		case 9:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareMetal.dla");
			strcpy(m_szPreset, "bareMetal");
		}
		break;

		case 10:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareMetal.dla");
			strcpy(m_szPreset, "bareMetal");
		}
		break;

		case 12:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareConcrete.dla");
			strcpy(m_szPreset, "bareConcrete");
		}
		break;

		case 13:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareWood.dla");
			strcpy(m_szPreset, "bareWood");
		}
		break;

		case 14:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareCarpet.dla");
			strcpy(m_szPreset, "bareCarpet");
		}
		break;

		case 15:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareVent.dla");
			strcpy(m_szPreset, "bareVent");
		}
		break;

		case 16:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareGrate.dla");
			strcpy(m_szPreset, "bareMetal");
		}
		break;

		case 18:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareWood.dla");
			strcpy(m_szPreset, "bareWood");
		}
		break;

		default:
		{
			strcpy(m_szPresetFile, ".\\Footsteps\\MasterFootsteps\\MasterFootsteps.presets\\bareWood.dla");
			strcpy(m_szPreset, "bareWood");
		}
		break;
	}

	SoundMAX_31(m_hSound, m_szPresetFile, szPath);
	SoundMAX_44(m_hEngine, 1, m_hSound, m_szPreset);
}

static LTFLOAT s_fLastStepTime;
static bool s_bJumping;
static LTFLOAT s_fLastJumpTime;

// States 0 and 1 start and stop the automatic steps, 2 is a step, 3 a jump
// and 4 a landing. A step or jump within 0.2 s or 0.6 s of the last is
// dropped.
void CDHFootsteps::SetState(int nState)
{
	switch (nState)
	{
		case 0:
			SoundMAX_67(m_hEngine, 1, m_hAutoStep, 1.0);
		break;

		case 1:
			SoundMAX_67(m_hEngine, 1, m_hAutoStep, 0.0);
		break;

		case 2:
		{
			LTFLOAT fTime = g_pLTClient->GetTime();
			if (s_fLastStepTime > fTime) s_fLastStepTime = fTime + 0.201f;
			if (fTime < s_fLastStepTime + 0.2f) return;

			s_fLastStepTime = g_pLTClient->GetTime();
			SoundMAX_67(m_hEngine, 1, m_hManualStep, 1.0);
		}
		break;

		case 3:
		{
			if (s_bJumping) return;

			LTFLOAT fTime = g_pLTClient->GetTime();
			if (s_fLastJumpTime > fTime) s_fLastJumpTime = fTime + 0.601f;
			if (fTime < s_fLastJumpTime + 0.6f) return;

			s_bJumping = true;
			s_fLastJumpTime = g_pLTClient->GetTime();
			s_bJumping = true;
			SoundMAX_67(m_hEngine, 1, m_hJump, 1.0);
		}
		break;

		case 4:
		{
			if (!s_bJumping) return;

			s_bJumping = false;
			SoundMAX_67(m_hEngine, 1, m_hJump, 0.0);
		}
		break;
	}
}

void CDHFootsteps::SetTempo(float fTempo)
{
	SoundMAX_67(m_hEngine, 1, m_hSpeed, fTempo);
}

