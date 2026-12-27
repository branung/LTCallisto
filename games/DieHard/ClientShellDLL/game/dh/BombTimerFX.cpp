// Die Hard's bomb clock, which NOLF does not have (BombFX.h)

#include "dhfx.h"
#include "stdafx.h"
#include "BombFX.h"

BOMBTIMERCREATESTRUCT::BOMBTIMERCREATESTRUCT()
{
	memset(this, 0, sizeof(BOMBTIMERCREATESTRUCT));
}

CBombTimerFX::CBombTimerFX() : CSpecialFX()
{
	m_nMinutes		= 0;
	m_nSeconds10	= 0;
	m_nSeconds1		= 0;
	m_fLifetime		= 0.0f;
	m_fStartTime	= 0.0f;
	m_fDieHard44	= 0.0f;
	m_fDieHard48	= 0.0f;
	m_hMinutes		= 0;
	m_hSeconds10	= 0;
	m_hSeconds1		= 0;
	m_bOn			= LTFALSE;
	m_bFrozen		= LTTRUE;
}

CBombTimerFX::~CBombTimerFX()
{
}

LTBOOL CBombTimerFX::Init(HLOCALOBJ hServObj, HMESSAGEREAD hMessage)
{
	return LTTRUE;
}

LTBOOL CBombTimerFX::Init(SFXCREATESTRUCT* psfxCreateStruct)
{
	CSpecialFX::Init(psfxCreateStruct);

	BOMBTIMERCREATESTRUCT cs = *((BOMBTIMERCREATESTRUCT*)psfxCreateStruct);

	m_fLifetime = cs.fLifetime;
	if (cs.fLifetime > 599.0f)
	{
		m_fLifetime = 599.0f;
	}

	m_bFrozen = LTFALSE;

	HMODELNODE hNode = INVALID_MODEL_NODE;
	while (g_pLTClient->GetNextModelNode(GetServerObj(), hNode, &hNode) == LT_OK)
	{
		char szName[64] = "";
		g_pLTClient->GetModelNodeName(GetServerObj(), hNode, szName, 64);

		if (_stricmp(szName, "Minute") == 0)
		{
			m_hMinutes = hNode;
		}
		else if (_stricmp(szName, "Second10") == 0)
		{
			m_hSeconds10 = hNode;
		}
		else if (_stricmp(szName, "Second1") == 0)
		{
			m_hSeconds1 = hNode;
		}
	}

	// LT2.5's callback shape on Jupiter's
	g_pLTClient->ModelNodeControl(GetServerObj(), DH_NodeControlThunk<&CBombTimerFX::NodeControlFn>, this);

	m_fUpdateDelta	= 1.0f;
	m_bOn			= LTTRUE;
	m_fStartTime	= g_pLTClient->GetTime();
	m_nMinutes		= 0xff;
	m_nSeconds10	= 0xff;
	m_nSeconds1		= 0xff;

	Update();

	m_bOn = LTFALSE;

	return LTTRUE;
}

void CBombTimerFX::AdjustNextUpdateTime(LTFLOAT fDelta)
{
	m_fStartTime	+= fDelta;
	m_fDieHard44	+= fDelta;
	m_fDieHard48	+= fDelta;

	CSpecialFX::AdjustNextUpdateTime(fDelta);
}

void CBombTimerFX::SetLifetime(LTFLOAT fLifetime)
{
	m_nMinutes		= 0xff;
	m_nSeconds10	= 0xff;
	m_nSeconds1		= 0xff;
	m_fLifetime		= fLifetime;
}

