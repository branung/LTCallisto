// Die Hard's CharacterAI, the base of HostageAI and TerroristAI. It is Die Hard's own AI, not NOLF's: a table
// of named states and script tasks, a memory of seen objects, and a save that writes one raw block.

#ifndef __DH_CHARACTERAI_H__
#define __DH_CHARACTERAI_H__

#include "character_dh.h"
#include "CharacterButes_dh.h"	// the model records, CAIAnimButes and CPlayerButes
#include "ltanimtracker.h"

// A member CCharacter's header keeps as padding, by its offset
#define DH_AT(type, off)	(*(type*)((uint8*)this + (off)))

// The animation name argument of IsDone and IsAnimDone. The attack states fill it with a char*, so it is
// pointer sized.
#include <stdint.h>
#define DH_ANIMARG	intptr_t

// DH_FollowPath's second argument, the DHAIPath to fill or 0 for m_Path, pointer sized as DH_ANIMARG
#define DH_PATHARG	intptr_t

class DHAITargets;

// A candidate cover point. Claim and Release take the AI's copy of one.
struct DHAICoverPoint
{
	LTVector	m_vPos;
	int			m_nVolume;
	int			m_nEdge;			// in m_nVolume
	int			m_nPoint;			// on that edge's outline
	LTFLOAT		m_fScore;			// lower is better
};

// The cover query, which FindCover fills and Crowding reads
struct DHAICoverQuery
{
	int				m_n0;
	LTVector		m_vFrom;		// the AI
	LTVector		m_vThreat;		// what it hides from
	LTBOOL			m_bFound;		// FindCover: the chosen edge has flag 4
	DHAITargets*	m_pTargets;		// nodes not to walk through, or NULL
	uint32			m_dwFlags;		// DHAINode::CanPass's
	uint32			m_dwMode;		// 1 take any point, 4 score by m_fRadius
	DHAICoverPoint	m_Point;		// the result
	LTFLOAT			m_fMin;			// the threat distance band
	LTFLOAT			m_fMax;
	HOBJECT			m_hTarget;
	LTFLOAT			m_fRadius;
	LTFLOAT			m_fPenalty;
};

// The AI's model id, its model records and prox_min
#define DH_AI_MODELID	(*(uint8*)&m_dwC0)
#define DH_AI_MODEL4	m_pDHModelC4
#define DH_AI_MODEL8	m_pDHModelC8
#define DH_AI_PROXMIN	m_f3bf0



// The client's player record, which the client hands over in its game info
class CPlayerButes; extern CPlayerButes* g_pPlayerButes;

// An AI's attributes are a column of its model record's m_aProfiles,
// m_aProfiles[0][0] + level * 3 + difficulty


// The AI's memory of what it has seen, 100 entries
class DHAIMemory
{
public:
	void Init(HOBJECT hOwner);									// CharacterAI's unit
	LTBOOL Update();
	HOBJECT GetTarget();
	void Seen(HOBJECT hObj, LTFLOAT fTime);
	void Forget(HOBJECT hObj);
	void Remove(HOBJECT hObj);
	void SetTarget(HOBJECT hObj, LTBOOL bAlert);
	LTBOOL IsIgnored(int nType);
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	// ai_memory_dh.cpp's
	LTBOOL AlertAll();											// AlertEnemies' answer
	LTFLOAT GetTargetTime();
	int GetTargetSource();
	LTBOOL GetTargetPos(LTVector* pvPos);
	LTBOOL GetTargetSourcePos(LTVector* pvPos);
	HOBJECT GetLastTarget();
	void RemoveAt(int nEntry);
	void Think();
	void Consider(struct DHAISoundSource* pSource);
	void SetCurrent(int nEntry);

	HOBJECT			m_hOwner;
	AIPROFILEVALUES*	m_pAttrib;
	HOBJECT			m_hTarget;
	HOBJECT			m_hLastTarget;
	HOBJECT			m_dw10;			// the current entry's object
	HOBJECT			m_dw14;			// the one before
	uint8			m_b18;			// the raw save starts one byte past it
	uint8			m_Pad19[3];
	int				m_n1c;			// the current entry
	struct Entry
	{
		Entry() {}
		HOBJECT		m_hObj;
		uint32		m_dwFlags;		// 0x21 new, 4 nearest, 0x80 nearest seen, 0x10 close
		LTVector	m_vPos;			// where it was last seen
		LTFLOAT		m_fSeen;
		LTFLOAT		m_fTime;
		int			m_nSource;		// its AI manager source id
	}				m_aEntries[100];
	int				m_dwCa0;		// the entries in use
	LTFLOAT			m_fCa4;
	LTFLOAT			m_fCa8;
	LTFLOAT			m_fCac;
	LTFLOAT			m_fCb0;
	LTFLOAT			m_fCb4;
	uint8			m_Pad2[0xcbc - 0xcb8];
};

// One of the animator's two animation channels: what is wanted of a tracker, applied by
// DHAIAnimator::UpdateChannel as the m_dwDirty bits say (4 the animation, 8 none, 0x10 the time,
// 0x20 playing, 0x40 the weight set)
class CharacterAI;
struct DHAIAnimChannel
{
	LTBOOL Set(char* szAnim, LTBOOL bLoop, LTBOOL bForce, HOBJECT hObj);

	LTAnimTracker*	m_pTracker;
	LTBOOL			m_bMain;		// the main tracker (its dims follow the animation)
	LTBOOL			m_bBlend;		// the added tracker
	uint32			m_dwDirty;
	char			m_szAnim[0x64];
	char*			m_pszAnim;		// m_szAnim, or NULL for none
	HMODELWEIGHTSET	m_hWeightSet;
	LTBOOL			m_bPlaying;
	LTBOOL			m_bLooping;
	uint32			m_dw84;
	LTFLOAT			m_fPercent;
	LTFLOAT			m_fRate;
};

// What a tracker's user word holds for the animator, 4, or 8 added. Jupiter's tracker has no such word, so
// the value goes to the engine tracker the game tracker names, whose writer acts on it under
// LT2_5TrackerSend. A tracker not yet added keeps nothing.
void DHPort_SetTrackerWord(void* pTracker, uint32 dwWord);
uint32 DHPort_GetTrackerWord(void* pTracker);
struct DHPortTrackerWord
{
	void* m_pTracker;
	DHPortTrackerWord& operator=(uint32 dw) { DHPort_SetTrackerWord(m_pTracker, dw); return *this; }
	DHPortTrackerWord& operator|=(uint32 dw) { DHPort_SetTrackerWord(m_pTracker, DHPort_GetTrackerWord(m_pTracker) | dw); return *this; }
};
inline DHPortTrackerWord DHPort_TrackerUser(void* p) { DHPortTrackerWord w; w.m_pTracker = p; return w; }
#define DH_TRACKER_FLAGS(p)	DHPort_TrackerUser(p)

