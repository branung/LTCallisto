// Die Hard's blood pool special effect, which NOLF does not have (BloodPoolFX.h)

#include "dhfx.h"
#include "stdafx.h"
#include "BloodPoolFX.h"
#include "CharacterFX.h"

#pragma auto_inline(off)

CBloodPoolFX::CBloodPoolFX() : CSpecialFX()
{
	m_bCreated		= LTFALSE;
	m_vDieHardBC.Init();
	m_dwDieHardC8	= 0;
	m_hObj			= LTNULL;
	m_nType			= 0;
	m_pCharacterFX	= LTNULL;
}

CBloodPoolFX::~CBloodPoolFX()
{
	if (m_pCharacterFX)
	{
		m_pCharacterFX->DieHard_ClearBloodPool(this);
		m_pCharacterFX = LTNULL;
	}
}

LTBOOL CBloodPoolFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
	m_nType			= g_pLTClient->ReadFromMessageByte(hMessage);
	m_hObj			= g_pLTClient->ReadFromMessageObject(hMessage);
	m_fStartTime	= g_pLTClient->GetTime();
	m_pCharacterFX	= LTNULL;

	return LTTRUE;
}

LTBOOL CBloodPoolFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	if (!CSpecialFX::Init(psfxCreateStruct)) return LTFALSE;

	BLOODPOOLCREATESTRUCT* pBP = (BLOODPOOLCREATESTRUCT*)psfxCreateStruct;

	m_nType = pBP->nType;
	m_hObj	= pBP->hObj;
	strcpy(m_szSprite, pBP->szSprite);

	m_fStartTime	= g_pLTClient->GetTime();
	m_pCharacterFX	= LTNULL;

	return LTTRUE;
}

LTBOOL CBloodPoolFX::Update()
{
	if (m_bWantRemove) return LTFALSE;

	if (m_bCreated)
	{
		LTFLOAT fFrameTime = g_pLTClient->GetFrameTime();

		LTVector vScale(m_fScale, m_fScale, m_fScale);
		g_pLTClient->SetObjectScale(m_hObject, &vScale);
		g_pLTClient->SetObjectColor(m_hObject, 1.0f, 1.0f, 1.0f, m_fAlpha);

		if (m_fScale > 0.15f)
		{
			m_fAlpha -= fFrameTime * 0.2f;
			if (m_fAlpha < 0.0f)
			{
				m_fAlpha = 0.0f;
				WantRemove(LTTRUE);
			}
		}
		else
		{
			if (fFrameTime > 0.1f)
			{
				fFrameTime = 1.0f;
			}

			m_fScale += fFrameTime * 0.08f;
			if (m_fScale > 1.0f)
			{
				m_fScale = 1.0f;
			}
		}
		return LTTRUE;
	}

	{
		// DIEHARD: one exit for the path not yet created, so the two WantRemove calls share their code
		if (g_pLTClient->GetTime() - m_fStartTime > 10.0f)
		{
			WantRemove(LTTRUE);
		}
		else if (g_pLTClient->GetModelPlaybackState(m_hObj) & MS_PLAYDONE)
		{
			g_pLTClient->GetObjectPos(m_hObj, &m_vPos);

			HMODELSOCKET hSocket;
			if (m_nType)
			{
				g_pLTClient->GetModelLT()->GetSocket(m_hObj, "BloodHead", hSocket);
			}
			else
			{
				g_pLTClient->GetModelLT()->GetSocket(m_hObj, "BloodTorso", hSocket);
			}
			if (hSocket)
			{
				LTransform transform;
				g_pLTClient->GetModelLT()->GetSocketTransform(m_hObj, hSocket, transform, LTTRUE);
				m_vPos = transform.m_Pos;
			}

			CreateBloodPool();
			m_bCreated = LTTRUE;
		}
	}

	return LTTRUE;
}

LTBOOL CBloodPoolFX::CreateObject(ILTClient* pClientDE)
{
	if (CSpecialFX::CreateObject(pClientDE) && DieHard_HaveClientShell())
	{
		return LTTRUE;
	}

	return LTFALSE;
}

LTBOOL CBloodPoolFX::CreateBloodPool()
{
	ClientIntersectQuery iQuery;
	ClientIntersectInfo  iInfo;

	iQuery.m_From	= m_vPos;
	iQuery.m_From.y += 50.0f;
	iQuery.m_To		= m_vPos;
	iQuery.m_To.y	-= 128.0f;
	iQuery.m_Flags	= IGNORE_NONSOLID | INTERSECT_HPOLY;

	if (g_pLTClient->IntersectSegment(&iQuery, &iInfo))
	{
		ObjectCreateStruct createStruct;
		INIT_OBJECTCREATESTRUCT(createStruct);

		createStruct.m_ObjectType = OT_SPRITE;
		createStruct.m_Flags = FLAG_VISIBLE | FLAG_ROTATEABLESPRITE;
		strcpy(createStruct.m_Filename, "SFX\\Blood\\Sprites\\bloodpool01.spr");
		iInfo.m_Point.y += 0.1f;
		createStruct.m_Pos = iInfo.m_Point;
		g_pLTClient->AlignRotation(&createStruct.m_Rotation, &iInfo.m_Plane.m_Normal, LTNULL);

		m_hObject = g_pLTClient->CreateObject(&createStruct);

		m_fScale = 0.0001f;
		LTVector vScale(m_fScale, m_fScale, m_fScale);
		g_pLTClient->SetObjectScale(m_hObject, &vScale);

		m_fAlpha = 1.0f;
		g_pLTClient->SetObjectColor(m_hObject, 1.0f, 1.0f, 1.0f, 1.0f);
	}
	else
	{
		WantRemove(LTTRUE);
	}

	return LTTRUE;
}

#pragma auto_inline(on)

BLOODPOOLCREATESTRUCT::BLOODPOOLCREATESTRUCT()
{
	hObj	= LTNULL;
	nType	= 0;
}
