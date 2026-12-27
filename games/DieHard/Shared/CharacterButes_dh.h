// The client's character records, CAIButes, CAIAnimButes and CPlayerButes, out of CharacterButeMgr_dh.h
// so the object module's AI units read the records the client hands over through the real classes

#ifndef __CHARACTERBUTES_DH_H__
#define __CHARACTERBUTES_DH_H__

#include "ltbasedefs.h"

class CButeMgr;

// ----------------------------------------------------------------------- //
//	The records
// ----------------------------------------------------------------------- //

// The 32 values of a skill profile, as the offsets of their floats
enum AIProfileValue
{
	AIP_MORALE	= 0,
	AIP_ACCURACY	= 1,
	AIP_ACCURACYINMOTION	= 2,
	AIP_ACCURACYPLAYERMOTION	= 3,
	AIP_HEALTHHITSCALE	= 4,
	AIP_HEALTHHITSCALETORSO	= 5,
	AIP_SPEEDWALK	= 6,
	AIP_SPEEDRUN	= 7,
	AIP_SPEEDLADDER	= 8,
	AIP_SPEEDCROUCH	= 9,
	AIP_SPEEDPOSE	= 10,
	AIP_SPEEDRELOAD	= 11,
	AIP_FIRSTREACTIONTIME	= 12,
	AIP_YAWACC	= 13,
	AIP_YAWSPEED	= 14,
	AIP_FOVDOT	= 15,
	AIP_FIREANGLE	= 16,
	AIP_LOWAMMO	= 17,
	AIP_HEARLOUDDIST	= 18,
	AIP_HEARDIST	= 19,
	AIP_RECOGNIZEDIST	= 20,
	AIP_SEEDIST	= 21,
	AIP_COUGHOFTENTRESH	= 22,
	AIP_COUGHOFTENTIME	= 23,
	AIP_COUGHSOMETRESH	= 24,
	AIP_COUGHSOMETIME	= 25,
	AIP_PROXMIN	= 26,
	AIP_PROXMAX	= 27,
	AIP_LIKECROUCH	= 28,
	AIP_LIKESUPRESSIVE	= 29,
	AIP_SOUNDISTHREAT	= 30,
	AIP_FLASHEDTIME	= 31,
	AIP_NUMVALUES	= 32
};

// One profile's low, middle or high column: the 32 values
struct AIPROFILEVALUES
{
	float	afValues[AIP_NUMVALUES];
};

class CAIButes
{
public:
	CAIButes() { m_nId = -1; }

	virtual LTBOOL Read(CButeMgr* pBute, char* szTag, int nId);

	void	ReadStringList(CButeMgr* pBute, char** aszList, int nMax, int* pnCount, char* szKey, char* szTag);
	void	ReadProfileValue(CButeMgr* pBute, float* pfValue, char* szKey, char* szTag, int nProfile, float fScale);

