// The client's push table and its entries (AIPushTable_dh.cpp)

#ifndef __AIPUSHTABLE_DH_H__
#define __AIPUSHTABLE_DH_H__

#include "ltbasedefs.h"

// One table entry
struct DHPUSHENTRY
{
	HOBJECT		m_hObj;
	uint32		m_dw4;
	uint32		m_dwId;	// Sent to the server in message 0xf6
	uint8		m_Pad0c[0x44 - 0x0c];
	uint32		m_dwFlags;	// Bit 0, the entry is skipped
	uint32		m_dw48;
};

class CDHPushTable
{
public:
	LTBOOL	PushOut(LTVector* pPos, LTVector* pVel);

	DHPUSHENTRY	m_aEntries[200];	// Entry 0 is never tested
	int			m_nEntries;
};

#endif
