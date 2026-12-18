// The property list a unit builds to pass settings to an object it creates, through
// ObjectCreateStruct::m_UserData. GameBase reads it back as a DHPropList.

#ifndef __DH_PROPLIST_H__
#define __DH_PROPLIST_H__

#include <stdlib.h>
#include <string.h>
#include "ltbasedefs.h"

// Its constructor, Add and destructor are in the script unit's engine glue
class DHPropListBuilder
{
public:
	DHPropListBuilder();
	DHPropListBuilder(char* szProps);
	~DHPropListBuilder();
	void Add(const class DHPropValue & item);
	void Parse(char* szProps);						// "Name=value, ..."

	uint32 m_dw[2];
};

// One named value for that list, with DHPropItem's layout
class DHPropValue
{
public:
	DHPropValue(char* szName, char* szString, int nFlags);
	~DHPropValue();

	DHPropValue(char* szName, LTVector vVec)
	{
		m_szName = (char*)malloc(strlen(szName) + 1);
		strcpy(m_szName, szName);
		m_pNext = LTNULL;
		m_eType = 1;
		m_vVec = vVec;
		m_szString = LTNULL;
	}

	DHPropValue(char* szName, int nValue)
	{
		m_szName = (char*)malloc(strlen(szName) + 1);
		strcpy(m_szName, szName);
		m_pNext = LTNULL;
		m_szString = LTNULL;
		m_nInt = nValue;
		m_dwUint = nValue;
		m_eType = 5;
	}

	DHPropValue(char* szName, LTFLOAT fValue)
	{
		m_szName = (char*)malloc(strlen(szName) + 1);
		strcpy(m_szName, szName);
		m_pNext = LTNULL;
		m_szString = LTNULL;
		m_fReal = fValue;
		m_eType = 6;
	}

	int			m_eType;
	char*		m_szName;
	DHPropValue* m_pNext;
	uint32		m_dw0c;
	LTVector	m_vVec;
	uint32		m_dw1c[3];
	char*		m_szString;
	uint32		m_dw2c[4];
	int			m_nInt;
	LTFLOAT		m_fReal;
	uint32		m_dwUint;
};

#endif
