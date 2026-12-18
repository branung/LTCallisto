// Die Hard's copy of NOLF's ClientWeaponSFX.cpp, with Die Hard's edits marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : CClientWeaponSFX.cpp
//
// PURPOSE : CClientWeaponSFX - Implementation
//
// CREATED : 1/17/98
//
// (c) 1997-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)
#include "WeaponMgr_dh.h"	// DIEHARD: Die Hard's AMMO and IMPACTFX/FIREFX layouts
#include "SurfaceMgr.h"		// DIEHARD: and its SURFACE
#include "GameBase.h"
#include "ClientWeaponSFX.h"
#include "SFXMsgIds.h"
#include "WeaponFXTypes.h"
#include "iltcommon.h"

// A copy of the struct handed by reference, because GCC will not bind the cast's temporary to a reference
#define DH_CWFX_COPY(x)	DHPort_LValue((CLIENTWEAPONFX)(x))

// DIEHARD: declarations from SurfaceFunctions.h, CommonUtilities.h and ServerUtilities.h,
// which reach every NOLF manager header.
LTBOOL ShowsMark(SurfaceType eSurfType);
LTBOOL GetImpactSprite(SurfaceType eSurfType, LTFLOAT & fScale, int nAmmoId,
	char* pBuf, int nBufLen);
LTBOOL IsMoveable(HOBJECT hObj);
LTBOOL CanMarkObject(HOBJECT hObj);
SurfaceType GetSurfaceType(IntersectInfo & iInfo);
LTBOOL IsKindOf(HOBJECT hObj, const char* szClass);
LTBOOL IsCharacter(HOBJECT hObj);
LTBOOL IsGameBase(HOBJECT hObj);
int GetRandom(int lo, int hi);

#define ARRAY_LEN(array) (sizeof((array)) / sizeof((array)[0]))	// CommonUtilities.h's

#include "Weapon_dh.h"	// DIEHARD: WFireInfo

#include "ServerMark_dh.h"	// DIEHARD

// DIEHARD: the client's marks setting, and while it is clear no server mark is made
#include "gameservershell_dh.h"
#define DH_MARKS_ON()	(g_pGameServerShell->m_dw10)

// DIEHARD: a flag of Die Hard's own above NOLF's WFX_ bits, for alternate fire
#define WFX_DH_ALTFIRE	0x8000

static void CreateServerMark(CLIENTWEAPONFX & theStruct);
static void CreateServerBloodMark(CLIENTWEAPONFX & theStruct);
static void CreateServerExitMark(const CLIENTWEAPONFX & theStruct);

#define REGION_DIAMETER			100.0f  // Squared distance actually
#define MAX_MARKS_IN_REGION		10
#define MAX_MARKS_PER_OBJECT	40

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CreateClientWeaponFX
//
//	PURPOSE:	Send message to client with data
//
// ----------------------------------------------------------------------- //

