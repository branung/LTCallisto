// s_lt25deactivate.cpp: LithTech 2's object auto deactivation for ported LT2 games (sdk/inc/iltlt2_5server.h)
//
// The rule:
// - An object has an interval (SetDeactivationTime, 0 = never) and a countdown. In the object walk an active object
//   loses the frame time from it, and at zero it is marked, and still updated this frame. LT1 deactivated it at once.
// - At the end of the frame each client due an update walks the VisBSP's PVS from its view position. If the client
//   asked for it (CIF_AUTOACTIVATEOBJECTS), every object the walk reaches that the client would be sent is unmarked
//   and its countdown reset, and an auto deactivated one wakes, which moves it to the head of the object list.
// - Then every object still marked goes to sleep at the tail of the list.
// - SetObjectState(OBJSTATE_AUTODEACTIVATE_NOW) puts an object to sleep at once.
//
// The walk differs from LT1's (s_lt1vis.cpp): the tree is the VisBSP's own unpruned BSP, which the converter writes
// under the same knob; a point with no leaf, or a leaf with no lists, reaches every filed object; the clip tests add
// 0.1 to the radius; and the client walk only gathers objects the client would be sent.
//
// Not reproduced: objects are filed afresh per walk, ordered within a node by the world tree's insertion stamp,
// which stands in for LT2's head insertion into the node list.
//
// Might and Magic IX's build differs, behind variables of its own. LT2DeactivateAsk asks an object instead of marking it,
// LT2ClientPVS sends what this walk reaches and wakes it in the same pass, and LT2PingSkipMark leaves some objects asleep.
//
// This is all gated behind LT2AutoDeactivate

#include "bdefs.h"
#include "ltmodule.h"
#include "iltlt2_5server.h"
#include "servermgr.h"
#include "s_client.h"
#include "s_object.h"
#include "soundtrack.h"
#include "serverobj.h"
#include "concommand.h"
#include "server_consolestate.h"
#include "de_world.h"
#include "world_server_bsp.h"
#include <vector>
#include <algorithm>
#include "era_vars.h"

// The world's user portals by name (s_lt1vis.cpp)
SUserPortal *sm_LT1FindPortal(const char *pName);

static IServerConsoleState *console_state;
define_holder(IServerConsoleState, console_state);

static IWorldServerBSP *world_bsp_server;
define_holder(IWorldServerBSP, world_bsp_server);

// LT2's g_bAutoDeactivate, which the server shell sets with "autodeactivate 1.0".
// Under LT2_5AutoDeactivateGlobal it is the engine variable both consoles share, as Die Hard binds it
static bool LT25AutoDeactivateOn()
{
	extern int32 g_nAutoDeactivate;
	if (g_bLT2AutoDeactivate && g_bLT2_5AutoDeactivateGlobal)
		return g_nAutoDeactivate != 0;
	if (!g_bLT2AutoDeactivate || !console_state)
		return false;
	LTCommandVar *pVar = cc_FindConsoleVar(console_state->State(), "AutoDeactivate");
	return pVar && pVar->floatVal != 0.0f;
}

// The VisBSP: the one world model the converter gave a PVS
static const WorldBsp *LT25VisBsp()
{
	if (!world_bsp_server || !world_bsp_server->IsLoaded())
		return LTNULL;
	uint32 nModels = world_bsp_server->NumWorldModels();
	for (uint32 i = 0; i < nModels; ++i)
	{
		const WorldData *pData = world_bsp_server->GetWorldModel(i);
		const WorldBsp *pBsp = pData ? pData->OriginalBSP() : LTNULL;
		if (pBsp && pBsp->HasPVS() && pBsp->m_pVisNodes && pBsp->m_nVisRoot >= 0)
			return pBsp;
	}
	return LTNULL;
}

static void LT25SetState(LTObject *pObj, uint32 nFlags)
{
	if ((pObj->m_InternalFlags & IFLAG_INACTIVE_MASK) == nFlags)
		return;
	sm_SetObjectStateFlags(pObj, nFlags);
}

// LT2's sm_ResetDeactivateTimer
static void LT25ResetTimer(LTObject *pObj)
{
	SObjData *sd = pObj->sd;
	sd->m_fLT25DeactivateTimer = (sd->m_fLT25DeactivationTime > 0.0f)
		? g_pServerMgr->m_FrameTime + sd->m_fLT25DeactivationTime
		: sd->m_fLT25DeactivationTime;
	if (pObj->m_InternalFlags & IFLAG_AUTODEACTIVATED)
		LT25SetState(pObj, pObj->m_InternalFlags & (IFLAG_INACTIVE | IFLAG_INACTIVE_TOUCH));
}

