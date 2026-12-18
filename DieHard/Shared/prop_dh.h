// Die Hard's CProp, the one header for it and CDoorKnob. It is not NOLF's Prop and has no CDestructibleModel.
// It takes its model, skins and flags from a Prop.txt record, keeps hit counts per model piece and piece group,
// hides and spawns pieces as they break, and can be knocked over, turning about an axis at a decaying rate.

#ifndef __DH_PROP_H__
#define __DH_PROP_H__

#include "gamebase_dh.h"

struct PROPTYPE;

#define DH_PROP_MAX_PIECES		100
#define DH_PROP_MAX_GROUPS		10

class CProp : public GameBase
{
public:

	CProp();
	virtual ~CProp();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);
	virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	// Called by the projectile code on a ray that hits a prop
	LTBOOL	DH_TestHit(IntersectInfo* pInfo, LTVector* pvDir);

	void	DH_BreakAll(HMESSAGEREAD hRead);
	void	Update();
	LTBOOL	DH_SetDimsFromKeyPoints(LTRotation* pRot, LTVector* pvPos, LTVector* pvScale);
	void	ReadProp(ObjectCreateStruct* pStruct);
	void	PostPropRead(ObjectCreateStruct* pStruct);
	void	InitialUpdate();
	void	HandleTouch(HOBJECT hObj);
	void	CacheFiles();

	HSTRING		m_hstrTouchSound;		// "TouchSound"
	HLTSOUND	m_hTouchSnd;
	PROPTYPE*	m_pPropType;			// "Type"
	int			m_nPieceHits[DH_PROP_MAX_PIECES];	// per piece, from Piece%d_HitPoints
	int			m_nGroupHits[DH_PROP_MAX_GROUPS];
	uint8		m_b1e8;
	uint8		m_b1e9[3];				// Save's raw block begins here
	LTBOOL		m_bMoveToFloor;
	LTVector	m_vScale;
	LTVector	m_vObjectColor;
	LTFLOAT		m_fAlpha;
	uint32		m_dwUsrFlgs;
	uint32		m_dwFlags;
	uint32		m_dwFlags2;
	LTFLOAT		m_fTouchSoundRadius;
	uint32		m_nPropTypeId;			// under 0x100 it goes in the user flags' top byte
	int			m_nSurfaceType;			// the user flags' low byte
	uint32		m_dw224;
	LTRotation	m_rRot;					// "Rotation"
	LTVector	m_vAxis;				// what it turns about when knocked over
	LTFLOAT		m_fAngle;
	LTFLOAT		m_fAngVel;
	LTBOOL		m_b24c;
	LTBOOL		m_bFalling;
	uint32		m_dwHitBox;
	LTBOOL		m_bBroken;				// damage is ignored once set
	int			m_nHitPoints;
	uint32		m_dw260;
};

#endif
