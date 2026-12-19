// Die Hard's CCharacter, a small class on Die Hard's GameBase. Names follow NOLF's Character.h where the
// body is NOLF's. It has no CDestructible, model or style ids, footprints, hit box or Save and Load of its own,
// and NOLF's dialogue, death and body code is gone. Members the code does not touch are named by offset.

#ifndef __DH_CHARACTER_H__
#define __DH_CHARACTER_H__

#include "gamebase_dh.h"
#include "iaggregate.h"

class LTAnimTracker;

// NOLF's SharedBaseFXStructs.h and SharedFXStructs.h, as Die Hard has them.
// Both have a sixth virtual, ReadProps(ObjectCreateStruct*).
struct SFXCREATESTRUCT
{
	SFXCREATESTRUCT();
	virtual ~SFXCREATESTRUCT() {}

	HOBJECT	hServerObj;

    virtual void Write(ILTCSBase *pIface, HMESSAGEWRITE hMessage) {}
    virtual void Read(ILTCSBase *pIface, HMESSAGEREAD hMessage) {}

    virtual void Load(HMESSAGEREAD hRead)   { Read(g_pLTServer, hRead); }
    virtual void Save(HMESSAGEWRITE hWrite) { Write(g_pLTServer, hWrite); }
	virtual	void ReadProps(ObjectCreateStruct* pStruct) {}
};

inline SFXCREATESTRUCT::SFXCREATESTRUCT()
{
    hServerObj = LTNULL;
}

struct CHARCREATESTRUCT : public SFXCREATESTRUCT
{
	CHARCREATESTRUCT() { Clear(); }
	void Clear();

    virtual void Write(ILTCSBase *pInterface, HMESSAGEWRITE hWrite);
    virtual void Read(ILTCSBase *pInterface, HMESSAGEREAD hRead);

    LTBOOL          bIsPlayer;
    uint8           byFXFlags;
	int				eModelId;
	int				eModelSkeleton;
	int				eModelType;
	int				eModelStyle;
    uint8           nTrackers;
    uint8           nDimsTracker;
    LTFLOAT         fStealthPercent;
	uint8			nClientID;
	int				eCrosshairCharacterClass;
};

inline void CHARCREATESTRUCT::Clear()
{
    bIsPlayer					= LTFALSE;
	byFXFlags					= 0;
	eModelId					= 0xff;
	eModelSkeleton				= 0xff;
	eModelType					= 0xff;
	eModelStyle					= 0xff;
	nTrackers					= 0;
	nDimsTracker				= 0;
	fStealthPercent				= 0.0f;
	nClientID					= (uint8)-1;
	eCrosshairCharacterClass	= 0;
}

class CCharacter : public GameBase
{
public:

	CCharacter();
	virtual ~CCharacter();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);	// called, not inlined
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);

	virtual LTBOOL SetAnimation(char* szAnim, LTBOOL bLoop, LTFLOAT fRate, LTBOOL bSetDims, int nStartPercent);
	virtual uint32 GetControlFlags() { return 0; }
	virtual void StopDialogue(LTBOOL bCinematicDone);
	virtual void KillDlgSnd();
	virtual HLTSOUND PlayDialogSound(char* pSound, int eType);
	virtual void CreateAttachments() { m_pAttachments = LTNULL; }
	virtual LTBOOL CanLipSync() { return LTTRUE; }
	virtual LTBOOL DoDialogueSubtitles() { return LTFALSE; }
	virtual void PlaySound(char *pSoundName, LTFLOAT fRadius, LTBOOL bAttached);
	virtual LTBOOL SetDims(LTVector* pvDims, LTBOOL bSetLargest);
	virtual LTVector GetHeadOffset();
	virtual void PreCreateSpecialFX(CHARCREATESTRUCT& cs) {}

	LTBOOL ReadProp(ObjectCreateStruct *pStruct);		// CharacterAI calls it too
	LTBOOL IsDead();
	void CreateSpecialFX(LTBOOL bUpdateClients);
	void Update();
	void UpdateAnimation(uint32 dwFlags);
	void HandleModelKey(ArgList* pArgList);

	int			m_nForceNumTrackers;	// "ForceNumTrackers"
	LTBOOL		m_bDead;				// "DeceasedActivated" or "AliveActivated"
	int			m_nTeam;				// "cteam"
	uint32		m_dw30;					// 1
	uint32		m_dw34[2];
	LTBOOL		m_bPlayingTextDialogue;	// StopDialogue clears it
	uint32		m_dw40[25];
	LTFLOAT		m_fA4;					// 60
	LTFLOAT		m_fA8;					// 100
	LTFLOAT		m_fAC;					// 50
	LTFLOAT		m_fB0;					// 400
	LTFLOAT		m_fB4;					// 175
	LTFLOAT		m_fSoundRadius;			// 1000
	HLTSOUND	m_hCurDlgSnd;
	// What characterai_dh.h's DH_AI_MODEL* name: the model id, a byte, and two model records
	uint32		m_dwC0;
	class CAIAnimButes* m_pDHModelC4;
	class CAIAnimButes* m_pDHModelC8;
	IAggregate*	m_pAttachments;			// added as an aggregate on PRECREATE
	char		m_szModelName[0x34];	// "ModelName", plus a random number
	LTBOOL		m_bSettingAnim;			// set around SetAnimation's work
	uint32		m_dw108;
	HMODELANIM	m_hCurAnim;				// INVALID_ANI
	CHARCREATESTRUCT* m_pCS;
	LTFLOAT		m_fDimsY;				// the height of the animation's dims
	uint32		m_dw118;
};

#endif
