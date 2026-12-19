// The client's debris manager

#ifndef __DEBRISMGR_DH_H__
#define __DEBRISMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHButeMgr.h"
#include "DHTList.h"

class CDebrisMgr;
extern CDebrisMgr* g_pDebrisMgr;

#define DEBRISMGR_DEFAULT_FILE		"Attributes\\Debris.txt"

// As NOLF's DebrisMgr.h and the server's copy; DebrisFX.h reads it
#define DEBRISMGR_INVALID_ID		-1
#define DEBRIS_MAX_MODELS			50
#define DEBRIS_MAX_BOUNCE_SNDS		2
#define DEBRIS_MAX_EXPLODE_SNDS		2

// The debris record, as the server's. Text fields are the bute manager's pooled strings.
struct DEBRIS
{
	DEBRIS();

    LTBOOL       Init(CButeMgr & buteMgr, char* aTagName);

    uint8       nId;
	char*		szName;	// "Name"
	int			nNumModels;
	char*		szModel[DEBRIS_MAX_MODELS];	// "Model%d"
	char*		szSkin;	// "Skin"
	int			nNumBounceSnds;
	char*		szBounceSnd[DEBRIS_MAX_BOUNCE_SNDS];	// "BounceSnd%d"
	int			nNumExplodeSnds;
	char*		szExplodeSnd[DEBRIS_MAX_EXPLODE_SNDS];	// "ExplodeSnd%d"
	int			eSurfaceType;	// "SurfaceId"
    LTVector     vMinVel;
    LTVector     vMaxVel;
    LTVector     vMinDOffset;
    LTVector     vMaxDOffset;
	float		fMinScale;
	float		fMaxScale;
	float		fMinLifetime;
	float		fMaxLifetime;
	float		fFadetime;
	float		fGravityScale;
	float		fAlpha;
	int			nNumber;
	int			nMinBounce;
	int			nMaxBounce;
    LTBOOL       bRotate;
};

typedef CTList<DEBRIS*> DebrisList;

class CDebrisMgr : public CGameButeMgr
{
	public :

		CDebrisMgr();
		~CDebrisMgr();

        LTBOOL           Init(const char* szAttributeFile=DEBRISMGR_DEFAULT_FILE);	// The file only
		void			Term();

        DEBRIS*         GetDebris(uint8 nId);

        HOBJECT         CreateDebris(uint8 nDebrisId, LTVector vPos);
        char*           GetExplodeSound(uint8 nDebrisId);
        char*           GetBounceSound(uint8 nDebrisId);
		// By name
		DEBRIS*			GetDebris(char* pName);
		// The list's length
		int				GetNumDebris() const { return m_DebrisList.GetLength(); }

	private :

		DebrisList		m_DebrisList;
};

#endif // __DEBRISMGR_DH_H__
