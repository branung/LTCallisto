// Die Hard's copy of NOLF's MarkSFX.cpp, with Die Hard's edits marked DIEHARD. The mark does not fade,
// a blood mark takes one of five blood sprites, and an eleventh mark in a region moves and turns the
// closest one.

#include "SpecialFXList.h"	// DIEHARD: Die Hard's, ahead of NOLF's, which dhfx.h would bring
#include "dhfx.h"	// DIEHARD: Die Hard's special FX headers and USRFLG_VISIBLE
#include "stdafx.h"
#include "MarkSFX.h"
#include "iltclient.h"
#include "ltlink.h"
#include "SurfaceFunctions.h"
#include "VarTrack.h"

#define REGION_DIAMETER			100.0f  // Squared distance actually
#define MAX_MARKS_IN_REGION		10

// DIEHARD: Die Hard's mark id in the effect manager's lists
#define DH_SFX_MARK_ID			20


VarTrack	g_cvarClipMarks;
VarTrack	g_cvarLightMarks;

MARKCREATESTRUCT::MARKCREATESTRUCT()
{
    m_Rotation.Init();
	m_vPos.Init();
	m_fScale		= 0.0f;
	nAmmoId			= 0;
	nSurfaceType	= 0;
	m_hDieHardObj	= LTNULL;
	m_dwDieHard2c	= 0;
}

CMarkSFX::CMarkSFX()
{
    m_Rotation.Init();
	VEC_INIT(m_vPos);
	m_fScale = 1.0f;
	m_nAmmoId = 0;
	m_nSurfaceType = 0;
	m_hDieHardObj = LTNULL;
	m_bBlood = LTFALSE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMarkSFX::Init
//
//	PURPOSE:	Create the mark
//
// ----------------------------------------------------------------------- //

LTBOOL CMarkSFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!psfxCreateStruct) return LTFALSE;

	CSpecialFX::Init(psfxCreateStruct);

	MARKCREATESTRUCT* pMark = (MARKCREATESTRUCT*)psfxCreateStruct;

    m_Rotation = pMark->m_Rotation;
	VEC_COPY(m_vPos, pMark->m_vPos);
	m_fScale		= pMark->m_fScale;
	m_nAmmoId		= pMark->nAmmoId;
	m_nSurfaceType	= pMark->nSurfaceType;
	m_hDieHardObj	= pMark->m_hDieHardObj;		// DIEHARD
	m_bBlood		= pMark->m_dwDieHard2c;		// DIEHARD

	if (!g_cvarClipMarks.IsInitted())
	{
        g_cvarClipMarks.Init(g_pLTClient, "ClipMarks", NULL, 1.0f);
	}

	if (!g_cvarLightMarks.IsInitted())
	{
        g_cvarLightMarks.Init(g_pLTClient, "LightMarks", NULL, 1.0f);
	}

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMarkSFX::CreateObject
//
//	PURPOSE:	Create object associated with the mark
//
// ----------------------------------------------------------------------- //

