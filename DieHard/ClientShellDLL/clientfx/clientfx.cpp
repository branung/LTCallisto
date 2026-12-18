// The effect module: its exports, the create function for each effect type and the properties every effect shares

#include <windows.h>
#include "clientfx.h"
#include "lightningfx.h"
#include "spritesystemfx.h"
#include "spritefx.h"
#include "modelfx.h"
#include "dynalightfx.h"
#include "playsoundfx.h"
#include "camjitterfx.h"
#include "wonkyfx.h"
#include "bouncychunkfx.h"
#include "nullfx.h"
#include "fallingstufffx.h"
#include "polytrailfx.h"
#include "playrandomsoundfx.h"

float				g_fDetail = 1.0f;
int					g_nDetail = 2;

HOBJECT				g_hPlayer;
HANDLE				g_hModule;
bool				g_bAppFocus;

// The vertex and triangle buffers PolyTrail and Lightning fill and hand to the draw primitive interface.
// No initializer, because LT_VERTGT has no constructor in this SDK.
LTVector			g_pVerts[MAX_BUFFER_VERTS];
LT_POLYGT3			g_pTris[MAX_BUFFER_TRIS];
uint32				g_nTris;
uint32				g_nVerts;
bool				g_bMultiplay;

// Only the four effect types CLIENTFX.FXF uses are written: SpriteSystem, Sprite, BouncyChunk and PolyTrail.
// The other nine create NULL, which CClientFXMgr::CreateFX skips, and their properties are the base block.
#define DH_FX_NOT_PORTED(cls)		return NULL

// Function prototypes

CBaseFX*			fxCreateLightning();
CBaseFX*			fxCreateSpriteSystem();
CBaseFX*			fxCreateSprite();
CBaseFX*			fxCreateModel();
CBaseFX*			fxCreateDynaLight();
CBaseFX*			fxCreatePlaySound();
CBaseFX*			fxCreateCamJitter();
CBaseFX*			fxCreateWonky();
CBaseFX*			fxCreateBouncyChunk();
CBaseFX*			fxCreateNull();
CBaseFX*			fxCreateFallingStuff();
CBaseFX*			fxCreatePolyTrail();
CBaseFX*			fxCreatePlayRandomSound();


int fxGetNum()
{
	return NUM_FX;
}

FX_REF fxGetRef(int nFx)
{
	FX_REF fxRef;

	switch (nFx)
	{
		case 0 :
		{
			strcpy(fxRef.m_sName, "Lightning");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDMOTIONKEY | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreateLightning;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetLightningProps;
		}
		break;

		case 1 :
		{
			strcpy(fxRef.m_sName, "SpriteSystem");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDMOTIONKEY | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreateSpriteSystem;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetSpriteSystemProps;
		}
		break;

		case 2 :
		{
			strcpy(fxRef.m_sName, "Sprite");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDMOTIONKEY | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreateSprite;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetSpriteProps;
		}
		break;

		case 3 :
		{
			strcpy(fxRef.m_sName, "Model");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDMOTIONKEY | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreateModel;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetModelProps;
		}
		break;

		case 4 :
		{
			strcpy(fxRef.m_sName, "DynaLight");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDMOTIONKEY | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreateDynaLight;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetDynaLightProps;
		}
		break;

		case 5 :
		{
			strcpy(fxRef.m_sName, "PlaySound");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDVOLUMEKEY | FX_NEEDMOTIONKEY;
			fxRef.m_pfnCreate	= fxCreatePlaySound;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetPlaySoundProps;
		}
		break;

		case 6 :
		{
			strcpy(fxRef.m_sName, "CamJitter");
			fxRef.m_dwType		= FX_NEEDCAMERA | FX_NEEDSCALEKEY;
			fxRef.m_pfnCreate	= fxCreateCamJitter;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetCamJitterProps;
		}
		break;

		case 7 :
		{
			strcpy(fxRef.m_sName, "WonkyFX");
			fxRef.m_dwType		= FX_NEEDCAMERA | FX_NEEDSCALEKEY;
			fxRef.m_pfnCreate	= fxCreateWonky;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetWonkyProps;
		}
		break;

		case 8 :
		{
			strcpy(fxRef.m_sName, "BouncyChunk");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreateBouncyChunk;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetBouncyChunkProps;
		}
		break;

		case 9 :
		{
			strcpy(fxRef.m_sName, "Null");
			fxRef.m_dwType		= FX_NEEDOBJECT;
			fxRef.m_pfnCreate	= fxCreateNull;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetNullProps;
		}
		break;

		case 10 :
		{
			strcpy(fxRef.m_sName, "FallingStuff");
			fxRef.m_dwType		= FX_NEEDCAMERA | FX_NEEDOBJECT | FX_NEEDMOTIONKEY | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreateFallingStuff;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetFallingStuffProps;
		}
		break;

		case 11 :
		{
			strcpy(fxRef.m_sName, "PolyTrail");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDMOTIONKEY | FX_NEEDSCALEKEY | FX_NEEDCOLOURKEY;
			fxRef.m_pfnCreate	= fxCreatePolyTrail;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetPolyTrailProps;
		}
		break;

		case 12 :
		{
			strcpy(fxRef.m_sName, "PlayRandomSound");
			fxRef.m_dwType		= FX_NEEDOBJECT | FX_NEEDMOTIONKEY;
			fxRef.m_pfnCreate	= fxCreatePlayRandomSound;
			fxRef.m_pfnDelete	= fxDelete;
			fxRef.m_pfnGetProps	= fxGetPlayRandomSoundProps;
		}
		break;

	}

	return fxRef;
}