// The countdown, run for each active object just before its update in PreUpdateObjects.
// A mark never skips the update, because it's settled at the end of the frame.
// LT2DeactivateAsk sends MID_DEACTIVATING here instead: an object that answers 0 sleeps at once and its update is skipped,
// which is what true means, and any other answer starts the countdown again
bool sm_LT25DeactivateTick(LTObject *pObj)
{
	if (!g_bLT2AutoDeactivate)
		return false;
	SObjData *sd = pObj->sd;
	if (!sd || sd->m_fLT25DeactivateTimer <= 0.0f || !LT25AutoDeactivateOn())
		return false;
	sd->m_fLT25DeactivateTimer -= g_pServerMgr->m_FrameTime;
	if (sd->m_fLT25DeactivateTimer > 0.0f)
		return false;

	if (g_bLT2DeactivateAsk)
	{
		if (sd->m_pObject && !sd->m_pObject->OnDeactivate())
		{
			LT25SetState(pObj, (pObj->m_InternalFlags & (IFLAG_INACTIVE | IFLAG_INACTIVE_TOUCH)) | IFLAG_AUTODEACTIVATED);
			return true;
		}
		sd->m_fLT25DeactivateTimer = sd->m_fLT25DeactivationTime;
		return false;
	}

	pObj->m_InternalFlags |= IFLAG_LT25DEACTIVATENOW;
	return false;
}

// SetObjectState(OBJSTATE_AUTODEACTIVATE_NOW). False when LT2AutoDeactivate is off, so the caller does what it did before
bool sm_LT25AutoDeactivateNow(LTObject *pObj)
{
	if (!g_bLT2AutoDeactivate)
		return false;
	if (pObj && LT25AutoDeactivateOn())
		LT25SetState(pObj, IFLAG_AUTODEACTIVATED);
	return true;
}

// ShouldSendToClient as LT2 has it. Jupiter's also sends an object whose flags changed, and LT2's doesn't
static bool LT25ShouldSend(LTObject *pObj)
{
	if (!pObj->sd)
		return false;
	if (!(pObj->m_Flags & FLAG_FORCECLIENTUPDATE))
	{
		if (!(pObj->m_Flags & (FLAG_VISIBLE | FLAG_SOLID | FLAG_RAYHIT)))
			return false;
		if (pObj->m_ObjectType == OT_NORMAL && pObj->sd->m_cSpecialEffectMsg.Size() == 0)
			return false;
	}
	if (!(pObj->m_InternalFlags & IFLAG_INWORLD))
		return false;
	if (pObj->m_ObjectType == OT_MODEL && pObj->ToModel()->GetModelDB() == NULL)
		return false;
	return true;
}

// LT2ClientPVS's version, where an object must also be visible, not only solid or hit by rays
bool sm_LT2ShouldSendVisible(LTObject *pObj)
{
	return LT25ShouldSend(pObj) && (pObj->m_Flags & (FLAG_FORCECLIENTUPDATE | FLAG_VISIBLE));
}

// What a walk gathers
enum EGather
{
	GATHER_PING,		// PingObjects: every object, each node's list backwards
	GATHER_CLIENT,		// What the client would be sent
	GATHER_VISIBLE		// What LT2ClientPVS sends
};

// How far LT2ClientPVS looks on each axis when the world has no VisBSP
static const float kLT2ViewDist = 10000.0f;

namespace
{
	const float kVisEpsilon = 0.1f;

	static bool FiledLater(const LTObject *a, const LTObject *b)
	{
		return a->m_nLT1FileStamp > b->m_nLT1FileStamp;
	}

	struct SWalk
	{
		const WorldBsp *m_pBsp;
		std::vector<std::vector<LTObject *> > m_NodeObjs; // Per vis node
		const uint8 *m_pData;
		uint32 m_nBits, m_nBit;
		uint32 m_nCode;
		void (*m_fn)(LTObject *, void *);
		void *m_pUser;

		bool Bit()
		{
			if (m_nBit >= m_nBits)
				return false;
			uint32 i = m_nBit++;
			return ((m_pData[i >> 3] >> (i & 7)) & 1) != 0;
		}
	};