LTBOOL CMarkSFX::CreateObject(ILTClient *pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE) || !DieHard_HaveClientShell()) return LTFALSE;

	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
    if (!psfxMgr) return LTFALSE;

	// Before we create a new buillet hole see if there is already another
	// bullet hole close by that we could use instead...

	CSpecialFXList* pList = psfxMgr->GetFXList(DH_SFX_MARK_ID);
    if (!pList) return LTFALSE;

	int nNumBulletHoles = pList->GetSize();

    HOBJECT hMoveObj         = LTNULL;
    HOBJECT hObj             = LTNULL;
    LTFLOAT  fClosestMarkDist = REGION_DIAMETER;
    uint8   nNumInRegion     = 0;

    LTVector vPos;

	for (int i=0; i < nNumBulletHoles; i++)
	{
		if ((*pList)[i])
		{
			hObj = (*pList)[i]->GetObject();
			if (hObj)
			{
				pClientDE->GetObjectPos(hObj, &vPos);

                LTFLOAT fDist = VEC_DISTSQR(vPos, m_vPos);
				if (fDist < REGION_DIAMETER)
				{
					if (fDist < fClosestMarkDist)
					{
						fClosestMarkDist = fDist;
						hMoveObj = hObj;
					}

					if (++nNumInRegion > MAX_MARKS_IN_REGION)
					{
						// Just move this bullet-hole to the correct pos, and
						// remove thyself...

						pClientDE->SetObjectPos(hMoveObj, &m_vPos);
						pClientDE->SetObjectRotation(hMoveObj, &m_Rotation);	// DIEHARD
                        return LTFALSE;
					}
				}
			}
		}
	}


	// Setup the mark...

	ObjectCreateStruct createStruct;
	INIT_OBJECTCREATESTRUCT(createStruct);

    LTFLOAT fScaleAdjust = 1.0f;

	// DIEHARD: a blood mark takes one of five blood sprites
	if (m_bBlood)
	{
		int nBlood = GetRandom(1, 5);
		if (nBlood == 1)
		{
			strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood01.spr");
		}
		else if (nBlood == 2)
		{
			strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood02.spr");
		}
		else if (nBlood == 3)
		{
			strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood03.spr");
		}
		else if (nBlood == 4)
		{
			strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood04.spr");
		}
		else if (nBlood == 5)
		{
			strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\blood05.spr");
		}
		else
		{
			return LTFALSE;
		}
	}
	else if (!GetImpactSprite((SurfaceType)m_nSurfaceType, fScaleAdjust, m_nAmmoId,
		createStruct.m_Filename, ARRAY_LEN(createStruct.m_Filename)))
	{
        return LTFALSE;
	}

	createStruct.m_ObjectType = OT_SPRITE;
	createStruct.m_Flags = FLAG_VISIBLE | FLAG_ROTATEABLESPRITE;

	// Should probably force this in low detail modes...

	if (g_cvarLightMarks.GetFloat() == 0.0f)
	{
		createStruct.m_Flags |= FLAG_NOLIGHT;
	}

	VEC_COPY(createStruct.m_Pos, m_vPos);
    createStruct.m_Rotation = m_Rotation;

	m_hObject = pClientDE->CreateObject(&createStruct);

	m_fScale *= fScaleAdjust;

    LTVector vScale;
	VEC_SET(vScale, m_fScale, m_fScale, m_fScale);
	m_pClientDE->SetObjectScale(m_hObject, &vScale);

	if (g_cvarClipMarks.GetFloat() > 0)
	{
		// Clip the mark to th poly...

		IntersectQuery qInfo;
		IntersectInfo iInfo;

        LTVector vU, vR, vF;
        g_pLTClient->GetRotationVectors(&m_Rotation, &vU, &vR, &vF);

		qInfo.m_From = m_vPos + (vF * 2.0);
		qInfo.m_To   = m_vPos - (vF * 2.0);

		qInfo.m_Flags = IGNORE_NONSOLID | INTERSECT_HPOLY;

        if (g_pLTClient->IntersectSegment(&qInfo, &iInfo))
		{
            g_pLTClient->ClipSprite(m_hObject, iInfo.m_hPoly);
		}
	}

    LTFLOAT r, g, b, a;
	r = g = b = 0.5f;
	a = 1.0f;

	m_pClientDE->SetObjectColor(m_hObject, r, g, b, a);

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMarkSFX::WantRemove
//
//	PURPOSE:	If this gets called, remove the mark (this should only get
//				called if we have a server object associated with us, and
//				that server object gets removed).
//
// ----------------------------------------------------------------------- //

void CMarkSFX::WantRemove(LTBOOL bRemove)
{
	CSpecialFX::WantRemove(bRemove);

	if (!DieHard_HaveClientShell()) return;

	CSFXMgr* psfxMgr = (CSFXMgr*)DieHard_GetSFXMgr();
	if (!psfxMgr) return;

	// Tell the special fx mgr to go ahead and remove us...

	if (m_hObject)
	{
		psfxMgr->RemoveSpecialFX(m_hObject);
	}
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMarkSFX::Update
//
//	PURPOSE:	DIEHARD: the mark stays
//
// ----------------------------------------------------------------------- //

LTBOOL CMarkSFX::Update()
{
	return LTTRUE;
}

