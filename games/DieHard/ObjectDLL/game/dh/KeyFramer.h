// Die Hard's KeyFramer, NOLF's class on Die Hard's GameBase. It takes the include guard of NOLF's
// KeyFramer.h. The differences from NOLF:
//  * TriggerMsg, Save and Load are GameBase's virtuals, ObjectMessageFn only forwards to GameBase's,
//    and ReachedDestination is the one new virtual;
//  * no m_bPausedOnLoad;
//  * Save and Load write a raw block, then the strings, the two objects and the object list, the keys
//    through a helper of their own, and the key pointers as indices into the list;
//  * CDynArray's operator[] is inline, and its Flush also clears the word Save and Load use as the
//    number of entries to write.

#ifndef __KEYFRAMER_H__
#define __KEYFRAMER_H__

#include "ltengineobjects.h"
#include "KeyData.h"
#include "commonutilities.h"
#include "iobjectplugin.h"
#include "iltlightanim.h"

// DIEHARD: Die Hard's CDynArray, which takes the include guard of NOLF's CDynArray.h.
// operator[] and the destructor are inline, and Flush clears m_bMemCopyable too.
#define __DYNARRAY_H

template <class T>
class CDynArray
{
public:

	CDynArray (int bMemCopyable = 0, long nGrowBy = 128)
	{
		m_bMemCopyable = bMemCopyable;
		m_nGrowBy = nGrowBy;
		m_pItems = NULL;
		m_nArraySize = 0;
	}
	~CDynArray()	{ Flush(); }

	T&		operator[] (int nIndex)
	{
		while (nIndex >= m_nArraySize)
		{
			Grow();
		}
		return m_pItems[nIndex];
	}

	void	Flush()
	{
		delete [] m_pItems;
		m_pItems = NULL;
		m_nArraySize = 0;
		m_bMemCopyable = 0;
	}

	long	ArraySize()							{ return m_nArraySize; }
	void	SetMemCopyable (int bMemCopyable)	{ m_bMemCopyable = bMemCopyable; }
	void	SetGrowBy (long nGrowBy)			{ m_nGrowBy = nGrowBy; }

	// DIEHARD: what Save and Load write as the number of entries
	int		GetSaveCount()						{ return m_bMemCopyable; }

protected:

	int		Grow();

	T*		m_pItems;
	long	m_nArraySize;
	long	m_nGrowBy;
	int		m_bMemCopyable;
};

template <class T>
int CDynArray<T>::Grow()
{
	T* pNewArray = new T[m_nArraySize + m_nGrowBy];
	if (!pNewArray) return 0;

	if (m_bMemCopyable)
	{
		memcpy (pNewArray, m_pItems, m_nArraySize * sizeof(T));
	}
	else
	{
		for (long i = 0; i < m_nArraySize; i++)
		{
			pNewArray[i] = m_pItems[i];
		}
	}

	delete [] m_pItems;
	m_pItems = pNewArray;
	m_nArraySize += m_nGrowBy;

	return 1;
}

class KeyframerLight;

// From GameBase's unit
void SaveObjectList(HMESSAGEWRITE hWrite, uint32 dwSaveFlags, ObjectList* pList);
void LoadObjectList(HMESSAGEREAD hRead, uint32 dwLoadFlags, ObjectList** ppList);