	// The query's frame code per object id, LT2's LTObject::m_WTFrameCode, which Jupiter's world tree uses for itself
	static std::vector<uint32> s_Codes;
	static uint32 s_nCode = 0;

	static bool Stamped(const SWalk &w, const LTObject *pObj)
	{
		return pObj->m_ObjectID < s_Codes.size() && s_Codes[pObj->m_ObjectID] == w.m_nCode;
	}

	static void Add(SWalk &w, LTObject *pObj)
	{
		if (Stamped(w, pObj))
			return;
		if (pObj->m_ObjectID >= s_Codes.size())
			s_Codes.resize(pObj->m_ObjectID + 1, 0);
		s_Codes[pObj->m_ObjectID] = w.m_nCode;
		w.m_fn(pObj, w.m_pUser);
	}

	static const LTPlane *NodePlane(const WorldBsp *pBsp, const SVisNode &v)
	{
		if (v.m_nBspNode >= pBsp->m_nNodes)
			return LTNULL;
		const WorldPoly *pPoly = pBsp->m_Nodes[v.m_nBspNode].GetPoly();
		return pPoly ? pPoly->GetPlane() : LTNULL;
	}

	// LT2's vq_VisitNode
	static void Visit(SWalk &w, int32 nIdx, std::vector<LTObject *> list, uint32 nDepth)
	{
		const WorldBsp *pBsp = w.m_pBsp;
		while (nIdx >= 0 && (uint32)nIdx < pBsp->m_nVisNodes && nDepth < 65536)
		{
			const SVisNode &v = pBsp->m_pVisNodes[nIdx];

			const std::vector<LTObject *> &objs = w.m_NodeObjs[nIdx];
			list.insert(list.end(), objs.begin(), objs.end());

			if (v.m_nLeaf != 0xFFFF && w.Bit())
			{
				for (size_t i = 0; i < list.size(); ++i)
					Add(w, list[i]);
				list.clear();
			}

			const bool bBack = v.m_Slot0 >= 0, bFront = v.m_Slot1 >= 0;
			const LTPlane *pPlane = NodePlane(pBsp, v);

			if (bBack && w.Bit())
			{
				std::vector<LTObject *> back;
				for (size_t i = 0; i < list.size(); ++i)
				{
					LTObject *o = list[i];
					if (!Stamped(w, o) && (!pPlane || pPlane->DistTo(o->GetPos()) < o->GetRadius() + kVisEpsilon))
						back.push_back(o);
				}
				if (bFront)
					Visit(w, v.m_Slot0, back, nDepth + 1); // The parent's list stays intact
				else
				{
					nIdx = v.m_Slot0;
					list.swap(back);
					++nDepth;
					continue;
				}
			}
			if (bFront && w.Bit())
			{
				std::vector<LTObject *> front;
				for (size_t i = 0; i < list.size(); ++i)
				{
					LTObject *o = list[i];
					if (!Stamped(w, o) && (!pPlane || pPlane->DistTo(o->GetPos()) > -(o->GetRadius() + kVisEpsilon)))
						front.push_back(o);
				}
				nIdx = v.m_Slot1;
				list.swap(front);
				++nDepth;
				continue;
			}
			return;
		}
	}

	// LT2's w_FindObjectNode over the vis tree: the node whose plane the sphere straddles.
	// Past a front sentinel it's the node itself, and past a back one (solid space) none
	static int32 FindObjectNode(const WorldBsp *pBsp, const LTVector &vPos, float fRadius)
	{
		int32 nIdx = pBsp->m_nVisRoot;
		for (uint32 nGuard = 0; nGuard < 65536 && nIdx >= 0 && (uint32)nIdx < pBsp->m_nVisNodes; ++nGuard)
		{
			const SVisNode &v = pBsp->m_pVisNodes[nIdx];
			const LTPlane *pPlane = NodePlane(pBsp, v);
			if (!pPlane)
				return nIdx;
			const float fDist = pPlane->DistTo(vPos);
			if (fDist > fRadius)
			{
				if (v.m_Slot1 < 0)
					return nIdx;
				nIdx = v.m_Slot1;
			}
			else if (fDist < -fRadius)
			{
				if (v.m_Slot0 < 0)
					return -1;
				nIdx = v.m_Slot0;
			}
			else
				return nIdx;
		}
		return -1;
	}
}

