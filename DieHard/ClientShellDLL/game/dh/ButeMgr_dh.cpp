// The client's copy of Die Hard's CButeMgr, the same code as the server's, edited where the client differs (DIEHARD marks).
// The client adds a string getter that falls back to "undefined" and an int list getter.

#include <windows.h>
#include <stddef.h>
#include "ltbasedefs.h"
#include "DHButeMgr.h"

// ----------------------------------------------------------------------- //
//	The items
// ----------------------------------------------------------------------- //

CButeItem* CButeTag::FindKey(const char* szKey)
{
	for (int i = 0; i < m_nNumKeys; i++)
	{
		if (strcmp(szKey, m_apKeys[i]->m_szName) == 0)
		{
			return m_apKeys[i];
		}
	}

	return NULL;
}

// The two scans, also in the server's copy
static inline char* DH_SkipSpace(char* p) { while (isspace(*p)) p++; return p; }
static inline char* DH_SkipWord(char* p) { while (!isspace(*p)) p++; return p; }

CButeVector::CButeVector(const char* szName, char* szValue) : CButeItem(szName)
{
	char* p;
	p = DH_SkipWord(DH_SkipSpace(szValue));
	*p = 0;
	m_vValue.x = (float)atof(szValue);

	szValue = ++p;
	while (isspace(*p)) p++;
	p = DH_SkipWord(p);
	*p = 0;
	m_vValue.y = (float)atof(szValue);

	p++;
	while (isspace(*p)) p++;
	m_vValue.z = (float)atof(p);
}

float CButeFloat::GetFloat() { return m_fValue; }
float CButeInt::GetFloat() { return (float)m_nValue; }
int CButeInt::GetInt() { return m_nValue; }
int CButeFloat::GetInt() { return 0; }

CButeIntList::CButeIntList(const char* szName, char* szValue) : CButeItem(szName)
{
	char* p = szValue;
	char* pStart = p;
	m_nNumValues = 0;
	bool bDone = false;

	do
	{
		while (isspace(*p))
		{
			if (!*p) return;
			p++;
		}
		if (!*p) return;

		while (!isspace(*++p))
		{
			if (!*p) break;
		}

		if (!*p) bDone = true;

		*p = 0;
		m_anValues[m_nNumValues++] = atoi(pStart);

		p++;
		pStart = p;
	}
	while (!bDone);
}

// ----------------------------------------------------------------------- //
//	Tags
// ----------------------------------------------------------------------- //

CButeTag::CButeTag(const char* szName)
{
	strncpy(m_szName, szName, BUTE_MAX_NAME);
	m_nNumKeys = 0;
	memset(m_apKeys, 0, sizeof(m_apKeys));
}

CButeTag::~CButeTag()
{
	for (int i = 0; i < m_nNumKeys; i++)
	{
		if (m_apKeys[i])
		{
			delete m_apKeys[i];
			m_apKeys[i] = NULL;
		}
	}
}

int CButeTag::AddKey(int nType, const char* szKey, char* szValue)
{
	if (m_nNumKeys >= BUTE_MAX_KEYS) return 1;

	CButeItem* pItem;

	switch (nType)
	{
		case BUTE_INTLIST:
			pItem = new CButeIntList(szKey, szValue);
		break;

		case BUTE_VECTOR:
			pItem = new CButeVector(szKey, szValue);
		break;

		case BUTE_FLOAT:
			pItem = new CButeFloat(szKey, szValue);
		break;

		case BUTE_INT:
			pItem = new CButeInt(szKey, szValue);
		break;

		case BUTE_STRING:
			pItem = new CButeString(szKey, szValue);
		break;

		default:
			return 1;
	}

	if (!pItem) return 1;

	m_apKeys[m_nNumKeys++] = pItem;
	return 0;
}

// ----------------------------------------------------------------------- //
//	CButeMgr
// ----------------------------------------------------------------------- //

CButeMgr::CButeMgr()
{
	m_nNumTags = 0;
	m_pCurTag = NULL;
	memset(m_aTags, 0, sizeof(m_aTags));
}

CButeMgr::~CButeMgr()
{
	Term();
}

void CButeMgr::Init(void (*pF)(const char* szMsg))
{
}

void CButeMgr::Term()
{
	for (int i = 0; i < m_nNumTags; i++)
	{
		if (m_aTags[i])
		{
			delete m_aTags[i];
			m_aTags[i] = NULL;
		}
	}

	m_nNumTags = 0;
}

int CButeMgr::AddTag(const char* szTag)
{
	if (m_nNumTags >= BUTE_MAX_TAGS) return 1;

	m_aTags[m_nNumTags] = new CButeTag(szTag);
	if (!m_aTags[m_nNumTags]) return 1;

	m_pCurTag = m_aTags[m_nNumTags++];
	return 0;
}

