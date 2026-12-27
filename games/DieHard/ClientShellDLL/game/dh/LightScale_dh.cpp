// The client shell's light scale object, NOLF's CLightScaleMgr cut to one effect, and the sound filter
// object it allocates, NOLF's CGameClientShell::OnPlaySound taken out of the shell

#include "GameClientShell_dh.h"
#include "iltmessage.h"
#include "iltsoundmgr.h"

CDHSoundFilterMgr* g_pDieHardSoundFilter = LTNULL;

// ----------------------------------------------------------------------- //
// The light scale object
// ----------------------------------------------------------------------- //

LTBOOL CDHLightScale::Init()
{
	m_vScale.Init(1.0f, 1.0f, 1.0f);
	m_bColor = LTFALSE;
	m_n20 = 0;

	return LTTRUE;
}

void CDHLightScale::Term()
{
	m_vScale.Init(1.0f, 1.0f, 1.0f);
	m_bColor = LTFALSE;
	Apply();
}

void CDHLightScale::SetColor(float fR, float fG, float fB, int n)
{
	m_bColor = LTTRUE;
	m_vColor.x = fR;
	m_vColor.y = fG;
	m_vColor.z = fB;
	m_n0c = n;
	Apply();
}

void CDHLightScale::ClearLightScale(float fR, float fG, float fB, int n)
{
	m_bColor = LTFALSE;
	Apply();
}

void CDHLightScale::Apply()
{
	LTVector vScale, vColor;
	if (m_bColor)
	{
		vColor = m_vColor;
		vColor *= m_vScale;
		g_pLTClient->SetGlobalLightScale(&vColor);
	}
	else
	{
		vScale = m_vScale;
		g_pLTClient->SetGlobalLightScale(&vScale);
	}
}

void CDHLightScale::Save(ILTMessage* pMsg, uint32 dwFlags)
{
	pMsg->WriteVector(m_vScale);
	pMsg->WriteDWord(m_bColor);
	pMsg->WriteRaw(this, 0x14);
	pMsg->WriteByte(m_n20);
}

void CDHLightScale::Load(ILTMessage* pMsg, uint32 dwFlags)
{
	Term();

	m_vScale = pMsg->ReadVector();
	m_bColor = pMsg->ReadDWord();
	pMsg->ReadRawFL(this, 0x14);
	m_n20 = pMsg->ReadByte();

	Apply();
}

int CDHLightScale::IsDark()
{
	return m_n20;
}

// ----------------------------------------------------------------------- //
// The sound filter object
// ----------------------------------------------------------------------- //

void CDHSoundFilterMgr::ResetFilters()
{
	m_Filter2.bEnabled = LTFALSE;
	m_Filter1.bEnabled = LTTRUE;
}

CDHSoundFilterMgr::CDHSoundFilterMgr()
{
	m_pCurFilter = &m_Filter2;
	m_Filter2.bEnabled = LTFALSE;
	m_nCurFilter = 1;
	strcpy(m_Filter1.szFilterName, "LowPass Filter");
	m_Filter1.nNumVars = 1;
	strcpy(m_Filter1.szVars[0], "LowPass Cutoff");
	m_Filter1.fValues[0] = 500.0f;
	m_Filter1.bEnabled = LTTRUE;

	m_EnvB.f14 = 1.0f;
	m_EnvB.f0c = 0.2f;
	m_EnvB.n08 = 0;
	m_EnvB.f04 = 1.0f;
	m_EnvB.n00 = 0x1f;
	m_EnvB.f10 = 2.0f;

	m_EnvA.f14 = 1.0f;
	m_EnvA.n08 = 0x16;
	m_EnvA.n00 = 0x1f;
	m_EnvA.f0c = 0.2f;
	m_EnvA.f10 = 5.0f;
	m_b544 = LTTRUE;
	m_EnvA.f04 = 1.0f;

	m_pCurEnv = LTNULL;
	m_nCurEnv = 0;
	m_b548 = LTFALSE;

	g_pDieHardSoundFilter = this;
}

CDHSoundFilterMgr::~CDHSoundFilterMgr()
{
	g_pDieHardSoundFilter = LTNULL;
}