// LT2's DoVisQuery from vPos into the VisBSP
static void LT25VisitVisibleObjects(const LTVector &vPos, EGather eGather, void (*fn)(LTObject *pObj, void *pUser), void *pUser)
{
	SWalk w;
	w.m_pBsp = LT25VisBsp();
	w.m_fn = fn;
	w.m_pUser = pUser;
	w.m_pData = LTNULL;
	w.m_nBits = w.m_nBit = 0;
	w.m_nCode = ++s_nCode;
	if (w.m_nCode == 0)
	{
		std::fill(s_Codes.begin(), s_Codes.end(), 0u);
		w.m_nCode = s_nCode = 1;
	}

	// Every server object goes to its node, inactive ones too, which is how they are found to be woken
	std::vector<LTObject *> unfiled, always;
	if (w.m_pBsp)
		w.m_NodeObjs.resize(w.m_pBsp->m_nVisNodes);
	LTLink *pHead = &g_pServerMgr->m_Objects.m_Head;
	for (LTLink *pCur = pHead->m_pNext; pCur != pHead; pCur = pCur->m_pNext)
	{
		LTObject *pObj = (LTObject *)pCur->m_pData;
		if (!pObj || !pObj->sd || !(pObj->m_InternalFlags & IFLAG_INWORLD))
			continue;
		if (eGather == GATHER_CLIENT && !LT25ShouldSend(pObj))
			continue;
		if (eGather == GATHER_VISIBLE)
		{
			if (!sm_LT2ShouldSendVisible(pObj))
				continue;
			// A really close object is in no node, and goes last
			if (pObj->m_Flags & FLAG_REALLYCLOSE)
			{
				always.push_back(pObj);
				continue;
			}
			// Nor is an object whose deactivation time is 0.111, so only the force list sends it
			if (w.m_pBsp && pObj->sd->m_fLT25DeactivationTime == 0.111f)
				continue;
		}
		if (!w.m_pBsp)
		{
			if (eGather == GATHER_VISIBLE)
			{
				const LTVector vOff = pObj->GetPos() - vPos, vDims = pObj->GetDims();
				if (fabsf(vOff.x) > vDims.x + kLT2ViewDist || fabsf(vOff.y) > vDims.y + kLT2ViewDist ||
					fabsf(vOff.z) > vDims.z + kLT2ViewDist)
					continue;
			}
			unfiled.push_back(pObj);
			continue;
		}
		const int32 nNode = FindObjectNode(w.m_pBsp, pObj->GetPos(), pObj->GetRadius());
		if (nNode >= 0)
			w.m_NodeObjs[nNode].push_back(pObj);
	}

	// No VisBSP: every object goes to the callback
	if (!w.m_pBsp)
	{
		for (size_t i = 0; i < unfiled.size(); ++i)
			Add(w, unfiled[i]);
		for (size_t i = 0; i < always.size(); ++i)
			Add(w, always[i]);
		return;
	}

	// A node's list is most recently filed first. PingObjects' gather reads it backwards, the others forwards
	for (size_t n = 0; n < w.m_NodeObjs.size(); ++n)
	{
		std::stable_sort(w.m_NodeObjs[n].begin(), w.m_NodeObjs[n].end(), FiledLater);
		if (eGather == GATHER_PING)
			std::reverse(w.m_NodeObjs[n].begin(), w.m_NodeObjs[n].end());
	}

	const WorldBsp *pBsp = w.m_pBsp;
	const uint32 nLeaf = pBsp->PVSFindLeaf(vPos);
	const SVisLeaf *pLeaf = (nLeaf != kPVSNoLeaf && nLeaf < pBsp->m_nVisLeaves) ? &pBsp->m_pVisLeaves[nLeaf] : LTNULL;
	if (!pLeaf || pLeaf->m_nNumLists == 0)
	{
		// Every node in BSP order, every object filed there
		std::vector<int32> byBsp(pBsp->m_nNodes, -1);
		for (uint32 i = 0; i < pBsp->m_nVisNodes; ++i)
			if (pBsp->m_pVisNodes[i].m_nBspNode < pBsp->m_nNodes)
				byBsp[pBsp->m_pVisNodes[i].m_nBspNode] = (int32)i;
		for (uint32 b = 0; b < pBsp->m_nNodes; ++b)
		{
			if (byBsp[b] < 0)
				continue;
			const std::vector<LTObject *> &objs = w.m_NodeObjs[byBsp[b]];
			for (size_t i = 0; i < objs.size(); ++i)
				Add(w, objs[i]);
		}
		for (size_t i = 0; i < always.size(); ++i)
			Add(w, always[i]);
		return;
	}

	// The leaf's lists in order: the first always, each later one only while the portal it names is open.
	// Each list starts its own bit cursor at the root, and the stamps carry across lists, so an object reached twice wakes once
	for (uint32 k = 0; k < pLeaf->m_nNumLists; ++k)
	{
		const uint32 nList = pLeaf->m_nFirstList + k;
		if (nList >= pBsp->m_nVisLists)
			break;
		const SVisList &entry = pBsp->m_pVisLists[nList];
		if (k > 0)
		{
			if (entry.m_nPortalId >= pBsp->m_nUserPortals ||
				!(pBsp->m_pUserPortals[entry.m_nPortalId].m_Flags & PORTAL_OPEN))
				continue;
		}
		if ((uint32)entry.m_nOffset + entry.m_nSize > pBsp->m_nVisDataSize)
			continue;
		w.m_pData = &pBsp->m_pVisData[entry.m_nOffset];
		w.m_nBits = (uint32)entry.m_nSize * 8;
		w.m_nBit = 0;
		Visit(w, pBsp->m_nVisRoot, std::vector<LTObject *>(), 0);
	}
	for (size_t i = 0; i < always.size(); ++i)
		Add(w, always[i]);
}

