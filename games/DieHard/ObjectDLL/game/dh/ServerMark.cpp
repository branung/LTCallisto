// Die Hard's copy of NOLF's ServerMark.cpp, with changes marked DIEHARD:

// No automatic inlining in this unit except for s_ServerMarks's initializer
#pragma auto_inline(off)

// ----------------------------------------------------------------------- //
//
// MODULE  : CServerMark.cpp
//
// PURPOSE : CServerMark implementation
//
// CREATED : 1/15/99
//
// ----------------------------------------------------------------------- //

#include "dhstdafx.h"	// DIEHARD: Die Hard's headers ahead of NOLF's
#include "stdafx.h"
// DIEHARD: Die Hard's CServerMark, not NOLF's ServerMark.h
#define __SERVER_MARK_H__
#include "ltengineobjects.h"
#include "ClientWeaponSFX.h"
#include "WeaponMgr.h"
#include "ilttransform.h"
#include <vector>

// DIEHARD: NOLF's class with a member that removes the mark's object.
// Every mark Setup attaches joins a list, which a static function walks to remove them all.
#include "ServerMark_dh.h"

// DIEHARD: initialized ahead of the class's properties and torn down at exit
#pragma auto_inline(on)
static std::vector<CServerMark*> s_ServerMarks;
#pragma auto_inline(off)

BEGIN_CLASS(CServerMark)
END_CLASS_DEFAULT_FLAGS(CServerMark, BaseClass, NULL, NULL, CF_HIDDEN)

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerMark::~CServerMark()
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CServerMark::~CServerMark()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerMark::RemoveMark()
//
//	PURPOSE:	Remove the mark's object
//
// ----------------------------------------------------------------------- //

// DIEHARD: not in NOLF
void CServerMark::RemoveMark()
{
	if (m_hObject)
	{
        g_pLTServer->RemoveObject(m_hObject);
		m_hObject = LTNULL;
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerMark::Setup()
//
//	PURPOSE:	Attach the mark to its parent
//
// ----------------------------------------------------------------------- //

// DIEHARD: the aligned rotation is turned half a circle about its own up vector, and every mark joins the list
void CServerMark::Setup(CLIENTWEAPONFX & theStruct)
{
	LTransform globalTransform, parentTransform, localTransform;
    ILTTransform *pTransformLT;
    LTVector vParentPos, vOffset;
    LTRotation rParentRot, rRot;
    LTRotation rOffset;

	if (!g_pWeaponMgr ||
        !g_pLTServer ||
		!theStruct.hObj ||
        !(pTransformLT = g_pLTServer->GetTransformLT()))
	{
		return;
	}

	// Attach the mark to the parent object...

	// Figure out what the rotation we want is.
    rOffset.Init();
    g_pLTServer->AlignRotation(&rRot, &(theStruct.vSurfaceNormal), LTNULL);

	LTVector vUp, vRight, vForward;
	g_pLTServer->GetRotationVectors(&rRot, &vUp, &vRight, &vForward);
	g_pLTServer->RotateAroundAxis(&rRot, &vUp, MATH_PI);

	// MD
	// Ok, now we have the transform in global space but attachments are specified in
	// local space (so they can move as the object moves and rotates).

	// Set the global LTransform.
	pTransformLT->Set(globalTransform, theStruct.vPos, rRot);

	// Get the object's transform.
    g_pLTServer->GetObjectPos(theStruct.hObj, &vParentPos);
    g_pLTServer->GetObjectRotation(theStruct.hObj, &rParentRot);
	pTransformLT->Set(parentTransform, vParentPos, rParentRot);

	// Get the offset.
	pTransformLT->Difference(localTransform, globalTransform, parentTransform);
	pTransformLT->Get(localTransform, vOffset, rOffset);


	HATTACHMENT hAttachment;
    LTRESULT dRes = g_pLTServer->CreateAttachment(theStruct.hObj, m_hObject, LTNULL,
											     &vOffset, &rOffset, &hAttachment);
    if (dRes != LT_OK)
	{
        g_pLTServer->RemoveObject(m_hObject);
	}

	s_ServerMarks.push_back(this);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerMark::EngineMessageFn
//
//	PURPOSE:	Handle engine messages
//
// ----------------------------------------------------------------------- //

uint32 CServerMark::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch(messageID)
	{
		case MID_PARENTATTACHMENTREMOVED :
		{
            g_pLTServer->RemoveObject(m_hObject);
		}
		break;

		default : break;
	}

	return BaseClass::EngineMessageFn(messageID, pData, fData);
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CServerMark::RemoveAllMarks()
//
//	PURPOSE:	Remove every mark's object
//
// ----------------------------------------------------------------------- //

// DIEHARD: not in NOLF. The list keeps its entries.
void CServerMark::RemoveAllMarks()
{
	std::vector<CServerMark*>::iterator it = s_ServerMarks.begin();
	while (1)
	{
		if (it == s_ServerMarks.end()) return;
		(*it)->RemoveMark();
		it++;
	}
}