// The AI's animator, in ai_animator_dh.cpp
class DHAIAnimator
{
public:
	DHAIAnimator();
	~DHAIAnimator();											// empty
	char* GetAnim();
	int GetNumTrackers();
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Init(CharacterAI* pAI);
	void SetWeightSet(int nChan, int nSet);
	void UpdateChannel(DHAIAnimChannel* pChan);
	void SetTime(LTFLOAT fTime, LTFLOAT fOffset);
	void HideFor2();
	LTBOOL SetAnim(char* szAnim, int nTracker);
	void SetChanAnim(int nChan, char* szAnim, LTBOOL bLoop);
	void SetLooping(int nTracker, LTBOOL bLoop);
	void SetPlaying(int nChan, LTBOOL bPlaying);
	void SetAnimTime(int nTracker, LTFLOAT fPercent);
	void SetSkeleton(char* szSkeleton, int a, int b);
	LTBOOL IsDone(int a, DH_ANIMARG nTracker);
	LTFLOAT GetTimeLeft(int nChan);
	void SetRate(LTFLOAT fRate) { m_fRate = fRate; }

	ILTModel*		m_pModelLT;
	CharacterAI*	m_pAI;
	CAIAnimButes*		m_pModel;
	HOBJECT			m_hObject;
	LTFLOAT*		m_pfDimsY;		// the AI's m_fDimsY
	LTAnimTracker	m_aTrackers[2];
	uint8			m_b8c;			// saved raw from the byte past it to the end
	uint8			m_Pad8d[3];
	uint32			m_dw90;			// SetAnimation's bSetDims
	uint32			m_dw94;			// 1 on PRECREATE
	uint8			m_bInited;
	uint8			m_Pad99[3];
	HMODELWEIGHTSET	m_ahWeightSets[6];	// null, upper2, upper1, upper2, lower, full
	DHAIAnimChannel	m_aChan[2];
	LTFLOAT			m_fRate;
	uint32			m_dw1d8;
	int				m_nHideCount;	// the object is made visible when it runs out
	uint32			m_dw1e0;
};

// Clamps a path's count and walks its links, doing nothing with the answer
#define DH_CHECK_PATH(path)											\
	{																\
		int nPathIndex = 0;											\
		int iPath = 0;												\
		if ((path).m_nCount >= 500) (path).m_nCount = 499;			\
		int nPathCount = (path).m_nCount;							\
		while (iPath < nPathCount && nPathIndex != -1)				\
		{															\
			nPathIndex = (path).m_aPoints[nPathIndex].m_nNext;		\
			iPath++;												\
			if (nPathIndex < 0 || nPathIndex >= 500) break;			\
		}															\
	}

// A path query: where from and to, what the nodes must let pass, the nodes to keep away from, and the
// volumes the node manager's FindPath fills in
class DHAITargets;
struct DHAIPathQuery
{
	DHAIPathQuery();
	DHAIPathQuery(LTVector* pvFrom, LTVector* pvTo, uint32 dwFlags, DHAITargets* pTargets);

	LTVector		m_vFrom;
	LTVector		m_vTo;
	uint32			m_dwFlags;		// DHAINode::CanPass's
	DHAITargets*	m_pTargets;		// nodes not to use, or NULL
	int				m_nFromVolume;
	int				m_nToVolume;
	char*			m_szName;
};

// The AI's path: up to 500 points, a list linked by m_nNext from point 0, and its end
struct DHAIPathPoint
{
	LTVector	m_vPos;
	int			m_nNext;			// -1 ends the path
	int			m_n10;				// 1 for a plain point
	uint32		m_dwFlags;			// 0x10/0x20 a node point, 0x40, 0x80 a door crossing
	int			m_nNode;
};

struct DHAINode;
class DHAIVolume;
class DHAIPath
{
public:
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Smooth(LTVector* pvDims, int bInner, int bRound);
	LTBOOL Clear();
	LTBOOL IsStraight();
	LTBOOL Trim(HOBJECT hObj, LTFLOAT fDist);
	LTBOOL StopAtBlocked(HOBJECT hObj, uint32 dwFlags);		// ends the path at the first node point it may not pass, on the ground
	LTBOOL AddPoint(LTVector* pvPoint);
	LTBOOL Start(LTVector* pvFrom, LTVector* pvTo, DHAIVolume* pVolume, uint32 dwFromFlags, uint32 dwToFlags, int nFromNode, int nToNode);
	LTBOOL Round(LTFLOAT fAngle, LTFLOAT fMinLen, LTFLOAT fOffset);
	LTBOOL Step();
	LTBOOL FromNodes(DHAINode* pFrom, DHAINode* pTo, DHAIVolume* pVolume, LTBOOL bDoor);
	LTBOOL FromNode(LTVector* pvFrom, DHAINode* pTo, DHAIVolume* pVolume);
	LTBOOL ToNode(DHAINode* pFrom, LTVector* pvTo, DHAIVolume* pVolume);
	LTBOOL Direct(LTVector* pvFrom, LTVector* pvTo, DHAIVolume* pVolume);
	LTBOOL Append(DHAIPath* pOther);
	int Insert(int nAfter, LTVector* pvPos, int nAfter10, int n10, uint32 dwFlags, int nNode);
	void Set(int nPoint, LTVector* pvPos, int nNext, int n10, uint32 dwFlags, int nNode);

	DHAIVolume*		m_pVolume;
	DHAIPathPoint	m_aPoints[500];
	uint8			m_bySaveMark;		// saved raw from one byte past it, 0x3b bytes
	uint8			m_Pad36b5[3];
	LTVector		m_vEnd;
	uint32			m_dw36c4;
	int				m_nCount;			// points in the path
	int				m_nUsed;			// points in m_aPoints
	LTFLOAT			m_fLength;
	LTFLOAT			m_fDist;
	int				m_n36d8;			// the walk is done
	int				m_nCur;				// the walk's point
	int				m_nEdge;
	int				m_n36e4;
	int				m_n36e8;			// the walk stopped
	int				m_nSteps;			// the walk's budget
	uint8			m_Pad36f0[0x36f4 - 0x36f0];
};

// Up to 100 node ids a path search must not use
class DHAITargets
{
public:
	DHAITargets();
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Remove(int nNode);
	void Add(int nNode);

	int			m_anNodes[100];
	int			m_nCount;
};

// A hit the flinch is asked to react to. The kind is the hit box's group (0 head ... 6), and the side is
// DH_HitSide's (0 front, 1 back, 2 and 3 the sides).
struct DHAIFlinchHit
{
	int			m_nKind;			// 0, 1, 4 and 6 have no flinch
	int			m_nSide;
	int			m_nPose;			// 4 crouched
	LTFLOAT		m_fDist;			// how far the hit pushes the AI
	LTFLOAT		m_fTime;			// the push's duration
	LTFLOAT		m_fSpeed;
	LTVector	m_vDest;			// where the push ends
	int			m_nIndex;			// into the model's push tables
	int			m_nMove;			// the AI's m_dw3e38; 2 does not push
	char*		m_szAnim;			// the flinch playing, in the flinch's m_Last
};