#define ADD_KEYFRAMER_PROPERTIES(groupflag) \
	ADD_STRINGPROP_FLAG(ObjectName, "", groupflag) \
	ADD_STRINGPROP_FLAG(BaseKeyName, "", groupflag) \
    ADD_BOOLPROP_FLAG(PushObjects, LTFALSE, groupflag) \
    ADD_BOOLPROP_FLAG(StartActive, LTFALSE, groupflag) \
    ADD_BOOLPROP_FLAG(StartPaused, LTFALSE, groupflag) \
    ADD_BOOLPROP_FLAG(Looping, LTFALSE, groupflag) \
    ADD_BOOLPROP_FLAG(AlignToPath, LTFALSE, groupflag) \
    ADD_BOOLPROP_FLAG(IgnoreOffsets, LTFALSE, groupflag) \
	ADD_STRINGPROP_FLAG(TargetName, "", groupflag) \
	ADD_VECTORPROP_VAL_FLAG(TargetOffset, 0.0f, 0.0f, 0.0f, groupflag) \
	ADD_STRINGPROP_FLAG(ActiveSound, "", groupflag) \
	ADD_REALPROP_FLAG(SoundRadius, 1000.0f, groupflag) \
	ADD_STRINGPROP(RotationWave, WAVESTR_SINE)\
	PROP_DEFINEGROUP(Waveform, (groupflag == 0 ? PF_GROUP1 : (groupflag<<1))) \
		ADD_REALPROP_FLAG(TotalPathTime, 0.0f, (groupflag == 0 ? PF_GROUP1 : (groupflag<<1))) \
        ADD_BOOLPROP_FLAG(Linear, LTTRUE, (groupflag == 0 ? PF_GROUP1 : (groupflag<<1))) \
        ADD_BOOLPROP_FLAG(Sine, LTFALSE, (groupflag == 0 ? PF_GROUP1 : (groupflag<<1))) \
        ADD_BOOLPROP_FLAG(SlowOff, LTFALSE, (groupflag == 0 ? PF_GROUP1 : (groupflag<<1))) \
        ADD_BOOLPROP_FLAG(SlowOn, LTFALSE, (groupflag == 0 ? PF_GROUP1 : (groupflag<<1))) \
	PROP_DEFINEGROUP(Lighting, (groupflag == 0 ? PF_GROUP2 : (groupflag<<2))) \
		ADD_STRINGPROP_FLAG(ShadowLights, "", (groupflag == 0 ? PF_GROUP2 : (groupflag<<2))) \
        ADD_BOOLPROP_FLAG(ShadowMaps,LTFALSE, PF_HIDDEN|(groupflag == 0 ? PF_GROUP2 : (groupflag<<2)))

struct KEYNODE
{
	KEYNODE()	{ pPrev = NULL; pNext = NULL; }

	KeyData		keyData;
	KEYNODE*	pPrev;
	KEYNODE*	pNext;
};

// DIEHARD: the key at an index, from a list head Load reads once. The name is a placeholder.
inline KEYNODE* GetKeyAt(KEYNODE* pKeys, int nIndex)
{
	KEYNODE* pCur = pKeys;
	if (nIndex == -1) return LTNULL;

	while (nIndex-- && pCur)
	{
		pCur = pCur->pNext;
	}

	return pCur;
}

struct PREWORLDMODEL
{
    LTVector     m_vPos;
    LTRotation   m_rRot;
	char		m_WorldModelName[64];
};

enum KFWaveType
{
	KFWAVE_LINEAR,
	KFWAVE_SINE,
	KFWAVE_SLOWOFF,
	KFWAVE_SLOWON
};

// Implements the IObjectPlugin interface to generate light animations
// in the preprocessor.
class KeyframerPlugin : public IObjectPlugin
{
public:
    virtual LTRESULT PreHook_Light(
        ILTPreLight *pInterface,
		HPREOBJECT hObject);
};

class KeyFramer : public GameBase
{
	friend class CinematicTrigger;

	public :

		KeyFramer();
		virtual ~KeyFramer();

	protected :

		enum		KFDirection { KFD_FORWARD, KFD_BACKWARD };

        void        GoActive(LTBOOL bReset=LTTRUE);
		void		GoInActive();

		virtual void TriggerMsg(HOBJECT hSender, const char* pMsg);
		void		ProcessCurrentKey();

		void		On();
		void		Forward();
		void		Backward();

		// DIEHARD: these four are inline
		void		Off()		{ GoInActive(); }
		void		Pause()
		{
			if (m_bActive && !m_bPaused)
			{
				m_bPaused = LTTRUE;
				GoInActive();
			}
		}
		void		Resume()
		{
			if (m_bPaused)
			{
				m_bPaused = LTFALSE;
				GoActive(LTFALSE);
			}
		}
		void		ToggleDir()
		{
			if (m_eDirection == KFD_FORWARD)
			{
				Backward();
			}
			else
			{
				Forward();
			}
		}
		void		DeferCommand(ConParse parse);
		void		GoToKey(char* pKeyName);
		void		MoveToKey(ConParse parse);
        KEYNODE*    FindKey(char* pKeyName, KEYNODE* pTest=LTNULL, LTBOOL* pbAtOrBefore=LTNULL);