	int		m_nId;
	int		m_nNumSkins;
	char*		m_szName;
	char*		m_szModelFileName;
	char*		m_aszSkins[3];
	char*		m_szBase;
	char*		m_aszStandI[10];
	int		m_nStandICount;
	char*		m_szStandAtDoor;
	char*		m_szStandTurnL;
	char*		m_szStandTurnR;
	char*		m_szStandTurnL2;
	char*		m_szStandTurnR2;
	char*		m_szStandTurnB;
	char*		m_szStandTurnRunB;
	char*		m_szStandCrouch;
	char*		m_szStandAlert;
	char*		m_szStandCough;
	char*		m_aszWalkF[5];
	int		m_nWalkFCount;
	char*		m_szWalkB;
	char*		m_szWalkL;
	char*		m_szWalkR;
	char*		m_aszRunF[5];
	int		m_nRunFCount;
	char*		m_szRunB;
	char*		m_szRunL;
	char*		m_szRunR;
	char*		m_aszCrouchI[5];
	int		m_nCrouchICount;
	char*		m_szCrouchTurnL;
	char*		m_szCrouchTurnR;
	char*		m_szCrouchStand;
	char*		m_szCrouchCough;
	char*		m_szClimbI;
	char*		m_szClimbU;
	char*		m_szClimbD;
	char*		m_szCowerCrouchI;
	char*		m_szCowerStandI;
	char*		m_szCowerWalkF;
	char*		m_szCowerRunF;
	char*		m_szCowerStand2Crouch;
	char*		m_szCowerCrouch2Stand;
	char*		m_szStandThrowClose;
	char*		m_szStandThrowFar;
	char*		m_szCrouchThrowFar;
	char*		m_szCrouchFlashHit;
	char*		m_szStandFlashHit;
	char*		m_szCrouchFlashCover;
	char*		m_szStandFlashCover;
	char*		m_aszStandReady[5];
	int		m_nStandReadyCount;
	char*		m_szStandFDown;
	char*		m_szStandF;
	char*		m_szStandFUp;
	char*		m_szStandFWayUp;
	char*		m_szStandReadyDown;
	char*		m_szStandReadyUp;
	char*		m_szStandReadyWayUp;
	char*		m_szCrouchSecDraw;
	char*		m_szStandSecDraw;
	char*		m_szStandSecF;
	char*		m_szStandSecReady;
	char*		m_szStandSecHolster;
	char*		m_szCrouchFStand;
	char*		m_szCrouchFOverHead;
	char*		m_szCrouchFUp;
	char*		m_szCrouchFWayUp;
	char*		m_aszCrouchReady[5];
	int		m_nCrouchReadyCount;
	char*		m_szCrouchReadyWayUp;
	char*		m_szCrouchReadyUp;
	char*		m_szFlinchStandChest;
	char*		m_szFlinchStandBack;
	char*		m_szFlinchStandRight;
	char*		m_szFlinchStandLeft;
	char*		m_szFlinchCrouchChest;
	char*		m_szFlinchCrouchBack;
	char*		m_szFlinchCrouchRight;
	char*		m_szFlinchCrouchLeft;
	char*		m_szFlinchWallChest;
	char*		m_szFlinchWallBack;
	char*		m_szFlinchWallRight;
	char*		m_szFlinchWallLeft;
	char*		m_szFlinchStandChest2;
	char*		m_szFlinchStandChest3;
	char*		m_szFlinchRunFront;
	char*		m_szFlinchRunBack;
	char*		m_szFlinchRunRight;
	char*		m_szFlinchRunLeft;
	char*		m_szFlinchRun;
	char*		m_szFlinchStandLArmPR;
	char*		m_szFlinchStandRArmPR;
	char*		m_szFlinchStandRBackPR;
	char*		m_szFlinchStandRSidePR;
	char*		m_szFlinchStandLBackPR;
	char*		m_szFlinchStandLSizePR;
	char*		m_szFlinchStandLowBackPR;
	char*		m_szFlinchStandUpBackPR;
	char*		m_szFlinchStandGutPR;
	char*		m_szFlinchStandChestPR;
	char*		m_szFlinchCrouchLArmPR;
	char*		m_szFlinchCrouchRArmPR;
	char*		m_szFlinchCrouchRBackPR;
	char*		m_szFlinchCrouchRSidePR;
	char*		m_szFlinchCrouchLBackPR;
	char*		m_szFlinchCrouchLSizePR;
	char*		m_szFlinchCrouchLowBackPR;
	char*		m_szFlinchCrouchUpBackPR;
	char*		m_szFlinchCrouchGutPR;
	char*		m_szFlinchCrouchChestPR;
	float		m_fFlinchStandChestDist;
	float		m_fFlinchStandChest2Dist;
	float		m_fFlinchStandChest3Dist;
	float		m_fFlinchStandBackDist;
	float		m_fFlinchStandRightDist;
	float		m_fFlinchStandLeftDist;
	float		m_fFlinchStandChestTime;
	float		m_fFlinchStandChest2Time;
	float		m_fFlinchStandChest3Time;
	float		m_fFlinchStandBackTime;
	float		m_fFlinchStandRightTime;
	float		m_fFlinchStandLeftTime;
	char*		m_szCrouchDodgeL;
	char*		m_szCrouchDodgeR;
	char*		m_szCrouchDodgeL2;
	char*		m_szCrouchDodgeR2;
	char*		m_szStandDodgeLFire;
	char*		m_szStandDodgeRFire;
	char*		m_szStandDodgeL;
	char*		m_szStandDodgeR;
	char*		m_szCrouchDodgeL3;
	char*		m_szCrouchDodgeR3;
	float		m_fCrouchDodgeLDist;
	float		m_fCrouchDodgeRDist;
	float		m_fCrouchDodgeL2Dist;
	float		m_fCrouchDodgeR2Dist;
	float		m_fStandDodgeLFireDist;
	float		m_fStandDodgeRFireDist;
	float		m_fStandDodgeLDist;
	float		m_fStandDodgeRDist;
	float		m_fCrouchDodgeL3Dist;
	float		m_fCrouchDodgeR3Dist;
	float		m_fCrouchDodgeLSpeed;
	float		m_fCrouchDodgeRSpeed;
	float		m_fCrouchDodgeL2Speed;
	float		m_fCrouchDodgeR2Speed;
	float		m_fStandDodgeLFireSpeed;
	float		m_fStandDodgeRFireSpeed;
	float		m_fStandDodgeLSpeed;
	float		m_fStandDodgeRSpeed;
	float		m_fCrouchDodgeL3Speed;
	float		m_fCrouchDodgeR3Speed;
	int		m_nDoChatter;
	int		m_nNumAIProfiles;
	AIPROFILEVALUES	m_aProfiles[3][3];
};

