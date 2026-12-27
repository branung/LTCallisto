// Die Hard's GameBase, the one header for every unit that derives from it.
// It is not NOLF's: twelve virtual slots to NOLF's eight, no bounding box virtuals and a layout of its own.
// Slot 3 is the model string handler its own EngineMessageFn calls.

#ifndef __DH_GAMEBASE_H__
#define __DH_GAMEBASE_H__

// NOLF's GameBase.h uses this guard, so once Die Hard's is in, NOLF's is not
#ifndef __GAME_BASE_H__
#define __GAME_BASE_H__
#endif

#include "ltserverobj.h"
#include "ltengineobjects.h"
#include "iltmessage.h"
#include "iobjectplugin.h"

// DIEHARD: an intersect filter's return type, LTBOOL in Die Hard's SDK and Jupiter's bool here

#ifndef MID_TRIGGER
#define MID_TRIGGER		1000
#endif
#ifndef MID_DAMAGE
#define MID_DAMAGE		1001
#endif

// The argument of slot 4: a list of named, typed values
class DHPropItem
{
public:
	int			m_eType;		// 3 names an object, 5 int, 6 float, 7 unsigned
	char*		m_szName;
	DHPropItem*	m_pNext;
	uint32		m_dw0c;
	LTVector	m_vVec;
	uint32		m_dw1c[3];
	char*		m_szString;
	uint32		m_dw2c[4];
	int			m_nInt;
	LTFLOAT		m_fReal;
	uint32		m_dwUint;

	// The value as text
	const char* GetString();

	LTFLOAT GetReal()
	{
		switch (m_eType)
		{
			case 5: return (LTFLOAT)m_nInt;
			case 6: return m_fReal;
			case 7: return (LTFLOAT)m_dwUint;
		}
		return 0.0f;
	}
};

class DHPropList
{
public:
	int GetCount();
	DHPropItem* GetItem(int i);
	DHPropItem* Find(const char* szName);
};


class GameBase : public BaseClass
{
public:

	// SetNextUpdate's second argument. 0 also sets the deactivation time.
	enum eUpdateControl
	{
		eControlDeactivation=0,
		eControlUpdateOnly
	};

	GameBase(uint8 nType = OT_NORMAL);
	virtual ~GameBase();

	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

	virtual void HandleModelString(ArgList* pArgs);
	virtual LTBOOL DH_SetProps(DHPropList* pPropList);
	virtual void Remove();
	virtual LTBOOL HasSense(void* p);
	virtual void SetForwardObject(HOBJECT hForward);
	virtual void SetNextUpdate(LTFLOAT fDelta, uint32 eControl = eControlDeactivation);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	void SendAutoEvent(const char* szEvent);
	static void OnLoad();
	ObjectList* GetMarkList() const { return m_pMarkList; }
	void AddMark(HOBJECT hMark);
	void HandleLinkBroken(HOBJECT hLink);

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);

	ObjectList*	m_pMarkList;		// RelinquishList'ed by the destructor
	HOBJECT		m_hForward;			// MID_TRIGGER is passed on to it, and slot 7 sets it
	uint32		m_dw18;
	uint32		m_dwOriginalFlags;	// saved first, as NOLF does
	uint32		m_dw20;
};

#endif