// The editor's exports: FxED asks how many sub-types an effect has, and their
// names (FxMgr.h). CSHELL never calls them.

int fxGetNumTypes(char *sName)
{
	if (!stricmp(sName, "ParticleFlurry")) return 1;
	if (!stricmp(sName, "Lightning")) return 2;
	if (!stricmp(sName, "SpriteSystem")) return 1;

	return 0;
}

char* fxGetType(char *sName, int nIndex)
{
	if (!stricmp(sName, "ParticleFlurry"))
	{
	}
	else if (!stricmp(sName, "Lightning"))
	{
		switch (nIndex)
		{
			case 0 : return "Lightning Ball";
			case 1 : return "Lightning Bolt";
		}
	}
	else if (!stricmp(sName, "SpriteSystem"))
	{
	}

	return NULL;
}

void fxDelete(CBaseFX *pDeleteFX)
{
	if (pDeleteFX) delete pDeleteFX;
}

int fxGetNumAnims()
{
	return 6;
}

char* fxGetAnimName(int nAnim)
{
	switch (nAnim)
	{
		case 0 : return "Small Spin X/Y";
		case 1 : return "Small Spin Y/Z";
		case 2 : return "Small Spin X/Z";
		case 3 : return "Large Spin X/Y";
		case 4 : return "Large Spin Y/Z";
		case 5 : return "Large Spin X/Z";
	}

	return "Unknown Animation";
}

void fxSetMultiplay(bool bMultiplay)
{
	g_bMultiplay = bMultiplay;
}

void fxSetDetail(float fDetail)
{
	g_fDetail = fDetail;

	if (fDetail == 1.0f)
	{
		g_nDetail = 2;
	}
	else
	{
		g_fDetail = 0.5f;
		g_nDetail = 1;
	}
}

void fxSetPlayer(HOBJECT hPlayer)
{
	g_hPlayer = hPlayer;
}

void fxSetParams(FX_PARAMS *pParams)
{
	if (pParams) g_bAppFocus = pParams->m_bAppFocus;
}

CBaseFX* fxCreateLightning()
{
	DH_FX_NOT_PORTED(CLightningFX);
}

CBaseFX* fxCreateSpriteSystem()
{
	return new CSpriteSystem;
}

CBaseFX* fxCreateSprite()
{
	return new CSpriteFX;
}

CBaseFX* fxCreateModel()
{
	DH_FX_NOT_PORTED(CModelFX);
}

CBaseFX* fxCreateDynaLight()
{
	DH_FX_NOT_PORTED(CDynaLightFX);
}

CBaseFX* fxCreatePlaySound()
{
	DH_FX_NOT_PORTED(CPlaySoundFX);
}

CBaseFX* fxCreateCamJitter()
{
	DH_FX_NOT_PORTED(CCamJitterFX);
}

CBaseFX* fxCreateWonky()
{
	DH_FX_NOT_PORTED(CWonkyFX);
}

CBaseFX* fxCreateBouncyChunk()
{
	return new CBouncyChunkFX;
}

CBaseFX* fxCreateNull()
{
	DH_FX_NOT_PORTED(CNullFX);
}

CBaseFX* fxCreateFallingStuff()
{
	DH_FX_NOT_PORTED(CFallingStuffFX);
}

CBaseFX* fxCreatePolyTrail()
{
	return new CPolyTrailFX;
}

CBaseFX* fxCreatePlayRandomSound()
{
	DH_FX_NOT_PORTED(CPlayRandomSoundFX);
}

// The properties every effect starts with (FxED's UpdatePos, RandGen,
// Interpolate, Offset and RotateAdd: the ones CBaseFX::Init reads).

void AddBaseProps(CFastList<FX_PROP> *pList)
{
	FX_PROP fxProp;
	float fVec[3];
	fVec[0] = 0.0f;
	fVec[1] = 0.0f;
	fVec[2] = 0.0f;

	fxProp.Combo("UpdatePos", "1,Fixed,Follow,LeftHand,RightHand,LeftFoot,RightFoot,Head,Tail,u1,u2,u3,u4,u5,u6,u7,u8,u9,u10");
	pList->AddTail(fxProp);

	fxProp.Combo("RandGen", "0,None,BoundingBox");
	pList->AddTail(fxProp);

	fxProp.Combo("Interpolate", "0,Yes,No");
	pList->AddTail(fxProp);

	fxProp.Vector("Offset", fVec);
	pList->AddTail(fxProp);

	fxProp.Vector("RotateAdd", fVec);
	pList->AddTail(fxProp);
}

// The nine types not written, with the base block each
void fxGetLightningProps(CFastList<FX_PROP> *pList)			{ AddBaseProps(pList); }
void fxGetModelProps(CFastList<FX_PROP> *pList)				{ AddBaseProps(pList); }
void fxGetDynaLightProps(CFastList<FX_PROP> *pList)			{ AddBaseProps(pList); }
void fxGetPlaySoundProps(CFastList<FX_PROP> *pList)			{ AddBaseProps(pList); }
void fxGetCamJitterProps(CFastList<FX_PROP> *pList)			{ AddBaseProps(pList); }
void fxGetWonkyProps(CFastList<FX_PROP> *pList)				{ AddBaseProps(pList); }
void fxGetNullProps(CFastList<FX_PROP> *pList)				{ AddBaseProps(pList); }
void fxGetFallingStuffProps(CFastList<FX_PROP> *pList)		{ AddBaseProps(pList); }
void fxGetPlayRandomSoundProps(CFastList<FX_PROP> *pList)	{ AddBaseProps(pList); }