// LT2ClientPVS's walk from the client's view, for s_client.cpp
void sm_LT2VisitClientObjects(Client *pClient, void (*fn)(LTObject *pObj, void *pUser), void *pUser)
{
	LT25VisitVisibleObjects(pClient->m_ViewPos, GATHER_VISIBLE, fn, pUser);
}

// Resets the countdown of an object LT2ClientPVS sent, and wakes it
void sm_LT2WakeSent(Client *pClient, LTObject *pObj)
{
	if (g_bLT2AutoDeactivate && (pClient->m_ClientFlags & CFLAG_LT25AUTOACTIVATE) && LT25AutoDeactivateOn())
		LT25ResetTimer(pObj);
}

// LT2's sm_ActivateObjectCB. The ShouldSendToClient test is in the gather
static void LT25ClientActivateCB(LTObject *pObj, void *pUser)
{
	if (!(*(const bool *)pUser))
		return;
	pObj->m_InternalFlags &= ~IFLAG_LT25DEACTIVATENOW;
	LT25ResetTimer(pObj);
}

// The client update's part: wake what the client can see, then put to sleep everything still marked.
// Called once per client update, after the throttle
void sm_LT25ClientActivate(Client *pClient)
{
	if (!g_bLT2AutoDeactivate || !pClient || !LT25AutoDeactivateOn())
		return;

	// LT2ClientPVS wakes what it sends as it sends it
	if (g_bLT2ClientPVS)
		return;

	bool bAutoActivate = (pClient->m_ClientFlags & CFLAG_LT25AUTOACTIVATE) != 0;
	// LT2DeactivateAsk marks nothing, so the walk only wakes
	if (g_bLT2DeactivateAsk && !bAutoActivate)
		return;
	LT25VisitVisibleObjects(pClient->m_ViewPos, GATHER_CLIENT, &LT25ClientActivateCB, &bAutoActivate);

	// Die Hard's build marks objects and never puts a marked one to sleep
	if (g_bLT2_5DeactivateMarkOnly)
		return;

	ObjectMgr *pMgr = &g_pServerMgr->m_ObjectMgr;
	for (uint32 i = 0; i < NUM_OBJECTTYPES; ++i)
	{
		LTLink *pListHead = &pMgr->m_ObjectLists[i].m_Head;
		for (LTLink *pCur = pListHead->m_pNext; pCur != pListHead; pCur = pCur->m_pNext)
		{
			LTObject *pObj = (LTObject *)pCur->m_pData;
			if (!pObj || !pObj->sd || !(pObj->m_InternalFlags & IFLAG_LT25DEACTIVATENOW))
				continue;
			pObj->m_InternalFlags &= ~IFLAG_LT25DEACTIVATENOW;
			LT25SetState(pObj, (pObj->m_InternalFlags & (IFLAG_INACTIVE | IFLAG_INACTIVE_TOUCH)) | IFLAG_AUTODEACTIVATED);
		}
	}
}