// DIEHARD: alternate fire makes no server marks.
// A character as well as a moveable object takes them, as a blood mark when the projectile asks for one.
// An object with user flags 0x800000 takes none, and with 0x4 as well the client makes none either.
// There is no impact ding.
void CreateClientWeaponFX(CLIENTWEAPONFX & theStruct, WFireInfo* pInfo)
{
    if (!g_pLTServer) return;

	// If this is a moveable object, set the flags of fx to ignore
	// marks and smoke...

	if (!pInfo->bAltFire)
	{
		if (IsMoveable(theStruct.hObj) || IsCharacter(theStruct.hObj))
		{
			theStruct.wIgnoreFX |= WFX_MARK | WFX_EXITMARK;

			// Create a server-side mark if applicable...

			if (CanMarkObject(theStruct.hObj))
			{
				if (theStruct.dwDH34)
				{
					CreateServerBloodMark(DH_CWFX_COPY(theStruct));
				}
				else
				{
					uint32 dwUserFlags = g_pLTServer->GetObjectUserFlags(theStruct.hObj);

					AMMO* pAmmo = g_pWeaponMgr->GetAmmo(theStruct.nAmmoId);
					if (pAmmo)
					{
						if (pAmmo->pImpactFX)
						{
							if ((WFX_MARK & pAmmo->pImpactFX->nFlags) && !(dwUserFlags & 0x800000))
							{
								CreateServerMark(DH_CWFX_COPY(theStruct));
							}
						}

						// Create an exit mark if applicable...

						if (pAmmo->pFireFX)
						{
							if ((WFX_EXITMARK & pAmmo->pFireFX->nFlags) && !(dwUserFlags & 0x800000))
							{
								CreateServerExitMark((const CLIENTWEAPONFX)theStruct);
							}
						}
					}
				}
			}
		}
	}

	uint32 dwFlags = g_pLTServer->GetObjectUserFlags(theStruct.hObj);
	if ((dwFlags & 0x800000) && (dwFlags & 0x4))
	{
		theStruct.wIgnoreFX |= WFX_MARK | WFX_EXITMARK;
	}

	if (pInfo->bAltFire)
	{
		theStruct.wIgnoreFX |= WFX_DH_ALTFIRE;
	}

	// Tell all the clients who can see this fx about the fx...

    HMESSAGEWRITE hMessage = g_pLTServer->StartInstantSpecialEffectMessage(&(theStruct.vPos));
    g_pLTServer->WriteToMessageByte(hMessage, SFX_WEAPON_ID);
    g_pLTServer->WriteToMessageObject(hMessage, theStruct.hFiredFrom);
    g_pLTServer->WriteToMessageObject(hMessage, theStruct.hObj);	// DIEHARD
    g_pLTServer->WriteToMessageByte(hMessage, theStruct.nWeaponId);
    g_pLTServer->WriteToMessageByte(hMessage, theStruct.nAmmoId);
    g_pLTServer->WriteToMessageByte(hMessage, theStruct.nSurfaceType);
    g_pLTServer->WriteToMessageWord(hMessage, theStruct.wIgnoreFX);
    g_pLTServer->WriteToMessageByte(hMessage, theStruct.nShooterId);
    g_pLTServer->WriteToMessageVector(hMessage, &(theStruct.vFirePos));
    g_pLTServer->WriteToMessageVector(hMessage, &(theStruct.vPos));
    g_pLTServer->WriteToMessageVector(hMessage, &(theStruct.vSurfaceNormal));
    g_pLTServer->WriteToMessageDWord(hMessage, theStruct.dwDH38);		// DIEHARD
    g_pLTServer->WriteToMessageObject(hMessage, theStruct.hDH3c);	// DIEHARD
    g_pLTServer->EndMessage2(hMessage, MESSAGE_NAGGLEFAST);
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CreateServerMark
//
//	PURPOSE:	Create a server side mark
//
// ----------------------------------------------------------------------- //

// DIEHARD: none while the client's marks setting is off, NOLF's otherwise
static void CreateServerMark(CLIENTWEAPONFX & theStruct)
{
	if (!DH_MARKS_ON()) return;

	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(theStruct.nAmmoId);
	if (!pAmmo) return;

	// If this isn't a GameBase object, return...

	if (!IsGameBase(theStruct.hObj)) return;

	// See if we should create a mark, or simply move one of the GameBase's
	// marks.

	// If the GameBase has the max number of marks or this mark is very close
	// to a pre-existing mark, just move that mark to the new position.

    GameBase* pObj = (GameBase*) g_pLTServer->HandleToObject(theStruct.hObj);
	if (!pObj) return;

    HOBJECT hMoveObj = LTNULL;
    HOBJECT hFarObj  = LTNULL;

	ObjectList* pMarkList = pObj->GetMarkList();
	if (pMarkList)
	{
        uint8 nNumMarks = pMarkList->m_nInList;
		ObjectLink* pLink = pMarkList->m_pFirstLink;

        LTFLOAT  fClosestMarkDist  = REGION_DIAMETER;
        LTFLOAT  fFarthestMarkDist = 0.0f;
        uint8   nNumInRegion      = 0;
        LTVector vPos;

		for (int i=0; i < nNumMarks && pLink; i++)
		{
			if (pLink->m_hObject)
			{
				HATTACHMENT hAttachment;
                if (LT_OK == g_pLTServer->FindAttachment(theStruct.hObj, pLink->m_hObject, &hAttachment))
				{
					LTransform transform;
                    g_pLTServer->Common()->GetAttachmentTransform(hAttachment, transform, LTTRUE);

					vPos = transform.m_Pos;
				}

                LTFLOAT fDist = VEC_DISTSQR(vPos, theStruct.vPos);
				if (fDist < REGION_DIAMETER)
				{
					if (fDist < fClosestMarkDist)
					{
						fClosestMarkDist = fDist;
						hMoveObj = pLink->m_hObject;
					}

					if (++nNumInRegion > MAX_MARKS_IN_REGION)
					{
						// Just move this mark to the correct pos...
						hMoveObj = hMoveObj ? hMoveObj : pLink->m_hObject;
						break;
					}
				}

				if (fDist > fFarthestMarkDist)
				{
					fFarthestMarkDist = fDist;
					hFarObj = pLink->m_hObject;
				}
			}

			pLink = pLink->m_pNext;
		}

		// If we've got the max number of marks on this object, just move
		// the closest one to the new position...

		if (nNumMarks >= MAX_MARKS_PER_OBJECT)
		{
			hMoveObj = hMoveObj ? hMoveObj : (hFarObj ? hFarObj : pMarkList->m_pFirstLink->m_hObject);
		}
		else
		{
            hMoveObj = LTNULL; // Need to create one...
		}
	}

	// Re-setup the object to move it...

	if (hMoveObj && IsKindOf(hMoveObj, "CServerMark"))
	{
        CServerMark* pMoveMark = (CServerMark*) g_pLTServer->HandleToObject(hMoveObj);
		if (!pMoveMark) return;

		// Since this mark is already attached to pObj, remove the attachment
		// (since CServerMark::Setup() will re-attach it)...

		HATTACHMENT hAttachment;
        if (LT_OK == g_pLTServer->FindAttachment(theStruct.hObj, hMoveObj, &hAttachment))
		{
            g_pLTServer->RemoveAttachment(hAttachment);
		}

        pMoveMark->Setup(DH_CWFX_COPY(theStruct));
		return;
	}


	// Okay, no luck, need to create a new mark...

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

    LTFLOAT fScaleAdjust = 1.0f;
	if (!GetImpactSprite((SurfaceType)theStruct.nSurfaceType, fScaleAdjust,
		theStruct.nAmmoId, createStruct.m_Filename, ARRAY_LEN(createStruct.m_Filename)))
	{
		return;
	}

	createStruct.m_ObjectType = OT_SPRITE;
	createStruct.m_Flags = FLAG_VISIBLE | FLAG_NOLIGHT | FLAG_ROTATEABLESPRITE;
	createStruct.m_Pos = theStruct.vPos;

    g_pLTServer->AlignRotation(&(createStruct.m_Rotation), &((LTVector)theStruct.vSurfaceNormal), LTNULL);


    HCLASS hClass = g_pLTServer->GetClass("CServerMark");
    CServerMark* pMark = (CServerMark*) g_pLTServer->CreateObject(hClass, &createStruct);
	if (!pMark) return;

	// Add the mark to the object...

	pObj->AddMark(pMark->m_hObject);


	// Randomly adjust the mark's scale to add a bit o spice...

	if (pAmmo->pImpactFX)
	{
        LTFLOAT fScale = fScaleAdjust * pAmmo->pImpactFX->fMarkScale;

        LTVector vScale;
		VEC_SET(vScale, fScale, fScale, fScale);
        g_pLTServer->ScaleObject(pMark->m_hObject, &vScale);
	}

	pMark->Setup(DH_CWFX_COPY(theStruct));
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CreateServerBloodMark
//
//	PURPOSE:	Create a server side blood mark
//
// ----------------------------------------------------------------------- //

// DIEHARD: not in NOLF. CreateServerMark's body with one of five blood sprites,
// at a fixed scale, in place of the surface's impact sprite.
static void CreateServerBloodMark(CLIENTWEAPONFX & theStruct)
{
	if (!DH_MARKS_ON()) return;

	AMMO* pAmmo = g_pWeaponMgr->GetAmmo(theStruct.nAmmoId);
	if (!pAmmo) return;

	if (!IsGameBase(theStruct.hObj)) return;

    GameBase* pObj = (GameBase*) g_pLTServer->HandleToObject(theStruct.hObj);
	if (!pObj) return;

    HOBJECT hMoveObj = LTNULL;
    HOBJECT hFarObj  = LTNULL;

	ObjectList* pMarkList = pObj->GetMarkList();
	if (pMarkList)
	{
        uint8 nNumMarks = pMarkList->m_nInList;
		ObjectLink* pLink = pMarkList->m_pFirstLink;

        LTFLOAT  fClosestMarkDist  = REGION_DIAMETER;
        LTFLOAT  fFarthestMarkDist = 0.0f;
        uint8   nNumInRegion      = 0;
        LTVector vPos;

		for (int i=0; i < nNumMarks && pLink; i++)
		{
			if (pLink->m_hObject)
			{
				HATTACHMENT hAttachment;
                if (LT_OK == g_pLTServer->FindAttachment(theStruct.hObj, pLink->m_hObject, &hAttachment))
				{
					LTransform transform;
                    g_pLTServer->Common()->GetAttachmentTransform(hAttachment, transform, LTTRUE);

					vPos = transform.m_Pos;
				}

                LTFLOAT fDist = VEC_DISTSQR(vPos, theStruct.vPos);
				if (fDist < REGION_DIAMETER)
				{
					if (fDist < fClosestMarkDist)
					{
						fClosestMarkDist = fDist;
						hMoveObj = pLink->m_hObject;
					}

					if (++nNumInRegion > MAX_MARKS_IN_REGION)
					{
						hMoveObj = hMoveObj ? hMoveObj : pLink->m_hObject;
						break;
					}
				}

				if (fDist > fFarthestMarkDist)
				{
					fFarthestMarkDist = fDist;
					hFarObj = pLink->m_hObject;
				}
			}

			pLink = pLink->m_pNext;
		}

		if (nNumMarks >= MAX_MARKS_PER_OBJECT)
		{
			hMoveObj = hMoveObj ? hMoveObj : (hFarObj ? hFarObj : pMarkList->m_pFirstLink->m_hObject);
		}
		else
		{
            hMoveObj = LTNULL;
		}
	}

	if (hMoveObj && IsKindOf(hMoveObj, "CServerMark"))
	{
        CServerMark* pMoveMark = (CServerMark*) g_pLTServer->HandleToObject(hMoveObj);
		if (!pMoveMark) return;

		HATTACHMENT hAttachment;
        if (LT_OK == g_pLTServer->FindAttachment(theStruct.hObj, hMoveObj, &hAttachment))
		{
            g_pLTServer->RemoveAttachment(hAttachment);
		}

        pMoveMark->Setup(DH_CWFX_COPY(theStruct));
		return;
	}

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

	int nBlood = GetRandom(1, 5);
	if (nBlood == 1) strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood01.spr");
	else if (nBlood == 2) strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood02.spr");
	else if (nBlood == 3) strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood03.spr");
	else if (nBlood == 4) strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood04.spr");
	else if (nBlood == 5) strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood05.spr");
	else return;

	createStruct.m_ObjectType = OT_SPRITE;
	createStruct.m_Flags = FLAG_VISIBLE | FLAG_NOLIGHT | FLAG_ROTATEABLESPRITE;
	createStruct.m_Pos = theStruct.vPos;

    g_pLTServer->AlignRotation(&(createStruct.m_Rotation), &((LTVector)theStruct.vSurfaceNormal), LTNULL);

    HCLASS hClass = g_pLTServer->GetClass("CServerMark");
    CServerMark* pMark = (CServerMark*) g_pLTServer->CreateObject(hClass, &createStruct);
	if (!pMark) return;

	pObj->AddMark(pMark->m_hObject);

    LTVector vScale;
	VEC_SET(vScale, 0.05f, 0.05f, 0.05f);
    g_pLTServer->ScaleObject(pMark->m_hObject, &vScale);

	pMark->Setup(DH_CWFX_COPY(theStruct));
}



// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CreateExitMark
//
//	PURPOSE:	Create a server side exit mark
//
// ----------------------------------------------------------------------- //

static void CreateServerExitMark(const CLIENTWEAPONFX & theStruct)
{
	SURFACE* pSurf = g_pSurfaceMgr->GetSurface((SurfaceType)theStruct.nSurfaceType);
	if (!pSurf || !pSurf->bCanShootThrough) return;

	int nMaxThickness = pSurf->nMaxShootThroughThickness;
	if (nMaxThickness < 1) return;

	// Determine if there is an "exit" surface...

	IntersectQuery qInfo;
	IntersectInfo iInfo;

    LTVector vDir = theStruct.vPos - theStruct.vFirePos;
	vDir.Norm();

    qInfo.m_From = theStruct.vPos + (vDir * (LTFLOAT)(nMaxThickness + 1));
	qInfo.m_To   = theStruct.vPos;

	qInfo.m_Flags = INTERSECT_OBJECTS | IGNORE_NONSOLID | INTERSECT_HPOLY;

	SurfaceType eType = ST_UNKNOWN;

    if (g_pLTServer->IntersectSegment(&qInfo, &iInfo))
	{
		eType = GetSurfaceType(iInfo);
		if (ShowsMark(eType))
		{
            LTRotation rNormRot;
            g_pLTServer->AlignRotation(&rNormRot, &(iInfo.m_Plane.m_Normal), LTNULL);

			CLIENTWEAPONFX exitStruct = theStruct;
			exitStruct.vPos = iInfo.m_Point + vDir;
			exitStruct.vSurfaceNormal = iInfo.m_Plane.m_Normal;

            CreateServerMark(DH_CWFX_COPY(exitStruct));
		}
	}
}
