// The client's copy of Die Hard's own bute manager (ButeMgr_dh.cpp) and the CGameButeMgr base built on it.
// The server has its own copy.

#ifndef __DHBUTEMGR_H__
#define __DHBUTEMGR_H__

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "ltbasetypes.h"

#define BUTE_MAX_NAME		40
#define BUTE_MAX_TAGS		1024
#define BUTE_MAX_KEYS		1000
#define BUTE_MAX_STRING		260
#define BUTE_MAX_INTS		255

enum ButeValueType
{
	BUTE_NONE		= 0,
	BUTE_STRING		= 3,
	BUTE_INT		= 4,
	BUTE_FLOAT		= 5,
	BUTE_VECTOR		= 6,
	BUTE_INTLIST	= 7,
	BUTE_ERROR		= 8
};

// The items, tags and manager, as the server's
class CButeItem
{
	public :

		CButeItem(const char* szName) { strncpy(m_szName, szName, BUTE_MAX_NAME); }
		virtual ~CButeItem() {}

		char		m_szName[BUTE_MAX_NAME];
};

class CButeNumber : public CButeItem
{
	public :

		CButeNumber(const char* szName) : CButeItem(szName) {}

		virtual float	GetFloat() = 0;
		virtual int		GetInt() = 0;
};

class CButeString : public CButeItem
{
	public :

		CButeString(const char* szName, const char* szValue) : CButeItem(szName)
		{
			strncpy(m_szValue, szValue, BUTE_MAX_STRING);
		}

		virtual ~CButeString();

		char		m_szValue[BUTE_MAX_STRING];
};

class CButeInt : public CButeNumber
{
	public :

		CButeInt(const char* szName, const char* szValue) : CButeNumber(szName)
		{
			m_nValue = atoi(szValue);
		}

		virtual ~CButeInt();

		virtual float	GetFloat();
		virtual int		GetInt();

		int			m_nValue;
};

class CButeFloat : public CButeNumber
{
	public :

		CButeFloat(const char* szName, const char* szValue) : CButeNumber(szName)
		{
			m_fValue = (float)atof(szValue);
		}

		virtual ~CButeFloat();

		virtual float	GetFloat();
		virtual int		GetInt();

		float		m_fValue;
};

class CButeVector : public CButeItem
{
	public :

		CButeVector(const char* szName, char* szValue);

		virtual ~CButeVector();

		LTVector	m_vValue;
};

class CButeIntList : public CButeItem
{
	public :

		CButeIntList(const char* szName, char* szValue);

		virtual ~CButeIntList();

		int			m_anValues[BUTE_MAX_INTS];
		int			m_nNumValues;
};

class CButeTag
{
	public :

		CButeTag(const char* szName);
		virtual ~CButeTag();

		CButeItem*	FindKey(const char* szKey);
		int			AddKey(int nType, const char* szKey, char* szValue);

		char		m_szName[BUTE_MAX_NAME];
		int			m_nNumKeys;
		CButeItem*	m_apKeys[BUTE_MAX_KEYS];
};

class CButeMgr
{
	public :

		CButeMgr();
		virtual ~CButeMgr();

		void		Init(void (*pF)(const char* szMsg));
		void		Term();

		int			Parse(char* pData, int nSize);
		// The encrypted form, empty in retail
		int			Parse(char* pData, int nSize, const char* szKey);

		CButeTag*	FindTag(const char* szTag);

		LTBOOL		Exist(const char* szTag);
		LTBOOL		Exist(const char* szTag, const char* szKey);

		const char*	GetString(const char* szTag, const char* szKey);
		const char*	GetStringDef(const char* szTag, const char* szKey);	// "undefined" if absent
		int			GetInt(const char* szTag, const char* szKey);
		LTVector	GetVector(const char* szTag, const char* szKey);
		float		GetFloat(const char* szTag, const char* szKey);
		// The client's int list getter: (tag, key, list, count out, capacity)
		LTBOOL		GetIntList(const char* szTag, const char* szKey, int* pList, int* pCount, int nMax);

	protected :

		int			AddTag(const char* szTag);

		int			m_nNumTags;
		CButeTag*	m_aTags[BUTE_MAX_TAGS];
		CButeTag*	m_pCurTag;
};

// The pool GetString answers from: one malloc'd node per distinct string
struct CButeStringNode
{
	CButeStringNode*	m_pNext;
	char				m_szString[4];
};

class CButeStringPool
{
	public :

		CButeStringPool() { m_pHead = NULL; m_nCount = 0; }
		~CButeStringPool()
		{
			while (m_pHead)
			{
				CButeStringNode* pNode = m_pHead;
				m_pHead = pNode->m_pNext;
				pNode->m_pNext = NULL;
				free(pNode);
			}
		}

		const char*	Add(const char* szString);

		int					m_nCount;
		CButeStringNode*	m_pHead;
};

extern CButeStringPool g_ButeMgrStrings;

void GBM_DisplayError(const char* szMsg);

class CGameButeMgr
{
	public :

		virtual LTBOOL Init(const char* szAttributeFile="") = 0;

		CGameButeMgr();	// Out of line in the client

		virtual ~CGameButeMgr() { m_buteMgr.Term(); }

	protected :

		CButeMgr	m_buteMgr;
		char		m_szAttributeFile[_MAX_PATH];

		char*		m_pCryptKey;
		LTBOOL		m_bInRezFile;

		LTBOOL		Parse(const char* sButeFile);
};

#endif // __DHBUTEMGR_H__