static char* ReadLine(char** ppData, char* szOut, int nMax, bool* pbInComment);
static int LineType(char* szLine);
static char* GetTagName(char* szLine, char* szTag, int nMax);
static int ParseKeyValue(char* szLine, char* szKey, char* szValue, int nMax);

int CButeMgr::Parse(char* pData, int nSize)
{
	bool bInComment = false;
	char szLine[1024];
	char szTag[1024];
	char szValue[1024];
	char szKey[1024];

	char* pStart = pData;

	do
	{
		ReadLine(&pData, szLine, nSize < sizeof(szLine) ? nSize : sizeof(szLine), &bInComment);

		switch (LineType(szLine))
		{
			case 2:
			{
				GetTagName(szLine, szTag, BUTE_MAX_NAME);
				if (AddTag(szTag)) return 1;
			}
			break;

			case 1:
			{
				int nType = ParseKeyValue(szLine, szKey, szValue, sizeof(szValue));
				if (m_pCurTag && m_pCurTag->AddKey(nType, szKey, szValue)) return 1;
			}
			break;
		}
	}
	while (pData - pStart < nSize);

	return 1;
}

static char* ReadLine(char** ppData, char* szOut, int nMax, bool* pbInComment)
{
	char* p = *ppData;
	bool bLineComment = false;
	bool bInComment = *pbInComment;

	while (*p != '\n' && *p && nMax)
	{
		if (*p == '/' && p[1] == '/') bLineComment = true;
		if (*p == '/' && p[1] == '*') bInComment = true;
		if (*p == '*' && p[1] == '/')
		{
			bInComment = false;
			p += 2;
			continue;
		}

		if (!bLineComment && !bInComment)
		{
			*szOut++ = *p;
			nMax--;
		}

		p++;
	}

	if (*p == '\n' || !*p) p++;
	if (*p == '\r') p++;

	*szOut = 0;
	*pbInComment = bInComment;
	*ppData = p;

	return szOut;
}

static int LineType(char* szLine)
{
	if (!*szLine) return 0;
	if (strchr(szLine, '=')) return 1;
	if (strchr(szLine, '[') && strchr(szLine, ']')) return 2;
	return 0;
}

static char* GetTagName(char* szLine, char* szTag, int nMax)
{
	char* pRet = szTag;

	while (*szLine != '[' && *szLine) szLine++;
	szLine++;

	while (*szLine != ']' && *szLine && nMax)
	{
		*szTag++ = *szLine++;
		nMax--;
	}

	*szTag = 0;
	return pRet;
}

// A key keeps a high byte character (0x80 to 0xfe) even where isspace says it is space
static inline int DH_IsHigh(int c) { return (unsigned char)c > 0x7f && (unsigned char)c != 0xff; }

static int ParseKeyValue(char* szLine, char* szKey, char* szValue, int nMax)
{
	char szBuf[1024];
	strncpy(szBuf, szLine, sizeof(szBuf));

	char* pEq = strchr(szBuf, '=');
	if (!pEq) return BUTE_ERROR;
	*pEq = 0;

	for (int i = 0; szBuf[i] && i < nMax; i++)
	{
		if (!isspace(szBuf[i]) || DH_IsHigh(szBuf[i]))
		{
			*szKey++ = szBuf[i];
		}
	}
	*szKey = 0;

	// The value moves down over its own key, an overlapping copy, so memmove
	memmove(szBuf, pEq + 1, strlen(pEq + 1) + 1);

	int nType;
	char* pStart;
	char* pEnd;

	if ((pStart = strchr(szBuf, '[')) != NULL)
	{
		pStart++;
		if (!(pEnd = strchr(pStart, ']'))) return BUTE_ERROR;
		nType = BUTE_INTLIST;
	}
	else if ((pStart = strchr(szBuf, '"')) != NULL)
	{
		pStart++;
		if (!(pEnd = strchr(pStart, '"'))) return BUTE_ERROR;
		nType = BUTE_STRING;
	}
	else if ((pStart = strchr(szBuf, '<')) != NULL)
	{
		pStart++;
		if (!(pEnd = strchr(pStart, '>'))) return BUTE_ERROR;
		nType = BUTE_VECTOR;
	}
	else
	{
		if (strchr(szBuf, '.'))
		{
			strncpy(szValue, szBuf, nMax);
			return BUTE_FLOAT;
		}
		strncpy(szValue, szBuf, nMax);
		return BUTE_INT;
	}

	*pEnd = 0;
	strncpy(szValue, pStart, nMax);
	return nType;
}

