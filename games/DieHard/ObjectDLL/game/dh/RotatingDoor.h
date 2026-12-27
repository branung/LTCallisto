// Die Hard's CRotatingDoor and CHingedDoor, NOLF's RotatingDoor and HingedDoor on Die Hard's CDoor.
// They have no light animations, and Save and Load write each class's members as one raw block.
// The moves go through SetObjectPos where NOLF calls MoveObject.

#ifndef __DH_ROTATINGDOOR_H__
#define __DH_ROTATINGDOOR_H__

#include "Door.h"

class CRotatingDoor : public CDoor
{
	public:
		CRotatingDoor();

	protected:

		uint32	EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);

		virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
		virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

		virtual void	SetOpening(LTBOOL bChangeDir=LTFALSE);
		virtual void	Opening();
		virtual void	Closing();
		virtual LTBOOL	GetMoveTestPosRot(LTVector & vTestPos, LTRotation & rTestRot);
		virtual LTBOOL	TestObjectCollision(HOBJECT hTest, LTVector vTestPos,
							LTRotation rTestRot, HOBJECT* pCollisionObj=LTNULL);
		virtual void	SetOpenPosition();

		virtual LTBOOL	CalcPosAndRot(LTVector & vPos, LTRotation & rRot,
							LTBOOL bTestCollisions=LTFALSE);
		virtual LTBOOL	CalcAngle(LTFLOAT & fAngle, LTFLOAT fInitial,
							LTFLOAT fTarget, LTFLOAT fDir, LTFLOAT fSpeed);
		virtual LTBOOL	TreatLikeWorld() { return LTFALSE; }

		uint8		m_nRotSaveMarker;	// Save and Load write the members after it
		LTVector	m_vRotationAngles;
		LTVector	m_vRotPtOffset;
		LTVector	m_vRotationPoint;
		LTVector	m_vOpenAngles;
		LTVector	m_vClosedAngles;
		LTVector	m_vOriginalPos;
		LTVector	m_vOpenDir;
		LTFLOAT		m_fPitch;
		LTFLOAT		m_fYaw;
		LTFLOAT		m_fRoll;
		LTBOOL		m_bStuck;			// never written in Die Hard

	private:

		LTBOOL	ReadProp(ObjectCreateStruct *pStruct);
		void	InitialUpdate();
};

class CHingedDoor : public CRotatingDoor
{
	public:

		CHingedDoor() {}

	protected:

		uint32	EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);

		virtual void	Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
		virtual void	Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

		virtual void	SetOpening(LTBOOL bChangeDir=LTFALSE);
		virtual void	SetClosed(LTBOOL bInitialize=LTFALSE);
		virtual void	SetOpenPosition();

	private:

		void	InitialUpdate();

		uint8		m_nHingeSaveMarker;		// Save and Load write the members after it
		LTBOOL		m_bOpenAway;
		LTVector	m_vOriginalOpenDir;
		LTVector	m_vOriginalOpenAngles;
		uint32		m_dw198;
};

// NOLF's, unchanged
void RotatingDoor_CalcPosAndRot(ILTMath *pMathLT, LTVector vOriginalPos,
	LTVector vRotationPoint, LTVector vAngles, LTVector &vOutPos, LTRotation &rOutRot);

#endif