// The flinch: the animation an AI plays on its upper body when hit, and the push that goes with it
class DHAIFlinch
{
public:
	DHAIFlinch() { m_hObject = LTNULL; m_bActive = LTFALSE; m_bHit = LTFALSE; m_pAnimator = LTNULL; }
	void Init(HOBJECT hObj, DHAIAnimator* pAnimator, LTBOOL bLoad);
	void SetModel(CAIAnimButes* pModel);
	char* GetAnim(DHAIFlinchHit* pHit);								// the flinch on channel 1
	void GetDest(LTVector* pvDest);
	char* GetHitAnim(DHAIFlinchHit* pHit);							// the reaction on channel 0
	void React(DHAIFlinchHit* pHit);
	void Update(LTFLOAT fTime, LTFLOAT fFrameTime);
	void Start(char* szAnim);
	void Stop();
	void PlayHit();
	void Hit(DHAIFlinchHit* pHit);
	void EndHit() { m_bHit = LTFALSE; }

	HOBJECT			m_hObject;
	LTBOOL			m_bActive;		// the flinch is playing
	LTBOOL			m_bHit;			// a hit reaction is under way
	LTFLOAT			m_fRate;
	LTFLOAT			m_fTime;		// 0-100, the flinch animation's percent
	LTFLOAT			m_fAccel;
	DHAIAnimator*	m_pAnimator;
	LTFLOAT			m_fLastHit;		// TerroristAI's slot 34 stamps it
	DHAIFlinchHit	m_Hit;			// the last hit reacted to with a push
	DHAIFlinchHit	m_Last;			// the last hit flinched at, whose m_szAnim is the flinch playing
	char*			m_aszAnims[39];	// the model's flinch animations
	LTFLOAT			m_afDist[14];
	LTFLOAT			m_afSpeed[14];
	LTFLOAT			m_fHitTime;		// when sTFLINCH started its reaction
};

// The dodge. Its Update puts the AI in TerroristAI's "sTDODGE" state, and TryDodge plans the step.
class DHAIDodge
{
public:
	DHAIDodge();
	void SetModel(CAIAnimButes* pModel);
	void ChooseKind();
	LTBOOL CanDodge(LTFLOAT fTime);
	LTBOOL DH_IsReady();										// TerroristAI's slot 33 asks it
	LTBOOL TryDodge(LTFLOAT fTime, LTBOOL bCrouched);
	void Init(HOBJECT hObj, LTBOOL bLoad);
	void SetHit(LTFLOAT fTime);
	LTBOOL Update(LTFLOAT fTime, LTFLOAT fFrameTime, LTBOOL bCrouched);	// the caller passes the pose == 4
	LTBOOL IsDodging();
	LTFLOAT GetKindC();
	LTFLOAT GetKindB();
	int Setup(int nDir, LTBOOL bCrouched, int b1c, int b20, int b24, int b28);
	void Done() { m_bDodging = LTFALSE; m_fNext = g_pLTServer->GetTime() + 0.5f; }

	struct Kind
	{
		char*		m_szAnim;		// the model's dodge animations
		LTFLOAT		m_fB;
		LTFLOAT		m_fC;
	};

	HOBJECT		m_hObject;
	LTBOOL		m_bDodging;
	uint32		m_dw8;
	int			m_nDir;				// 0, 1 or 2 (either)
	int			m_nKind;			// -1, or which of m_aKinds
	int			m_nSide;
	int			m_bCrouched;
	int			m_b1c;
	int			m_b20;
	int			m_b24;
	int			m_b28;
	LTVector	m_vDest;			// the dodge path's last point
	uint32		m_dw38;
	LTFLOAT		m_fLastCheck;
	LTFLOAT		m_fLastTry;
	LTFLOAT		m_fStart;
	LTBOOL		m_bAimed;
	LTBOOL		m_bHit;
	LTFLOAT		m_fHitTime;
	LTFLOAT		m_fNext;			// not again before
	LTFLOAT		m_f58;
	LTFLOAT		m_f5c;				// random 0.5-2
	LTFLOAT		m_f60;
	LTFLOAT		m_f64;				// random 0.5-2
	Kind		m_aKinds[10];
	LTFLOAT		m_fLastMove;
};

// A state's schedule: a list of (task, parameter) pairs
struct DHAIScheduleEntry
{
	int			m_eTask;
	int			m_nParam;
};

struct DHAISchedule
{
	DHAIScheduleEntry*	m_pEntries;
	int					m_nEntries;
};

// The name tables the state and task definitions fill, indexed by id
extern const char* g_aszDHStateNames[];
extern const char* g_aszDHTaskNames[];
extern DHAISchedule* g_apDHSchedules[];

#include "AIOutline_dh.h"	// DHAIList and DHAIPlane, which the client compiles too

// A segment between two points: the same layout as DHAIPlane, its normal in x and z only
struct DHAISegment
{
	LTBOOL Init(LTVector* pvA, LTVector* pvB);
	LTBOOL Intersect(DHAISegment* pOther, LTVector* pvOut);		// where pOther's line crosses this one's
	LTBOOL Within(LTVector* pvPos);								// pvPos projects between A and B
	LTBOOL IntersectT(DHAISegment* pOther, LTVector* pvOut, LTFLOAT* pfT);	// Intersect, and how far along pOther
	LTBOOL Within2(LTVector* pvPos);							// Within, 0.0001 looser

	LTVector	m_vNormal;
	LTFLOAT		m_fDist;
	LTVector	m_vA;
	LTVector	m_vB;
};

// An outline with one int per point: an edge's two outlines
class DHAIPortal : public DHAIList
{
public:
	void Term();
	void Read(ILTStream* pStream);

	int*		m_pnLinks;			// malloc'd, read as a 100-int block
};

// A volume's edge: its opening onto the next volume
struct DHAIEdge
{
	void Reset();
	void Term();
	void Read(ILTStream* pStream);

	DHAIPortal		m_Outline;		// the paths turn about its center
	uint32			m_dwFlags;		// 2 one way
	uint32			m_dw38;			// -1 after a read
	LTVector		m_v3c;
	DHAIPortal		m_Poly;			// the opening's outline
	int*			m_pn7c;			// malloc'd, cleared, one per m_Outline point: 1 a cover point taken (DHAINodeMgr::Claim)
};
// A plane through a point: DHAIVolume's slope
struct DHAISlope
{
	void Set(LTVector* pvNormal, LTVector* pvPoint);