		void		HandleLinkBroken(HOBJECT hLink);
        void        UpdateObjects(LTBOOL bInterpolate=LTTRUE, LTBOOL bTeleport=LTFALSE);

        uint32      EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
        uint32      ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

		void		SetObjectName(char* pName);
		void		SetTarget(char* pName);

		virtual	void ReachedDestination();

		HSTRING		m_hstrObjectName;
		HSTRING		m_hstrTargetName;
		HSTRING		m_hstrBaseKeyName;
		HSTRING		m_hstrActiveSnd;
		HSTRING		m_hstrDestCmd;
		HOBJECT		m_hTargetObject;
		HOBJECT		m_hActiveSndObj;
        HLTSOUND    m_hActiveSnd;
		HCLASS		m_hKeyframerLightClass;
		ObjectList*	m_pObjectList;
        CDynArray<LTVector>   m_pOffsets;
        CDynArray<LTRotation> m_pRotations;
		KEYNODE*	m_pKeys;
		KEYNODE*	m_pCurKey;
		KEYNODE*	m_pPosition1;
		KEYNODE*	m_pPosition2;
		KEYNODE*	m_pLastKey;
		KEYNODE*	m_pDestinationKey;
		uint8		m_nSaveMarker;			// Save and Load write the raw block after it
		HLIGHTANIM	m_hLightAnim;
		KFDirection m_eDirection;
        LTBOOL       m_bStartActive;
        LTBOOL       m_bStartPaused;
        LTBOOL       m_bLooping;
        LTBOOL       m_bActive;
        LTBOOL       m_bPaused;
        LTBOOL       m_bFinished;
        uint8       m_nNumKeys;
        LTVector     m_vTargetOffset;
		WaveType	m_RotationWave;
        LTFLOAT      m_fCurTime;
        LTFLOAT      m_fEndTime;
        LTBOOL       m_bFirstUpdate;
        LTBOOL       m_bUseVelocity;
        LTBOOL       m_bAlignToPath;
        LTBOOL       m_bPushObjects;
        LTBOOL       m_bIgnoreOffsets;
		KFWaveType	m_eWaveform;
        LTFLOAT      m_fTotalPathTime;
        LTFLOAT      m_fTotalDistance;
        LTFLOAT      m_fVelocity;
        LTVector     m_vCurPos;
        LTFLOAT      m_fKeyPercent;
        LTFLOAT      m_fSoundRadius;
		char*		m_pCommands;
        LTFLOAT      m_fEarliestGoActiveTime;
		uint32		m_dw104;				// not saved, not set

	private :

		void InitialUpdate();
		void Update();

        LTBOOL ReadProps();
        virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

        LTBOOL CreateKeyList();
		void  CreateObjectList();
		void  CalculateVelocityInfo();

		// Updates the lightmaps/shadowmaps for ShadowObjects.
		void  UpdateShadowObjects();

		// Updates the animation of a KeyframerLight.
        void  UpdateKeyframerLight(KeyframerLight *pLight, LTVector vLightPos);

		// Get the index of a KEYNODE into our m_pKeys list.
		// DIEHARD: inline, counted in a word, and -1 for a key not in the list
        uint32 GetKeyIndex(KEYNODE *pNode)
		{
			uint16 nIndex = 0;
			for (KEYNODE* pCur = m_pKeys; pCur; pCur = pCur->pNext)
			{
				if (pCur == pNode) return nIndex;
				nIndex++;
			}

			return -1;
		}


        LTBOOL CalcCurPos(LTBOOL & bAtKey);

		// Calculate the lightmap animation indices to blend between, and the percentage between them
		void CalcLMAnimFrames(uint32 &uFrame1, uint32 &uFrame2, float &fPercent);
};

#endif // __KEYFRAMER_H__