static void LT25PingCB(LTObject *pObj, void *)
{
	if (g_bLT2PingSkipMark &&
		(pObj->sd->m_fLT25DeactivationTime == 0.111f || pObj->sd->m_fLT25DeactivationTime == 0.112f))
		return;
	LT25ResetTimer(pObj);
}

class CLTLT2_5Server : public ILTLT2_5Server
{
public:
	declare_interface(CLTLT2_5Server);

	virtual void SetDeactivationTime(HOBJECT hObj, float fTime)
	{
		// LT2NoUpdateMark reads the time even with no deactivation
		if (!g_bLT2AutoDeactivate && !g_bLT2NoUpdateMark)
			return;
		LTObject *pObj = HandleToServerObj(hObj);
		if (!pObj || !pObj->sd)
			return;
		pObj->sd->m_fLT25DeactivationTime = fTime;
		if (!g_bLT2AutoDeactivate)
			return;
		pObj->sd->m_fLT25DeactivateTimer = fTime;
		if (pObj->m_InternalFlags & IFLAG_AUTODEACTIVATED)
			LT25SetState(pObj, pObj->m_InternalFlags & (IFLAG_INACTIVE | IFLAG_INACTIVE_TOUCH));
	}

	// LT2's sm_ActivateObjectsNear
	virtual void PingObjects(HOBJECT hObj)
	{
		if (!g_bLT2AutoDeactivate)
			return;
		LTObject *pObj = HandleToServerObj(hObj);
		if (!pObj || !LT25AutoDeactivateOn())
			return;
		LT25VisitVisibleObjects(pObj->GetPos(), GATHER_PING, &LT25PingCB, LTNULL);
	}

	// LT2's si_GetPortalFlags: the flag word of the first portal of that name
	virtual LTRESULT GetPortalFlags(const char *pName, uint32 *pFlags)
	{
		SUserPortal *pPortal = sm_LT1FindPortal(pName);
		if (!pPortal)
			return LT_NOTFOUND;
		if (pFlags)
			*pFlags = pPortal->m_Flags;
		return LT_OK;
	}

	// LT2's sm_SetPortalFlags stores flags & PORTAL_OPEN. It also tells each client, whose renderer isn't gated by portal here.
	// Not gated on the knob, because only the walk above reads the flag and it runs only under the knob
	virtual LTRESULT SetPortalFlags(const char *pName, uint32 dwFlags)
	{
		SUserPortal *pPortal = sm_LT1FindPortal(pName);
		if (!pPortal)
			return LT_NOTFOUND;
		pPortal->m_Flags = (uint16)(dwFlags & PORTAL_OPEN);
		return LT_OK;
	}

	// The tracker's send word, stored whether or not LT2_5TrackerSend is on, because only the writer reads it
	virtual LTRESULT SetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID, uint32 dwWord)
	{
		LTObject *pObj = HandleToServerObj(hObj);
		if (!pObj || pObj->m_ObjectType != OT_MODEL)
			return LT_INVALIDPARAMS;
		LTAnimTracker *pTracker = pObj->ToModel()->GetTracker((ANIMTRACKERID)nTrackerID);
		if (!pTracker)
			return LT_NOTFOUND;
		pTracker->m_nLT2_5Send = dwWord;
		return LT_OK;
	}

	virtual LTRESULT GetTrackerSendWord(HOBJECT hObj, uint32 nTrackerID, uint32 *pWord)
	{
		if (pWord)
			*pWord = 0;
		LTObject *pObj = HandleToServerObj(hObj);
		if (!pObj || pObj->m_ObjectType != OT_MODEL)
			return LT_INVALIDPARAMS;
		LTAnimTracker *pTracker = pObj->ToModel()->GetTracker((ANIMTRACKERID)nTrackerID);
		if (!pTracker)
			return LT_NOTFOUND;
		if (pWord)
			*pWord = pTracker->m_nLT2_5Send;
		return LT_OK;
	}

	virtual LTRESULT KillSoundFade(HLTSOUND hSound, float fFadeTime)
	{
		return sm_KillSoundFade(hSound, fFadeTime);
	}
};

define_interface(CLTLT2_5Server, ILTLT2_5Server);
