// Die Hard's copy of NOLF's BasePolyDrawFX.cpp, edited where Die Hard differs (DIEHARD marks).
// Die Hard's CTList has no banked links, and Draw, DrawAll and the canvas callback take no ILTCustomDraw.

#include "BasePolyDrawFX_dh.h"	// Die Hard's CBasePolyDrawFX and CTList, ahead of NOLF's headers
#include "iltclient.h"

void CBasePolyDrawFX::SetPos(LTVector vPos)
{
	m_vPos = vPos;
}

LTVector CBasePolyDrawFX::GetPos() const
{
	return m_vPos;
}

void CBasePolyDrawFX::SetRot(LTRotation rRot)
{
	m_rRot = rRot;
}

LTRotation CBasePolyDrawFX::GetRot() const
{
	return m_rRot;
}

HOBJECT CBasePolyDrawFX::GetGlobalCanvaseObj()
{
	return s_hCanvasObj;
}

CBasePolyDrawFX::CBasePolyDrawFX() : CSpecialFX()
{
	m_vPos.Init();
	m_rRot.Init();
	m_Flags = 0;
	m_Flags2 = 0;

	if (!s_bListInited)
	{
        s_bListInited = LTTRUE;
        s_PolyDrawFXList.Init(LTFALSE);
	}

	s_PolyDrawFXList.Add(this);
}

// DIEHARD: two arguments, the object and the user data, as NOLF's last two.
// The SDK's CanvasDrawFn still has NOLF's three, so the pointer is cast where it is registered.
void BasePolyDrawFn(HLOCALOBJ hObj, void *pUser)
{
	if (!hObj) return;

	CBasePolyDrawFX* pFX = (CBasePolyDrawFX*)pUser;
	if (pFX )
	{
		pFX->DrawAll();
	}
}

LTBOOL CBasePolyDrawFX::s_bListInited  = LTFALSE;
HOBJECT CBasePolyDrawFX::s_hCanvasObj = LTNULL;
PolyDrawFXList CBasePolyDrawFX::s_PolyDrawFXList;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBasePolyDrawFX::CreateObject
//
//	PURPOSE:	Create object associated the object
//
// ----------------------------------------------------------------------- //

LTBOOL CBasePolyDrawFX::CreateObject(ILTClient *pClientDE)
{
    if (!CSpecialFX::CreateObject(pClientDE)) return LTFALSE;

    LTVector vPos = m_vPos;

	if (vPos.x == 0.0f && vPos.y == 0.0f && vPos.z == 0.0f)
	{
		if (m_hServerObject)
		{
			pClientDE->GetObjectPos(m_hServerObject, &vPos);
		}
	}


	// Setup the global canvas object...

	if (!s_hCanvasObj)
	{
		ObjectCreateStruct createStruct;
		INIT_OBJECTCREATESTRUCT(createStruct);

		createStruct.m_ObjectType = OT_CANVAS;
        createStruct.m_Flags = FLAG_VISIBLE | FLAG_FOGDISABLE;
		createStruct.m_Pos = vPos;

		s_hCanvasObj = m_pClientDE->CreateObject(&createStruct);
        if (!s_hCanvasObj) return LTFALSE;

		m_pClientDE->SetCanvasFn(s_hCanvasObj, (CanvasDrawFn)BasePolyDrawFn, this);
		m_pClientDE->SetCanvasRadius(s_hCanvasObj, 10000.0f);
	}

	m_Flags = FLAG_VISIBLE;

    return LTTRUE;
}


// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CBasePolyDrawFX::DrawAll
//
//	PURPOSE:	Draw all the BasePolyDrawFX objects...
//
// ----------------------------------------------------------------------- //

void CBasePolyDrawFX::DrawAll()
{
	// Draw all the fx on the static list...

	CBasePolyDrawFX** pFX = s_PolyDrawFXList.GetItem(TLIT_FIRST);

	while (pFX && *pFX)
	{
		// Only draw fx if visible...

		if ((*pFX)->m_Flags & FLAG_VISIBLE)
		{
			// Check for special flags that need to be set on the static
			// canvas object for this fx...

            uint32 dwFlags2;
            g_pLTClient->Common()->GetObjectFlags(s_hCanvasObj, OFT_Flags2, dwFlags2);

			if ((*pFX)->m_Flags2 & FLAG2_PORTALINVISIBLE)
			{
                g_pLTClient->Common()->SetObjectFlags(s_hCanvasObj, OFT_Flags2,
					dwFlags2 | FLAG2_PORTALINVISIBLE);
			}

			(*pFX)->Draw();

			// Reset old flags...

            g_pLTClient->Common()->SetObjectFlags(s_hCanvasObj, OFT_Flags2, dwFlags2);
		}

		pFX = s_PolyDrawFXList.GetItem(TLIT_NEXT);
	}
}