class CAIAnimButes : public CAIButes
{
public:
	CAIAnimButes();

	virtual LTBOOL Read(CButeMgr* pBute, char* szTag, int nId);

	char*		m_szStandReload;
	char*		m_szStandFLeanL;
	char*		m_szStandFLeanR;
	char*		m_szWalkFF;
	char*		m_szWalkFB;
	char*		m_szWalkFL;
	char*		m_szWalkFR;
	char*		m_aszSearching[5];
	int		m_nSearchingCount;
	char*		m_aszSpotted[5];
	int		m_nSpottedCount;
	char*		m_aszFighting[5];
	int		m_nFightingCount;
	char*		m_aszRetreat[5];
	int		m_nRetreatCount;
	char*		m_aszHolding[5];
	int		m_nHoldingCount;
	char*		m_aszManyHolding[5];
	int		m_nManyHoldingCount;
	char*		m_aszManySearching[5];
	int		m_nManySearchingCount;
	char*		m_aszManySpotted[5];
	int		m_nManySpottedCount;
	char*		m_aszManyFighting[5];
	int		m_nManyFightingCount;
	char*		m_aszManyRetreat[5];
	int		m_nManyRetreatCount;
	char*		m_aszPain[5];
	int		m_nPainCount;
	char*		m_aszDeath[5];
	int		m_nDeathCount;
	char*		m_aszFallDeath[5];
	int		m_nFallDeathCount;
	char*		m_szRunFF;
	char*		m_szRunFB;
	char*		m_szRunFR;
	char*		m_szRunFL;
	char*		m_szCrouchReload;
	char*		m_szCrouchF;
	char*		m_szCrouchFLeanL;
	char*		m_szCrouchFLeanR;
	char*		m_szCrouchFOver;
	char*		m_szCrouchFStand;
	char*		m_szCrouchGranade;
	char*		m_szCrouchAlert;
};

class CPlayerButes
{
public:
	CPlayerButes();

	virtual LTBOOL Read(CButeMgr* pBute, char* szTag, int nId);

	LTVector	m_vPOVCameraOffset;
	float		m_fPlayerHeadOffsetY;
	float		m_fShootToPlayerOffsetY;
	float		m_fAvoidPlayerWidth;
	float		m_fGunOffsetY;
	float		m_fCrouchGunOffsetY;
	float		m_fAIHeadOffsetY;
	float		m_fMaxPerturb;
	int			m_nNumSkins;
	char*		m_szModelFileName;
	char*		m_aszSkins[3];
	char*		m_szBase;
	char*		m_szIdle;
	char*		m_szWalk;
	char*		m_szRun;
	char*		m_szCrouch;
	char*		m_szPlayerDie;
};

// ----------------------------------------------------------------------- //
//	The manager's settings
// ----------------------------------------------------------------------- //

// CCharacterButeMgr's own members up to its record list, as a base of the manager placed right after its
// CGameButeMgr. The server reads them by these names and cannot include the manager's header, whose
// CGameButeMgr and CTList are the client's.
class CCharacterButeSettings
{
public:
	// The server's lookups over the manager's record list, defined with the manager in port_charbutes.cpp
	CAIAnimButes*	FindModel(const char* szName);
	CAIAnimButes*	GetModel(int nId);

	CPlayerButes*	m_pPlayerButes;
	float		m_fNormalWalkSpeed;
	float		m_fNormalRunSpeed;
	float		m_fNormalLadderSpeed;		// the AI's slope speed scale
	float		m_fNormalCrouchSpeed;
	float		m_fStandHeight;
	float		m_fCrouchHeight;
	float		m_fClimbHeight;
	float		m_fBodyTime;				// how long a dead AI's body stays
	LTVector	m_vHealthItemAmount;		// one per difficulty, x to z
	LTVector	m_vPlayerHitScale;			// likewise
	float		m_fFlinchAccUp;				// a flinch's acceleration as it starts
	float		m_fFlinchAccDown;			// once its rate reaches m_fFlinchMaxSpeed, and as it ends
	float		m_fFlinchMaxSpeed;
	float		m_fFlinchMoveDist;
	float		m_fFlinchMoveSpeed;
};

// The server's pointer to them, stored from the game info
extern CCharacterButeSettings* g_pCharacterSettings;

#endif // __CHARACTERBUTES_DH_H__