CButeTag* CButeMgr::FindTag(const char* szTag)
{
	for (int i = 0; i < m_nNumTags; i++)
	{
		if (strcmp(szTag, m_aTags[i]->m_szName) == 0)
		{
			return m_aTags[i];
		}
	}

	return NULL;
}

LTBOOL CButeMgr::Exist(const char* szTag)
{
	return FindTag(szTag) != NULL;
}

LTBOOL CButeMgr::Exist(const char* szTag, const char* szKey)
{
	CButeTag* pTag = FindTag(szTag);
	if (!pTag) return LTFALSE;

	return pTag->FindKey(szKey) != NULL;
}

const char* CButeMgr::GetString(const char* szTag, const char* szKey)
{
	CButeTag* pTag = FindTag(szTag);
	if (!pTag) return NULL;

	CButeItem* pItem = pTag->FindKey(szKey);
	if (!pItem) return NULL;

	return g_ButeMgrStrings.Add(((CButeString*)pItem)->m_szValue);
}

// DIEHARD: the client's second string getter answers the pool's copy of "undefined" where the first answers NULL
const char* CButeMgr::GetStringDef(const char* szTag, const char* szKey)
{
	CButeTag* pTag = FindTag(szTag);
	if (!pTag) return g_ButeMgrStrings.Add("undefined");

	CButeItem* pItem = pTag->FindKey(szKey);
	if (!pItem) return g_ButeMgrStrings.Add("undefined");

	const char* szRet = g_ButeMgrStrings.Add(((CButeString*)pItem)->m_szValue);
	if (!szRet) return g_ButeMgrStrings.Add("undefined");

	return szRet;
}

int CButeMgr::GetInt(const char* szTag, const char* szKey)
{
	CButeTag* pTag = FindTag(szTag);
	if (!pTag) return 0;

	CButeItem* pItem = pTag->FindKey(szKey);
	if (!pItem) return 0;

	return ((CButeNumber*)pItem)->GetInt();
}

LTVector CButeMgr::GetVector(const char* szTag, const char* szKey)
{
	LTVector vDefault(0.0f, 0.0f, 0.0f);

	CButeTag* pTag = FindTag(szTag);
	if (!pTag) return vDefault;

	CButeItem* pItem = pTag->FindKey(szKey);
	if (!pItem) return vDefault;

	return ((CButeVector*)pItem)->m_vValue;
}

float CButeMgr::GetFloat(const char* szTag, const char* szKey)
{
	CButeTag* pTag = FindTag(szTag);
	if (!pTag) return 0.0f;

	CButeItem* pItem = pTag->FindKey(szKey);
	if (!pItem) return 0.0f;

	return ((CButeNumber*)pItem)->GetFloat();
}

// DIEHARD: the client's int list getter, which reads a level's elements: the list, cut to nMax, and its length
LTBOOL CButeMgr::GetIntList(const char* szTag, const char* szKey, int* pList, int* pCount, int nMax)
{
	CButeTag* pTag = FindTag(szTag);
	if (!pTag)
	{
		*pCount = 0;
		return LTFALSE;
	}

	CButeIntList* pItem = (CButeIntList*)pTag->FindKey(szKey);
	if (!pItem)
	{
		*pCount = 0;
		return LTFALSE;
	}

	int nCount = pItem->m_nNumValues;
	if (nCount > nMax) nCount = nMax;

	for (int i = 0; i < nCount; i++)
	{
		pList[i] = pItem->m_anValues[i];
	}

	*pCount = nCount;
	return LTTRUE;
}

CButeStringPool g_ButeMgrStrings;

const char* CButeStringPool::Add(const char* szString)
{
	if ((int)strlen(szString) < 1) return NULL;

	char* pStr;
	CButeStringNode* pNode;
	for (pNode = m_pHead; pNode; pNode = pNode->m_pNext)
	{
		pStr = pNode->m_szString;
		if (strcmp(szString, pStr) == 0)
		{
			return pStr;
		}
	}

	// DIEHARD: offsetof keeps the size right where a pointer is 8 bytes
	pNode = (CButeStringNode*)malloc(offsetof(CButeStringNode, m_szString) + strlen(szString) + 1);
	pStr = pNode->m_szString;
	strcpy(pStr, szString);
	pNode->m_pNext = m_pHead;
	m_nCount++;
	m_pHead = pNode;

	return pStr;
}


CButeString::~CButeString() {}
CButeInt::~CButeInt() {}
CButeFloat::~CButeFloat() {}
CButeVector::~CButeVector() {}
CButeIntList::~CButeIntList() {}

// The encrypted form, empty in retail
int CButeMgr::Parse(char* pData, int nSize, const char* szKey)
{
	return 0;
}