	LTVector	m_vNormal;
	LTFLOAT		m_fDist;
};
class DHAIVolume
{
public:
	LTBOOL IsLit();
	LTBOOL BuildPath(int nFromNode, int nToNode, class DHAIPath* pPath);
	DHAIEdge* GetEdge(int nEdge);
	int FindEdge(LTVector* pvPos);
	LTBOOL Cross(LTVector* pvFrom, LTVector* pvTo, int* pnEdge, int* pnPoint, int nSkip);
	LTBOOL IsIn(LTVector* pvPos);
	LTBOOL RandomPoint(LTVector* pvPos);						// a random point inside (DH_FollowPath's target 26)
	LTBOOL IsInside(LTVector* pvPos);
	LTBOOL Clip(LTVector* pvFrom, LTVector* pvTo, LTVector* pvOut, int nSkip);
	LTBOOL Blocked(LTVector* pvFrom, LTVector* pvTo, LTVector* pvOut, int nSkip);	// Clip, then kept inside the outline
	void SetFlag2(LTBOOL bSet);
	void Term();
	LTBOOL BuildCosts(uint8** ppPool);
	int GetNodeId(int i);
	int CostBytes();
	struct DHAISlope* GetSlope();								// the plane of the outline's first three points
	void ToSlope(LTVector* pvPos);								// y onto the slope, when it is within 5
	int FindEdge2(LTVector* pvPos);								// the edge whose outline holds pvPos
	void Read(ILTStream* pStream);
	// Where a node is in m_pnNodes, or -1
	int IndexOf(int nNode)
	{
		for (int i = 0; i < m_nNodes; i++)
		{
			if (m_pnNodes[i] == nNode) return i;
		}
		return -1;
	}

	DHAIList	m_Poly;				// the outline, its center and bounds
	int			m_nIndex;			// its own index (DHAINode::GetEntry's key)
	uint32		m_dwFlags;			// 1 closed to a path search
	int*		m_pnNodes;			// the nodes on its edges
	int			m_nNodes;
	DHAIEdge*	m_pEdges;			// 0x80 bytes each
	int			m_nEdges;
	LTBOOL		m_bDirected;
	LTVector	m_vFrom;
	LTVector	m_vTo;
	int			m_nCostBytes;		// what BuildCosts takes from the pool (CostBytes)
	struct DHAINodeCost* m_pCosts;	// m_nNodes x m_nNodes, from node to node
	uint32		m_dw6c;
	LTBOOL		m_bPaths;			// has its own node paths
	DHAISlope	m_Slope;			// GetSlope's plane
	int			m_nVisit;			// CoverWalk's stamp
};
// The manager's settings are g_pCharacterSettings, in CharacterButes_dh.h

// One of the AI manager's 200 tracked objects: an AI or the player (entry 0), where it is, and its volume
struct DHAISense;
struct DHAISoundSource
{
	DHAISoundSource() { m_hObj = LTNULL; m_dw44 = 0; }

	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void Init(HOBJECT hObj, int nType, LTVector* pvPos, LTBOOL bTrack);
	void Check();
	void Update();
	void Set(LTVector* pvPos, LTVector* pvDir);
	LTBOOL GetPos(LTVector* pvPos);
	LTBOOL GetPosOf(HOBJECT hObj, LTVector* pvPos);
	void Set2(LTVector* pvPos, LTVector* pvDir);

	HOBJECT		m_hObj;
	uint8		m_b4;				// the raw save starts one byte past it
	uint8		m_Pad5[3];
	int			m_nType;
	LTVector	m_vPos;
	LTVector	m_vLastPos;			// in the volume
	LTVector	m_vDir;
	LTBOOL		m_bNear;
	int			m_nVolume;
	LTBOOL		m_bValid;
	LTFLOAT		m_fTime;
	LTBOOL		m_bTrack;
	uint32		m_dw44;
	uint32		m_dw48;
};


class CharacterAI;
class DHAIMemory;
// The AI manager
class DHAIMgr
{
public:
	DHAIMgr();
	~DHAIMgr();
	CAIAnimButes* GetModel(int nId);
	void Broadcast(int nTo, DHAISense* pSense);
	int BroadcastIn(HOBJECT hExcept, DHAIList* pList, DHAISense* pSense);
	LTBOOL GetSourcePos(int nId, LTVector* pvPos);
	int GetNumSources();
	DHAISoundSource* GetSource(int nId);
	LTBOOL Scatter(HOBJECT hExcept, LTVector* pvPos, int nTries, DHAISoundSource* pFrom);
	LTBOOL Spread(HOBJECT hExcept, LTVector* pvPos, int nTries);
	LTBOOL AlertEnemies(DHAIMemory* pMemory, LTFLOAT fDist);
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void Crowding(DHAICoverQuery* pQuery, LTVector* pvPos, LTFLOAT* pfA, LTFLOAT* pfB);
	void PushAway(int nExcept, LTVector* pvPos);
	int FindNear(HOBJECT hExcept, LTVector* pvPos);
	LTBOOL InCover(HOBJECT hObj, LTVector* pvPos);
	LTBOOL Update();
	void Remove(int nId);
	void AIDied(CharacterAI* pAI, HOBJECT hKiller, bool bDied, bool bSilent);
	void RemoveAI(CharacterAI* pAI);
	int AddSource(CharacterAI* pAI);
	void StopAll();
	void Clear();
	void Reset();
	void OnMemoryRemove(HOBJECT hOwner, HOBJECT hObj, bool bCurrent);	// empty
	void DH_Nothing2(HOBJECT hOwner, HOBJECT hObj);
	LTBOOL AddSquad(int nSource, HOBJECT hTarget, LTBOOL bKeep);	// ai_squad_dh.cpp
	LTBOOL DH_GroupRemove(int nId);								// ai_squad_dh.cpp

	DHAISoundSource	m_aSources[200];
	int				m_nSources;
	DHAIList*		m_pList;
};
extern DHAIMgr* g_pDHAIMgr;

// A door the AI works, which a node and the node manager's region search answer.
// The door knows it as its CDoorController.
class CDoor;
class DHAIRegion
{
public:
	DHAIRegion();
	~DHAIRegion();
	bool Touch();												// the door is locked
	void Read(ILTStream* pStream);								// the name
	void Save(HMESSAGEWRITE hWrite);
	void Load(HMESSAGEREAD hRead);
	void Release(CharacterAI* pAI);
	bool FindDoor();
	bool CanUse(int eCmd);
	bool CannotUse(int eCmd);
	void Check(CharacterAI* pAI, int nNode, bool* pbBlocked, LTVector* pvDest);
	bool Request(CharacterAI* pAI, int nNode, bool* pbBlocked, LTVector* pvDest);
	void Leave(LTVector* pvPos);
	bool IsClear(HOBJECT hObj, int nType);
	bool GetCenter(LTVector* pvPos, int nList);
	bool Parse();
	void GetPoint(LTVector* pvPos, int eCmd);
	DHAIList* GetCurList();