// Flag 0x2000, a Die Hard play sound flag, marks a sound to leave unfiltered
LTBOOL CDHSoundFilterMgr::OnPlaySound(PlaySoundInfo* pPSI)
{
	if (!pPSI) return LTFALSE;
	if (!pPSI->m_hSound) return LTFALSE;

	if (!m_pCurFilter->bEnabled || (pPSI->m_dwFlags & 0x2000)) return LTTRUE;

	ILTClientSoundMgr* pSoundMgr = (ILTClientSoundMgr*)g_pLTClient->SoundMgr();

	pSoundMgr->SetSoundFilter(pPSI->m_hSound, m_pCurFilter->szFilterName);
	for (int i = 0; i < m_pCurFilter->nNumVars; i++)
	{
		pSoundMgr->SetSoundFilterParam(pPSI->m_hSound, m_pCurFilter->szVars[i], m_pCurFilter->fValues[i]);
	}

	return LTTRUE;
}

void CDHSoundFilterMgr::EnableEnvironment(LTBOOL b)
{
	m_b544 = b;
	Update();
}

void CDHSoundFilterMgr::SetUnderWater(LTBOOL b)
{
	m_b548 = b;
	Update();
}

void CDHSoundFilterMgr::Update()
{
	if (m_b548)
	{
		m_pCurFilter = &m_Filter1;
		m_nCurFilter = 2;
	}
	else
	{
		m_pCurFilter = &m_Filter2;
		m_nCurFilter = 1;
	}

	if (m_b544)
	{
		if (m_b548)
		{
			m_pCurEnv = &m_EnvA;
			m_nCurEnv = 2;
		}
		else
		{
			m_pCurEnv = &m_EnvB;
			m_nCurEnv = 1;
		}
	}
	else
	{
		m_pCurEnv = LTNULL;
		m_nCurEnv = 0;
	}
}

void CDHSoundFilterMgr::SetEnv(int nWhich, DHSOUNDENV* pEnv)
{
	DHSOUNDENV* pDest = LTNULL;

	switch (nWhich)
	{
		case 1:	pDest = &m_EnvB; break;
		case 2:	pDest = &m_EnvA; break;
	}

	if (!pEnv || !pDest) return;

	if (pEnv->n08 != 0xff)		pDest->n08 = pEnv->n08;
	if (pEnv->f0c != 255.0f)	pDest->f0c = pEnv->f0c;
	if (pEnv->f10 != 255.0f)	pDest->f10 = pEnv->f10;
	if (pEnv->f14 != 255.0f)	pDest->f14 = pEnv->f14;
}

void DHSOUNDFILTER::Read(ILTMessage* pMsg)
{
	pMsg->ReadHStringAsStringFL(szFilterName, 100);
	nNumVars = pMsg->ReadByte();
	bEnabled = pMsg->ReadByte();

	for (int i = 0; i < nNumVars; i++)
	{
		pMsg->ReadHStringAsStringFL(szVars[i], 50);
		fValues[i] = pMsg->ReadFloat();
	}
}

void CDHSoundFilterMgr::ReadFilter(ILTMessage* pMsg)
{
	int nWhich = pMsg->ReadByte();

	if (nWhich == 1)
	{
		m_Filter2.Read(pMsg);
	}
	else if (nWhich == 2)
	{
		m_Filter1.Read(pMsg);
	}
}

// The object is read back whole from its second byte, and the two pointers rebuilt from the indices
void CDHSoundFilterMgr::Load(ILTMessage* pMsg)
{
	pMsg->ReadRawFL((uint8*)this + 1, 0x55b);

	m_pCurFilter = (m_nCurFilter == 1) ? &m_Filter2 : &m_Filter1;

	m_pCurEnv = LTNULL;
	if (m_nCurEnv)
	{
		m_pCurEnv = (m_nCurEnv == 1) ? &m_EnvB : &m_EnvA;
	}
}

void CDHSoundFilterMgr::Save(ILTMessage* pMsg)
{
	pMsg->WriteRaw((uint8*)this + 1, 0x55b);
}