LTBOOL CBombTimerFX::Update()
{
	if (m_bWantRemove) return LTFALSE;

	if (m_bOn)
	{
		// LT2.5's callback shape on Jupiter's
		g_pLTClient->ModelNodeControl(GetServerObj(), DH_NodeControlThunk<&CBombTimerFX::NodeControlFn>, this);

		uint8 nMinutes		= m_nMinutes;
		uint8 nSeconds10	= m_nSeconds10;
		uint8 nSeconds1		= m_nSeconds1;

		UpdateDigits();

		if (nMinutes != m_nMinutes)
		{
			LTVector vAxis(1.0f, 0.0f, 0.0f);
			Mat_SetupRot(&m_mMinutes, &vAxis, MATH_CIRCLE * ((LTFLOAT)(m_nMinutes - 1) * 0.1f));
		}

		if (nSeconds10 != m_nSeconds10)
		{
			LTVector vAxis(1.0f, 0.0f, 0.0f);
			Mat_SetupRot(&m_mSeconds10, &vAxis, MATH_CIRCLE * ((LTFLOAT)(m_nSeconds10 - 1) * 0.1f));
		}

		if (nSeconds1 != m_nSeconds1)
		{
			LTVector vAxis(1.0f, 0.0f, 0.0f);
			Mat_SetupRot(&m_mSeconds1, &vAxis, MATH_CIRCLE * ((LTFLOAT)(m_nSeconds1 - 1) * 0.1f));
		}

		if (!m_nMinutes && !m_nSeconds1 && !m_nSeconds10)
		{
			Expire();
		}
	}

	return LTTRUE;
}

void CBombTimerFX::NodeControlFn(HOBJECT hObj, HMODELNODE hNode, LTMatrix *pGlobalMat, void *pUserData)
{
	((CBombTimerFX*)pUserData)->NodeControl(hNode, pGlobalMat);
}

void CBombTimerFX::NodeControl(HMODELNODE hNode, LTMatrix *pGlobalMat)
{
	LTMatrix mTemp;

	if (hNode == m_hMinutes)
	{
		MatMul(&mTemp, pGlobalMat, &m_mMinutes);
		*pGlobalMat = mTemp;
	}
	else if (hNode == m_hSeconds10)
	{
		MatMul(&mTemp, pGlobalMat, &m_mSeconds10);
		*pGlobalMat = mTemp;
	}
	else if (hNode == m_hSeconds1)
	{
		MatMul(&mTemp, pGlobalMat, &m_mSeconds1);
		*pGlobalMat = mTemp;
	}
}

void CBombTimerFX::UpdateDigits()
{
	LTFLOAT fTime = g_pLTClient->GetTime();
	LTFLOAT fLeft;

	if (m_bFrozen)
	{
		fLeft = m_fLifetime;
	}
	else
	{
		fLeft = (m_fStartTime + m_fLifetime) - fTime;
	}

	if (fLeft < 0.0f)
	{
		CSpecialFX::WantRemove(LTTRUE);
		return;
	}

	if (fLeft < 60.0f) m_nMinutes = 0;
	if (fLeft < 10.0f) m_nSeconds10 = 0;

	if (fLeft >= 60.0f)
	{
		m_nMinutes = (uint8)(fLeft * (1.0f/60.0f));
		fLeft -= m_nMinutes * 60;
	}

	m_nSeconds10 = (uint8)(fLeft * 0.1f);
	m_nSeconds1  = (uint8)(fLeft - m_nSeconds10 * 10);
}

void CBombTimerFX::TurnOn()
{
	m_fStartTime	= g_pLTClient->GetTime();
	m_bOn			= LTTRUE;
}

void CBombTimerFX::TurnOff()
{
	m_bOn = LTFALSE;
}

LTBOOL CBombTimerFX::OnServerMessage(HMESSAGEREAD hMessage)
{
	if (!CSpecialFX::OnServerMessage(hMessage)) return LTFALSE;

	HSTRING hStr = g_pLTClient->ReadFromMessageHString(hMessage);
	char* pMsg = m_pClientDE->GetStringData(hStr);
	if (!pMsg) return LTFALSE;

	if (strcmp(pMsg, "ON") == 0)
	{
		m_fStartTime	= g_pLTClient->GetTime();
		m_bOn			= LTTRUE;
	}

	if (strcmp(pMsg, "OFF") == 0)
	{
		m_bOn = LTFALSE;
	}

	if (strcmp(pMsg, "REMOVE") == 0)
	{
		CSpecialFX::WantRemove(LTTRUE);
	}

	return LTTRUE;
}

void CBombTimerFX::Expire()
{
	HMESSAGEWRITE hMessage = g_pLTClient->StartMessage(0x8a);
	g_pLTClient->WriteToMessageObject(hMessage, m_hServerObject);
	g_pLTClient->EndMessage2(hMessage, 0);
}
