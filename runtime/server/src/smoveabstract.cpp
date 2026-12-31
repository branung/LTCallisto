#include "bdefs.h"

#include "smoveabstract.h"
#include "s_object.h"
#include "servermgr.h"
#include "interlink.h"


//------------------------------------------------------------------
//------------------------------------------------------------------
// Holders and their headers.
//------------------------------------------------------------------
//------------------------------------------------------------------
//IWorld holder
#include "world_server_bsp.h"
static IWorldServerBSP *world_bsp_server;
define_holder(IWorldServerBSP, world_bsp_server);

//the ILTServer game interface
#include "iltserver.h"
#include "era_vars.h"
static ILTServer *ilt_server;
define_holder(ILTServer, ilt_server);





extern float g_DebugMaxPos;

// LTRotation::Equals(r, 0.00001f) in AVP2's engine: each component within the tolerance
static bool RotationsNearlyEqual(const LTRotation &a, const LTRotation &b)
{
    for (int i = 0; i < 4; i++)
    {
        float d = a.m_Quat[i] - b.m_Quat[i];
        if (d > 0.00001f || d < -0.00001f) return false;
    }
    return true;
}

void SMoveAbstract::SetObjectChangeFlags(LTObject *pObj, uint32 flags)
{
    ::SetObjectChangeFlags(pObj, flags);
}


CollisionInfo *& SMoveAbstract::GetCollisionInfo()
{
    return g_pServerMgr->m_pCollisionInfo;
}


void SMoveAbstract::DoTouchNotify(LTObject *pMain, LTObject *pTouching, LTVector &stopVel, float forceMag)
{
    if (g_pServerMgr->m_pCollisionInfo)
    {
        g_pServerMgr->m_pCollisionInfo->m_vStopVel = stopVel;
        g_pServerMgr->m_pCollisionInfo->m_hObject = (HOBJECT)pTouching;
//      pMain->sd->m_pObject->EngineMessageFn(
//          MID_TOUCHNOTIFY, pTouching, forceMag);
		pMain->sd->m_pObject->OnTouch(pTouching, forceMag);
    }
}


void SMoveAbstract::DoCrush(LTObject *pObject, LTObject *pCrusher)
{
//    pObject->sd->m_pObject->EngineMessageFn(
//        MID_CRUSH, ServerObjToHandle(pCrusher), 0.0f);
	pObject->sd->m_pObject->OnCrush(pCrusher);
}


void SMoveAbstract::PutObjectInContainer(LTObject *pObj, LTObject *pContainer)
{
    pObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;

    // Link them together.
    CreateInterLink(pContainer, pObj, LINKTYPE_CONTAINER);
}


void SMoveAbstract::BreakContainerLinks(LTObject *pObj)
{
    BreakInterLinks(pObj, LINKTYPE_CONTAINER, 0);
}


void SMoveAbstract::MoveAttachments(MoveState *pState)
{
    Attachment *pAttachment;
    LTObject *pAttachedObj;
    MoveState moveState;
    LTVector attachPos;

    // Move the attachments (but don't set their change flags if it's a model.. the client will set their
    // position automatically).
    pAttachment = pState->m_pObj->m_Attachments;
    while (pAttachment)
    {
        pAttachedObj = sm_FindObject(pAttachment->m_nChildID);
        if (pAttachedObj)
        {
            LTVector vNewPos = pAttachment->m_Offset.m_Pos;
            // LT1_5AttachMove: KISS adds the offset as written
            if (!g_bLT1_5AttachMove)
            {
                LTMatrix mTemp;
                pState->m_pObj->m_Rotation.ConvertToMatrix(mTemp);
                mTemp.Apply3x3(vNewPos);
            }
            attachPos = pState->m_pObj->GetPos() + vNewPos;
            
            // Teleport the attachment to the right spot...
            moveState.Setup(pState->m_pWorldTree, pState->m_pAbstract, pAttachedObj, pAttachedObj->m_BPriority);
            
			// Set the MoveObject flags...
			uint32 dwFlags = MO_DETACHSTANDING | MO_MOVESTANDINGONS | MO_TELEPORT;
			if( pState->m_pObj->m_ObjectType != OT_MODEL )
			{
				// Set the change flags for everything but models...
				dwFlags |= MO_SETCHANGEFLAG;
			}

			MoveObject(&moveState, attachPos, dwFlags);

			// and leaves the child's rotation to the client
			if (g_bLT1_5AttachMove)
			{
				pAttachment = pAttachment->m_pNext;
				continue;
			}

            // Update its rotation..
            LTRotation newRot = pState->m_pObj->m_Rotation * pAttachment->m_Offset.m_Rot;
            if (g_bLT2_5AttachRotate && pAttachedObj->HasWorldModel() &&
                (pAttachedObj->m_Flags & (FLAG_SOLID | FLAG_TOUCH_NOTIFY | FLAG_CONTAINER)) &&
                !RotationsNearlyEqual(newRot, pAttachedObj->m_Rotation))
            {
                // Turn it as a world model, which rebuilds its transform
                moveState.Setup(pState->m_pWorldTree, pState->m_pAbstract, pAttachedObj, pAttachedObj->m_BPriority);
                RotateWorldModel(&moveState, newRot, LTTRUE);
            }
            else
            {
                pAttachedObj->m_Rotation = newRot;
            }
        }

        pAttachment = pAttachment->m_pNext;
    }
}


LTBOOL SMoveAbstract::ShouldPushObject(MoveState *pState, LTObject *pPusher, LTObject *pPushee)
{
    return pState->m_BPriority > pPushee->m_BPriority && pPushee->IsMoveable(); 
}


void SMoveAbstract::CheckMaxPos(MoveState *pState, LTVector *pPos)
{
    if (g_DebugMaxPos > 0.0f && pPos->MagSqr() > g_DebugMaxPos * g_DebugMaxPos)
    {
        dsi_ConsolePrint("Server: position larger than 'DebugMaxPos'");
        dsi_ConsolePrint("Object class: %s, position (%.2f, %.2f, %.2f)", pState->m_pObj->sd->m_pClass->m_ClassName,
            pPos->x, pPos->y, pPos->z);
    }
}


uint32 SMoveAbstract::IsServer()
{
    return LTTRUE;
}


LTBOOL SMoveAbstract::CanOptimizeObject(LTObject *pObj)
{
    return ::CanOptimizeObject(pObj);
}


const char* SMoveAbstract::GetObjectClassName(LTObject *pObject)
{
    // An object being removed may have lost its class already
    if (!pObject || !pObject->sd || !pObject->sd->m_pClass)
        return "?";
    return pObject->sd->m_pClass->m_ClassName;
}

void FullMoveObject(LTObject *pObj, const LTVector *pP1, const uint32 flags) {
    MoveState moveState;

    moveState.Setup(world_bsp_server->ServerTree(), g_pServerMgr->m_MoveAbstract, pObj, pObj->m_BPriority);

    MoveObject(&moveState, *pP1, flags);

    // The node cache was filled where the model stood before this move
    if (g_bLT2_5MoveResetsNodes && pObj->m_ObjectType == OT_MODEL)
        pObj->ToModel()->ResetCachedTransformNodeStates();
}

ILTPhysics *SMoveAbstract::GetPhysics() { 
    return ilt_server->Physics(); 
}
//EOF