	char			m_szName[0x14];
	HOBJECT			m_hDoor;
	CDoor*			m_pDoor;
	int				m_nId;			// saved as a word
	DHAIList		m_aLists[5];
	DHAIList		m_aLists2[5];
	int				m_eState;		// the door's state
	int				m_eDir;
	LTFLOAT			m_afTime[5];
	LTVector		m_vPivot;		// the hinge, at the door node's height (Parse)
	CharacterAI*	m_pUser;
};

// The death animations, and what the last choice set
struct DHDeathAnim
{
	void Set(int nType, char* szAnim, LTVector* pvA, LTVector* pvB, LTVector* pvC);

	int			m_nType;
	char		m_szAnim[0x64];
	LTVector	m_vA;
	LTVector	m_vB;
	LTVector	m_vC;
};

class DHDeathAnims
{
public:
	DHDeathAnims();
	char* Choose(HOBJECT hObj, int nNode, uint32 dwHitNode, uint32 dw3df8, int nGoal,
		int nSide, uint32 dwMove, int ePose, uint32 dwRunning, uint32 dwRailing);

	DHDeathAnim	m_aAnims[25];
	int			m_ndac;
	int			m_ndb0;				// Choose's starting count
	int			m_ndb4;
	int			m_nChosen;
	LTVector	m_vChosenA;
	LTVector	m_vChosenB;
};
extern DHDeathAnims g_DHDeathAnims;

// What each tracked AI last said, so that two do not say the same thing at once.
// The index is the AI manager's source id.
struct DHAIGroup
{
	DHAIGroup() { m_eEvent = 0; m_eLast = 0; }

	int			m_eEvent;			// what it wants to say
	int			m_eLast;			// what it said (1 held back)
	LTFLOAT		m_fTime;
	LTVector	m_vPos;
	int			m_nParam;
};

class DHAIGroups
{
public:
	DHAIGroups();
	void Update();
	char* GetSound(int eEvent, bool bAlert, CAIAnimButes* pModel);
	void Say(int nId, bool bAlert);
	void Spotted(int nId, int nParam);
	void Event4(int nId, int nParam);
	void Event9(int nId, int nParam);
	void Event5(int nId, int nParam);
	void Clear(int nId);
	void Died(int nGroup, uint32 dw3df8);
	void Damaged(int nGroup);

	DHAIGroup	m_aGroups[200];
};
extern DHAIGroups g_DHAIGroups;

// The nodes, as the AI reads them
struct DHAINode
{
	LTBOOL CanPass(uint32 dwFlags);								// the flags are the caller's (0x40, 2, 4, 8, 0x20, 0x10)
	void Drop(LTFLOAT fDrop, LTVector* pvPos);
	LTBOOL GetEntry(int nVolume, LTVector* pvPos);				// m_avEntry[0] for volume m_anVolumes[0], else m_avEntry[1]
	LTBOOL IsDoor() { return (m_dwFlags & 4) == 4; }
	void SetOnFire(LTBOOL bSet);
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	LTBOOL Link(int nUnused);									// the entry points, clamped into each volume's edge
	void Term();
	void Read(ILTStream* pStream);
	int Other(int nVolume);										// the volume on the far side
	LTBOOL LinkDoor();											// the door's region, and the entries moved 15 off the door

	int			m_nId;
	int			m_anVolumes[2];		// the two volumes it joins
	LTVector	m_vPos;
	LTVector	m_vDoorA;			// the door line, A to B
	LTVector	m_vDoorB;
	LTVector	m_avSide[2];		// a point on each side of the door
	LTVector	m_avEntry[2];		// where to stand in each volume
	int			m_an60[2][2];		// two pairs, (-1, -1) or equal when unused
	class DHAIRegion*	m_pRegion;
	LTFLOAT		m_f74;
	uint32		m_dwFlags;			// 0x20 claimed
	int			m_nDoorCmd;			// 1 open, 3 or 6 close
};

// A volume's precomputed costs between nodes, read when the volume has m_bPaths: whether the two nodes join,
// the path length between them, and the path's points, kept from BuildCosts' pool
struct DHAICostPoint
{
	LTVector	m_vPos;
	uint32		m_dwFlags;
	int			m_nNode;
};
struct DHAINodeCost
{
	LTBOOL		m_bOk;
	int			m_n4;				// the path's m_n36e4
	LTFLOAT		m_fCost;
	int			m_nPoints;
	int			m_nUsed;
	DHAICostPoint*	m_pPoints;		// in the volume manager's pool
};

// A model node that moves along an outline, kept twice: the node path a script sets, and the loader's
class DHAINodePath
{
public:
	DHAINodePath();
	~DHAINodePath()
	{
		free(m_List.m_pPoints);
		free(m_Clamp.m_pPoints);
	}

	uint32		m_dw0;
	HOBJECT		m_hObj;
	HMODELNODE	m_hNode;
	DHAIList	m_List;
	DHAIList	m_Clamp;			// the one positions are clamped into
};

class DHAINodeMgr
{
public:
	DHAINode* GetNode(int nId);
	class DHAIVolume* GetVolume(int nIndex);
	int FindNearestNode(LTVector* pvPos);
	int FindNearestVolume(LTVector* pvPos);
	void Release(DHAICoverPoint* pPoint);
	void Claim(DHAICoverPoint* pPoint);
	LTBOOL FindCover(DHAICoverQuery* pQuery);					// the AI's cover query, for DH_FollowPath's targets 6 and 22
	LTBOOL CoverEdges(LTVector* pvBox, LTVector* pvFrom, LTVector* pvThreat, int nVolume, struct DHAICoverPoint* pOut, int* pnOut, LTBOOL* pbFound);	// a volume's cover points
	void CoverWalk(DHAICoverQuery* pQuery, int nVolume, LTVector* pvBox, DHAICoverPoint* pOut, int* pnOut, int nDepth, int nMaxDepth);	// CoverEdges over the volumes within nMaxDepth nodes
	int DH_FindNode(LTVector* pvPos);							// FindNearestNode by IsInside
	DHAIRegion* FindRegion(int nVolume, LTVector* pvPos);		// the door node's region
	LTBOOL ClampToWorld(LTVector* pvPos);
	LTBOOL IsClear(LTVector* pvA, LTVector* pvB);				// neither volume's edges block the line
	DHAINodeMgr();
	~DHAINodeMgr();
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void DH_Load(ILTStream* pStream, char* szFile);				// worlds\<world>.aiw
	int CostBytes();
	LTBOOL Link();
	void Clear();
	LTBOOL Update();
	LTBOOL LinkDoors();
	LTBOOL FindCrossing(LTVector vFrom, int nFromVolume, LTVector vTo, int nToVolume, DHAINode** ppNode, uint32 dwFlags);
	DHAINode* FindDoorIn(int nVolume, LTVector* pvPos);			// the nearest node with flag 4, within 200
	LTBOOL ClipMove(LTVector* pvFrom, LTVector* pvTo, LTVector* pvOut);
	void SetNodePoints(HOBJECT hObj, HMODELNODE hNode, LTVector* pPoints, int nPoints);	// the loader's
	void DH_SetNodePath(HOBJECT hObj, HMODELNODE hNode, DHAIList* pList);
	LTBOOL ClampToNodePath(LTVector* pvPos, int nUnused);
	LTBOOL IsActive();
	uint32 FindPath(DHAIPathQuery* pQuery, DHAIPath* pPath);
	void SetLoaded();
	LTBOOL IsNamed(const char* szName);
	DHAINode* FindNearestNodeTo(LTVector* pvPos);
	DHAINode* FindDoorNode(const char* szRegion);
	// GetNode's body, which the path code inlines
	DHAINode* GetNodeInline(int nId)
	{
		if (nId < 0 || nId >= m_dw114) return LTNULL;
		return &m_pNodes[nId];
	}
	void Term();
	// GetVolume's body, which the manager's own unit inlines
	DHAIVolume* GetVolumeInline(int nIndex)
	{
		if (nIndex < 0 || nIndex >= m_nVolumes) return LTNULL;
		return &m_pVolumes[nIndex];
	}

