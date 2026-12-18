// Die Hard's CSpecialFX, whose member functions are out of line.
// The bodies are NOLF's inline ones from SpecialFX.h, with changes marked DIEHARD.

#include "SpecialFX.h"	// DIEHARD: this directory's copy, ahead of NOLF's
#include "stdafx.h"

#pragma auto_inline(off)

CSpecialFX::CSpecialFX()
{
    m_bWantRemove       = LTFALSE;
    m_pClientDE         = LTNULL;
    m_hObject           = LTNULL;
    m_hServerObject     = LTNULL;
	m_fUpdateDelta		= 0.1f;	// DIEHARD: 0.1, not 0.001
	m_fNextUpdateTime	= 0.0f;
	m_vLastServPos.Init();
	m_vVel.Init();
}

// DIEHARD: out of line, and also expanded into the deleting destructor, which the derived destructors call
#pragma auto_inline(on)

CSpecialFX::~CSpecialFX()
{
	CSpecialFX::Term();
}

#pragma auto_inline(off)

void CSpecialFX::Term()
{
	if (m_pClientDE && m_hObject)
	{
		m_pClientDE->DeleteObject(m_hObject);
        m_hObject = LTNULL;
	}
}

LTBOOL CSpecialFX::CreateObject(ILTClient* pClientDE)
{
    if (!pClientDE) return LTFALSE;
	m_pClientDE = pClientDE;

	if (m_hServerObject)
	{
		m_pClientDE->GetObjectPos(m_hServerObject, &m_vLastServPos);
	}

    return LTTRUE;
}

LTBOOL CSpecialFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hRead)
{
    if (!hRead) return LTFALSE;

	m_hServerObject = hServObj;

    return LTTRUE;
}

LTBOOL CSpecialFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
    if (!psfxCreateStruct) return LTFALSE;

	m_hServerObject = psfxCreateStruct->hServerObj;

    return LTTRUE;
}

LTBOOL CSpecialFX::Update()
{
	// Calculate our server-object's velocity...

	if (m_hServerObject && m_pClientDE)
	{
        LTVector vPos;
		m_pClientDE->GetObjectPos(m_hServerObject, &vPos);

		m_vVel = vPos - m_vLastServPos;
		m_vVel /= m_pClientDE->GetFrameTime();

		m_vLastServPos = vPos;
	}

    return LTTRUE;
}

void CSpecialFX::AdjustNextUpdateTime(LTFLOAT fDelta)
{
	m_fNextUpdateTime += fDelta;
}

void CSpecialFX::WantRemove(LTBOOL bRemove)
{
	m_bWantRemove = bRemove;
    if (m_bWantRemove) m_hServerObject = LTNULL;
}

HLOCALOBJ CSpecialFX::GetObject() const { return m_hObject; }

HLOCALOBJ CSpecialFX::GetServerObj() const { return m_hServerObject; }

LTFLOAT CSpecialFX::GetUpdateDelta() const { return m_fUpdateDelta; }

void CSpecialFX::HandleTouch(CollisionInfo *pInfo, float forceMag) {}
void CSpecialFX::OnModelKey(HLOCALOBJ hObj, ArgList *pArgs) {}

LTBOOL CSpecialFX::OnServerMessage(HMESSAGEREAD hMessage) { return (!!hMessage); }

