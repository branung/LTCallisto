// Sense events: DHAISense's constructors with arguments, which fill the event and hand it straight
// to the AI manager's Broadcast, and Send.

#include "characterai_dh.h"

void DHAISense::Send(int nTo)
{
	if (g_pDHAIMgr) g_pDHAIMgr->Broadcast(nTo, this);
}

DHAISense::DHAISense(int nTo, int eType)
{
	m_eType = eType;
	if (g_pDHAIMgr) g_pDHAIMgr->Broadcast(nTo, this);
}

DHAISense::DHAISense(int nTo, int eType, LTFLOAT fRadius)
{
	m_eType = eType;
	m_fRadius = fRadius;
	if (g_pDHAIMgr) g_pDHAIMgr->Broadcast(nTo, this);
}

DHAISense::DHAISense(int nTo, int eType, HOBJECT hSource)
{
	m_hOther = LTNULL;
	m_eType = eType;
	m_hSource = hSource;
	if (g_pDHAIMgr) g_pDHAIMgr->Broadcast(nTo, this);
}

DHAISense::DHAISense(int nTo, int eType, LTVector vPos)
{
	m_eType = eType;
	m_vPos.x = vPos.x;
	m_vPos.y = vPos.y;
	m_vPos.z = vPos.z;
	if (g_pDHAIMgr) g_pDHAIMgr->Broadcast(nTo, this);
}

DHAISense::DHAISense(int nTo, int eType, LTVector vPos, LTFLOAT fRadius)
{
	m_eType = eType;
	m_vPos.x = vPos.x;
	m_vPos.y = vPos.y;
	m_vPos.z = vPos.z;
	m_fRadius = fRadius;
	if (g_pDHAIMgr) g_pDHAIMgr->Broadcast(nTo, this);
}