	char		m_szName[0x104];	// length unmeasured
	uint32		m_dwMagic;			// 0xbeed44b once cleared
	DHAIVolume*	m_pVolumes;			// 0x88 bytes each
	int			m_nVolumes;
	DHAINode*	m_pNodes;			// 0x80 bytes each
	int			m_dw114;			// the node count
	LTBOOL		m_bActive;
	LTBOOL		m_bLoaded;
	uint32		m_dw120;
	void*		m_pData;			// malloc'd
	DHAINodePath	m_NodePath;
	uint32		m_dw194;
	uint32		m_dw198;			// 0 after DH_Load; bit 0x800 skips the cover edges' own points
};
extern DHAINodeMgr* g_pDHAINodeMgr;

// The path search's record for each node id
struct DHAISearchNode
{
	int			m_nVolume;			// the volume it leads into
	int			m_nNode;
	LTFLOAT		m_fCost;
	int			m_nParent;
	LTBOOL		m_bOpen;
};

// The path search over the nodes: a best first search from a query's volume to another's, its open list a
// stack. Start seeds it with the start volume's nodes, and Step expands one node.
class DHAISearch
{
public:
	LTBOOL Start(DHAIPathQuery* pQuery);						// FALSE when there is nothing to search
	LTBOOL Step();												// TRUE when the open list is empty
	void Push(int nNode) { m_nOpen++; m_anOpen[m_nOpen - 1] = nNode; }
	int Pop() { m_nOpen--; return m_anOpen[m_nOpen]; }

	int				m_nFromVolume;
	int				m_nToVolume;
	LTVector		m_vFrom;
	LTVector		m_vTo;
	int				m_nBest;		// the last node of the best path
	LTFLOAT			m_fBest;
	int				m_nOpen;
	int				m_anOpen[500];
	DHAISearchNode	m_aNodes[500];
	LTBOOL			m_bDone;		// m_bFound once the list ran out
	LTBOOL			m_bFound;
	uint32			m_dwResult;		// 8 same volume, 2 no volume, 0x40/0x80 no path, 0x100-0x400 bad data
	DHAIPathQuery	m_Query;
	LTBOOL			m_bUseCosts;	// read a volume's m_pCosts
};
extern DHAISearch g_DHAISearch;

// A step of the route the search found
struct DHAIRouteStep
{
	int			m_nVolume;
	int			m_nNode;
	int			m_nPrev;
};

// The route FindPath walks: the search's best path, from its last node back to its first
class DHAIRoute
{
public:
	LTBOOL Find(DHAIPathQuery* pQuery);

	int				m_nFromVolume;
	int				m_nToVolume;
	int				m_nSteps;
	LTFLOAT			m_fCost;
	LTBOOL			m_bValid;
	int				m_nLast;
	DHAIRouteStep	m_aSteps[500];
	uint32			m_dwResult;
};
extern DHAIRoute g_DHAIRoute;

// A sense event, for HandleSense. The constructors with arguments hand it to the AI manager's Broadcast.
struct DHAISense
{
	DHAISense() {}
	DHAISense(int nTo, int eType);
	DHAISense(int nTo, int eType, LTFLOAT fRadius);
	DHAISense(int nTo, int eType, HOBJECT hSource);
	DHAISense(int nTo, int eType, LTVector vPos);
	DHAISense(int nTo, int eType, LTVector vPos, LTFLOAT fRadius);
	void Send(int nTo);

	int			m_eType;
	HOBJECT		m_hSource;
	HOBJECT		m_hOther;
	LTVector	m_vPos;
	uint32		m_dw18[3];
	LTFLOAT		m_fRadius;
	struct DHAISenseData* m_pData;
	int			m_n2c;
};

// The property keywords' bits, as DH_SetProps clears and sets them. m_dwState3c00: 0x1 FCheckGroundAlways,
// 0x4 FNoToGround, 0x8 leavebody, 0x10 MarkPath, 0x80 fall_forward, 0x100 CanScriptDead (a script may drive the
// AI while m_n3c60 is 6), 0x400 canbenudged, 0x1000 wontnudge, 0x100000 HoldPosition, 0x200000 CanActivateDead,
// 0x4000000 WillFollow, 0x8000000 DoFlinch, 0x10000000 fakeattach, 0x20000000 WillCough, 0x40000000 WillCower,
// 0x80000000 WillLooseEnemy. m_dw3c04: 0x1 DoHeadshot, 0x2 DoDeathAnim, 0x4 UpdateYawDead, 0x8 RushPlayer,
// 0x10 NoDie, 0x20 clippolynudge, 0x80 SendFireEvents, 0x100 AfraidOfBurn.

class CharacterAI : public CCharacter
{
public:

	CharacterAI();
	virtual ~CharacterAI();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual LTBOOL HasSense(void* p);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	virtual LTBOOL SetAnimation(char* szAnim, LTBOOL bLoop, LTFLOAT fRate, LTBOOL bSetDims, int nStartPercent);
	virtual void CreateAttachments();
	virtual void PreCreateSpecialFX(CHARCREATESTRUCT& cs);

	virtual void UpdateMoveAnim();		// takes no arguments
	virtual void FirstUpdate();
	virtual char* GetDialogSound(int nSound);
	virtual void OnPlayerTouch(void* pData, LTFLOAT fData) {}
	virtual const char* GetStateName(int eState);
	virtual const char* GetTaskName(int eTask);
	virtual DHAISchedule* GetSchedule(int eState);
	virtual int GetStateIndex(const char* szName);
	virtual LTBOOL HasThreat() { return LTFALSE; }
	virtual LTBOOL ShouldCrouch() { return LTFALSE; }
	virtual void OnBuildPath() {}
	virtual void ReadShootingAttribs() {}
	virtual int GetIdleState() { return 2; }
	virtual LTBOOL SetPose(int ePose);
	virtual void DropWeapons() {}
	virtual void OnHitFrom(LTVector* pvDir) {}	// a hit from that direction
	virtual LTBOOL HandleSense(DHAISense* pSense);
	virtual void UpdateSenses(uint32* pdwSenses);
	virtual void PreUpdateAI();		// not this unit's: an empty body the linker shares
	virtual void MaybeFlinchAway();
	virtual void UpdateShooting();		// likewise
	virtual int SetState(int eState, int nParam);
	virtual int HandleTask(int eMsg, int nParam);
	virtual LTBOOL IsAlertState(int eState);

	LTBOOL ReadProp(ObjectCreateStruct *pStruct);
	void SetAttribByHealth(LTFLOAT fHealth);

	LTBOOL IsBlocked(LTVector* pvFrom, LTVector* pvTo);
	LTBOOL IsBlockedBy(LTVector* pvFrom, LTVector* pvTo, HOBJECT hTarget);
	LTBOOL InFOV(HOBJECT hTarget, LTVector* pvPos, LTFLOAT* pfFOV);
	LTVector GetEyePos();
	LTBOOL CanSeeTarget(HOBJECT hObj);
	LTBOOL CanSeeTargetCrouched(HOBJECT hObj);
	LTBOOL CanShootTarget(HOBJECT hTarget, int eType, int* pnSide);
	void GetPosition(LTVector* pvPos);

	void SetFlag(uint32 dwFlag);
	void ClearFlag(uint32 dwFlag);
	uint32 TestFlag(uint32 dwFlag);
	uint32 TestAndClearFlag(uint32 dwFlag);
	void SetGoal(int nGoal);
	LTBOOL UpdateGoal(struct DHAIGoal* pGoal, LTVector* pvDest);
	void Kill(char* szSkeleton, bool bSilent);
	void DH_Release(bool bDied, bool bSilent);
	int State_Die(int eMsg, int nParam);
	void DH_DropWeapons();										// lets go of the door region, m_pRegion
	void DH_PortEnable(DHAIPath* pPath);						// a script's PORTENABLE
	void DH_PortDisable(DHAIPath* pPath);						// PORTDISABLE
	void DH_SetScriptPath(DHAIPath* pPath);						// PATH=SET
	void DH_PushAway(LTVector* pvPos);							// aiglue_dh.cpp's call
	void DH_SetPos(LTVector* pvPos);							// likewise
	void DH_GetTargetPos(LTVector* pvPos);						// the path's end while m_dw3e38 is set, else m_vPos
	void DH_SetObjectPos(LTVector& vPos);						// SetObjectPos
	void SetPosition(LTVector* pvPos);
	LTVector* DH_FindFloor(LTVector* pvPos);
	LTBOOL DH_ResumePath();
	void PushMoveMode();
	void PopMoveMode();
	LTFLOAT GetYawLeft();
	void DH_Idle();												// slot 24 unless 0x8000 is set

	// characterai2_dh.cpp's
	void SetMoveObject(int nObj);
	void SetCover(int nCover, int nParam);
	void BuildPath(void* pFrom, void* pTo);
	void DH_FollowPath(int nTarget, DH_PATHARG n);				// n is the DHAIPath to fill, or 0 for m_Path
	void ClaimPathNodes();
	LTBOOL DH_SetPathPoint(int nPoint);							// walk to path point nPoint
	LTBOOL DH_NextPoint();										// past the point's door or node, on to the next
	void DH_SetMoveSpeed();										// the move's top speed and acceleration
	LTBOOL DH_StartMove();										// take up m_dw3e3c's move along m_Path
	void DH_FollowAttach();										// "fakeattach": stand at the socket
	bool DH_UseDoor(int nNode);									// ask the node's door region to open
	void DH_DoorDone();											// the door is open: let go of it

	void SendTracerFX(HOBJECT hTarget, uint8 nType);
	void SetNextState(int eState, int nParam);
	void ProcessStateChanges();
	int GetState();
	int GetNextState();
	void UpdateAnimator();
	void Face(int eFace);
	void SetDestYaw(LTFLOAT fYaw);
	void UpdateYaw();
	void UpdateTime();
	void SetUpdateSoon();
	void UpdateMemory();
	void UpdateHead();
	void UpdateWeapons();
	void Update();
	LTBOOL CheckSense(uint32 dwSense);
	LTBOOL CheckAllSenses(uint32 dwSenses);
	void SetUpdateSoon2();
	void ResetMemory();
	void SetMode(int eMode);
	int StateChanged(int eState, int nParam);
	void SetMoveTarget(int nTarget, int nParam);
	LTBOOL IsPoseDone();
	LTBOOL IsAnimDone(DH_ANIMARG nTracker);
	void SendStateMessages(int n3c38, int nParam);
	void Say(int nSound);
	void SaySound(char* szSound);
	void StopSaying();
	void SayString(HSTRING hString);

	// The second unit's
	void DH_UpdateMove();
	void DH_UpdateMoveTo(int n);
	void DH_UpdateLast();
	void DH_StateExit();
	void DH_DeadUpdate();

	// The state units call these
	void DH_SetAnimDirty();										// m_dw3e84 = 1
	LTBOOL DH_StopMoving();										// answers TRUE
	void SetScripted(uint8 bScripted);

	LTFLOAT		m_fTime;	// GetTime() each update
	LTFLOAT		m_fFrameTime;	// GetFrameTime() each update
	uint32		m_dw124;	// 2 on PRECREATE
	uint32		m_dw128;	// 2 on PRECREATE
	LTFLOAT		m_f12c;	// 1 on the first update, with the health
	void*		m_p130;	// freed by TerroristAI
	uint32		m_dw134;
	int		m_nNumStates;
	uint32		m_dw13c;	// 0 on the first update
	void*		m_pHitbox;	// "HitboxProp"
	AIPROFILEVALUES*	m_pAttrib;
	DHAIScheduleEntry*		m_pTask;	// the current entry of m_pSchedule
	DHAISchedule*		m_pSchedule;	// slot 30's answer for the state
	HLTSOUND		m_hSaySound;
	DHAIPath		m_Path;
	DHAIRegion*		m_pRegion;
	DHAIAnimator*		m_pAnimator;
	DHAITargets		m_Targets;
	DHAICoverQuery	m_Cover;	// the cover query FindCover fills
	HOBJECT		m_hKiller;
	DHAIMemory*		m_pMemory;
	uint8		m_bySaveMark;	// the raw save block starts one byte past it
	uint8			m_Pad3a49[0x3];
	HOBJECT		m_h3a4c;
	uint32		m_dw3a50;	// "fakeattach": the socket of m_h3a4c ("object") named by "socket"
	LTVector		m_vCoverPos;	// "CoverPos"
	LTFLOAT		m_fCoverRadius;	// "CoverRadius", 200 when CoverPos comes without it
	LTFLOAT		m_fCoverPenalty;	// "CoverPenalty", 1500 likewise
	LTFLOAT		m_f3a68;	// a script's SETMOVESPEED
	int		m_n3a6c;	// the path point whose door is being worked
	int		m_n3a70;	// that door's command
	char		m_szName[0x100];	// "cname"; at most 0x100, "walkanim" is next
	char		m_szWalkAnim[0x32];	// "walkanim"
	char		m_szRunAnim[0x32];	// "runanim"
	int		m_n3bd8;
	LTFLOAT		m_f3bdc;
	LTFLOAT		m_f3be0;	// the standing height a move keeps
	LTFLOAT		m_f3be4;	// the height it answers then
	uint8		m_bWalkAnim;	// set with m_szWalkAnim
	uint8		m_bRunAnim;	// set with m_szRunAnim
	uint8			m_Pad3bea[0x6];
	LTFLOAT		m_f3bf0;	// TerroristAI: "prox_min"
	LTFLOAT		m_f3bf4;	// TerroristAI: "prox_max", raised to 250
	LTFLOAT		m_f3bf8;
	uint32		m_dw3bfc;
	uint32		m_dwState3c00;
	uint32		m_dw3c04;
	int		m_n3c08;
	int		m_n3c0c;
	int		m_nAttrib;
	int		m_n3c14;
	int		m_n3c18;
	LTFLOAT		m_f3c1c;
	LTFLOAT		m_f3c20;
	LTFLOAT		m_f3c24;	// TerroristAI's flash states stamp the time
	int		m_n3c28;	// TerroristAI's attack step: 0, 1 turning, 2 firing
	uint32		m_dwSenseOn;
	uint32		m_dwSenseOff;
	int		m_n3c34;
	int		m_n3c38;
	int		m_eState;
	uint8			m_Pad3c40[0x4];
	int		m_eLastState;
	int		m_n3c48;
	int		m_n3c4c;
	int		m_n3c50;
	int		m_n3c54;
	int		m_n3c58;
	int		m_n3c5c;	// m_n3c60 saved across a script
	int		m_n3c60;
	LTFLOAT		m_fFOVScale;
	LTFLOAT		m_fHealth;
	LTVector		m_v3c6c;	// DH_FollowPath's target 8 goes there
	LTVector		m_vLastSeen;
	LTVector		m_v3c84;
	LTBOOL		m_bScripted;	// "Scripted"
	LTBOOL		m_bAnimUpdate;	// "AnimUpdate"
	LTFLOAT		m_f3c98;	// 0 on the first update
	char		m_szWeapon[0x64];	// "Weapon"
	uint32		m_dwFlags;
	uint8			m_Pad3d04[0x4];
	LTFLOAT		m_afSenseTime[4];
	uint8			m_Pad3d18[0x40];
	LTFLOAT		m_afSenseRate[4];
	uint8			m_Pad3d68[0x3c];
	uint32		m_dwSenses;
	uint8			m_Pad3da8[0x4];
	uint32		m_dwSensed;
	LTFLOAT		m_fYawRate;
	LTFLOAT		m_fYawSpeed;
	LTFLOAT		m_fYaw;
	LTFLOAT		m_fDestYaw;
	uint32		m_dw3dc0;
	uint32		m_dw3dc4;
	uint32		m_dw3dc8;
	int		m_dw3dcc;	// TerroristAI: shots fired of m_dw3dd0
	int		m_dw3dd0;
	LTFLOAT		m_f3dd4;
	uint32		m_dw3dd8;
	int		m_n3ddc;
	LTFLOAT		m_f3de0;	// tWAIT_TIME's end
	int		m_n3de4;	// tWAIT_COMPLETE's kind: 1 the turn, 2 the move, 5 m_dw3dc8
	uint32		m_dw3de8;	// the senses a sense task waits for
	int		m_n3dec;	// the pose (4 crouched)
	int		m_n3df0;	// the pose before
	uint32		m_dw3df4;	// the point is on the floor: SetPos keeps to it
	uint32		m_dw3df8;
	uint32		m_dw3dfc;
	LTFLOAT		m_f3e00;
	uint32		m_dw3e04;	// on a slope point, the move climbs
	int		m_nClaimed;
	int		m_anClaimed[10];
	int		m_n3e34;	// the path point being walked to
	uint32		m_dw3e38;
	uint32		m_dw3e3c;
	LTFLOAT		m_f3e40;	// copied to a flinch hit's m_fTime
	LTFLOAT		m_f3e44;	// the move's acceleration
	LTFLOAT		m_f3e48;	// its top speed
	LTVector		m_v3e4c;	// the point being walked to
	LTVector		m_vPos;
	LTVector		m_v3e64;
	int		m_n3e70;	// the path loops: start it again at its end
	uint32		m_dw3e74;
	LTFLOAT		m_f3e78;
	LTFLOAT		m_f3e7c;	// when the door was asked
	int		m_n3e80;	// a door node to start from, or -1; DH_FollowPath clears it
	uint32		m_dw3e84;	// DH_SetAnimDirty sets it; SetState's update then ends the task
	uint32		m_dw3e88;
	uint32		m_dw3e8c;	// 0 on the first update
	uint32		m_dw3e90;
	LTFLOAT		m_f3e94;	// TerroristAI: the accuracy override's value
	int		m_n3e98;	// TerroristAI: 1 scales the spread by it, 2 replaces it
	int		m_n3e9c;
	int		m_n3ea0;
	DHAIFlinch		m_Flinch;
	DHAIDodge		m_Dodge;
	uint32		m_dw4118;
	LTVector		m_v411c;
	LTVector		m_vDeathPos;
	LTVector		m_v4134;
	uint32		m_dw4140;
	LTFLOAT		m_f4144;	// when sRATAI_SNIFF began
	LTFLOAT		m_f4148;	// when sRATAI_EAT began
	LTFLOAT		m_f414c;	// when the rat last alerted the others
	LTFLOAT		m_f4150;	// when that alert last found a target
	LTFLOAT		m_f4154;	// when the rat turns again
	LTFLOAT		m_f4158;	// how long the sniff or the eat lasts
	LTFLOAT		m_f415c;
	int		m_n4160;	// HostageAI: following the player
	LTFLOAT		m_f4164;	// HostageAI: when it last saw its target
	uint32		m_dw4168;
	LTFLOAT		m_f416c;	// when the node path last clamped the AI
	LTVector		m_v4170;	// how far the node path has pushed it since
	uint8		m_b417c;	// HostageAI: 1 walking, 2 running to the player
	uint8			m_Pad417d[0x3];
	int		m_n4180;	// set by a script's moving MOVE keywords
	LTVector		m_v4184;
	int		m_n4190;	// copied to m_dw3e3c
	int		m_n4194;	// copied to m_dw3e74 likewise
	uint8			m_Pad4198[0x4];
};

#endif
