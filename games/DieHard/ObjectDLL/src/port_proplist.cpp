// Die Hard's property lists. A unit that creates an object and wants to hand it settings
// builds a list from text ("MoveToFloor=0, ModelFile=\"script\\script.ltb\"") or by adding
// values, and passes the list's address in ObjectCreateStruct::m_UserData. The created
// object's MID_PRECREATE hands that to SetPropSource, and every property reader then asks
// the list before the engine.
//
// m_UserData is a uint32, so on x64 only the low half of the address arrives. Every live
// list is therefore registered here by its full address, and SetPropSource finds the newest
// one whose low half matches.
//
// The list's header holds 8 bytes, which on x64 is only the head pointer. The list only
// grows by prepending, so the count is the chain's length.

#include "dh_port.h"
#include "proplist_dh.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

class DHPropItem;

// The read side of the same 8 bytes, whose items have DHPropValue's layout
class DHPropList
{
public:
	int GetCount();
	DHPropItem* GetItem(int i);
	DHPropItem* Find(const char* szName);
};

namespace
{
	DHPropValue *&Head(void *pList)
	{
		static_assert(sizeof(DHPropListBuilder) >= sizeof(DHPropValue *), "the list must hold its head");
		return *reinterpret_cast<DHPropValue **>(pList);
	}

	char *Dup(const char *p)
	{
		char *q = (char *)malloc(strlen(p) + 1);
		strcpy(q, p);
		return q;
	}

	// The live lists, newest last. A script keeps one list per task for the script's life,
	// so these are unbounded. Made on first use and never freed, so lists built during
	// static initialization or destroyed at exit are safe.
	std::vector<void *> &Live()
	{
		static std::vector<void *> *s_pLive = new std::vector<void *>;
		return *s_pLive;
	}

	void Register(void *p)
	{
		Live().push_back(p);
	}

	void Unregister(void *p)
	{
		std::vector<void *> &v = Live();
		for (size_t i = v.size(); i-- > 0; )
		{
			if (v[i] == p)
			{
				v.erase(v.begin() + i);
				return;
			}
		}
	}

	// Skip white space (at most 100 characters), then copy a token
	// that ends at white space, at cDelim or at the end, up to nMax
	// characters. Fails on an empty token. Trailing white space is trimmed,
	// and *ppNext is left past the token and past cDelim if it ends there.
	bool ReadToken(char *p, char *pOut, char **ppNext, char cDelim, int nMax)
	{
		int nSkip = 0;
		while (isspace((unsigned char)p[nSkip]))
		{
			if (nSkip > 100)
				return false;
			nSkip++;
		}
		p += nSkip;
		if (!*p)
			return false;

		int n = 0;
		while (p[n] && !isspace((unsigned char)p[n]) && p[n] != cDelim)
		{
			if (n > nMax)
				return false;
			pOut[n] = p[n];
			n++;
		}
		if (!n)
			return false;

		char *pEnd = pOut + n - 1;
		while (pEnd > pOut && isspace((unsigned char)*pEnd))
			pEnd--;
		pEnd[1] = 0;

		if (p[n] == cDelim)
			n++;
		*ppNext = p + n;
		return true;
	}

	char *SkipSpace(char *p)
	{
		while (isspace((unsigned char)*p))
			p++;
		return p;
	}

	// To the end of a number (white space, a comma or the end)
	char *NumberEnd(char *p)
	{
		while (*p && !isspace((unsigned char)*p) && *p != ',')
			p++;
		return p;
	}

	// Find cOpen within 100 characters, copy what follows up to
	// cClose (at most nMax characters) and leave *ppNext past cClose.
	bool ReadBracketed(char *p, char *pOut, char cOpen, char cClose, int nMax, char **ppNext)
	{
		int i = 0;
		while (p[i] != cOpen)
		{
			if (!p[i] || ++i >= 100)
				return false;
		}
		char *q = p + i + 1;
		int n = 0;
		while (*q != cClose)
		{
			pOut[n++] = *q++;
			if (n >= nMax || !*q)
				return false;
		}
		pOut[n] = 0;
		if (ppNext)
			*ppNext = q + 1;
		return true;
	}

	// "x, y, z" or "x y z" into three floats
	bool ReadVector(char *p, float *pOut)
	{
		char *pSep = strchr(p, ',');
		if (!pSep)
			pSep = strchr(p, ' ');
		if (!pSep)
			return false;
		*pSep = 0;
		pOut[0] = (float)atof(p);
		char *pY = pSep + 1;
		pSep = strchr(pY, ',');
		if (!pSep)
			pSep = strchr(pY, ' ');
		if (!pSep)
			return false;
		*pSep = 0;
		pOut[1] = (float)atof(pY);
		pOut[2] = (float)atof(pSep + 1);
		return true;
	}

	// Where the last ParseValue stopped. The value's own field is a uint32, which cannot
	// hold an x64 pointer, so the whole pointer is kept here for AddParsed.
	char *s_pValueEnd = LTNULL;

	void SetEnd(DHPropValue *pV, char *pEnd)
	{
		s_pValueEnd = pEnd;
		pV->m_dw0c = (uint32)(uintptr_t)pEnd;
	}

	// A value's text, typed by its first character: a number
	// (type 6, with the int and unsigned forms beside the float), a quoted
	// string or a bare word (3), or <x, y, z> (1). m_dw0c is where the
	// parse stopped, which the list parser continues from.
	void ParseValue(DHPropValue *pV, char *pText)
	{
		char aBuf[0x400];
		aBuf[0] = 0;
		char *p = SkipSpace(pText);
		const char c = *p;

		if (isdigit((unsigned char)c) || c == '-')
		{
			pV->m_eType = 6;
			char *pEnd = NumberEnd(p);
			if (*pEnd)
			{
				*pEnd++ = 0;
				if (*pEnd == ',')
					pEnd++;
			}
			SetEnd(pV, pEnd);
			pV->m_szString = LTNULL;
			pV->m_fReal = (float)atof(p);
			pV->m_nInt = atoi(p);
			pV->m_dwUint = (uint32)pV->m_nInt;
		}
		else if (c == '"')
		{
			pV->m_eType = 3;
			if (!ReadBracketed(pText, aBuf, '"', '"', 0x3ff, LTNULL))
			{
				pV->m_eType = 0;
				SetEnd(pV, LTNULL);
				pV->m_szString = LTNULL;
				return;
			}
			pV->m_szString = Dup(aBuf);
			// Retail measures from the text it was given, not from the quote.
			SetEnd(pV, pText + strlen(pV->m_szString) + 2);
		}
		else if (c == '<')
		{
			pV->m_eType = 1;
			pV->m_szString = LTNULL;
			char *pEnd = LTNULL;
			if (!ReadBracketed(pText, aBuf, '<', '>', 0xff, &pEnd) || !ReadVector(aBuf, &pV->m_vVec.x))
			{
				pV->m_eType = 0;
				SetEnd(pV, LTNULL);
				return;
			}
			SetEnd(pV, pEnd);
		}
		else if (isalpha((unsigned char)c))
		{
			pV->m_eType = 3;
			char *pEnd = LTNULL;
			if (!ReadToken(pText, aBuf, &pEnd, ',', 0xff))
			{
				// Retail falls through and copies the buffer anyway, and it is
				// empty here.
				pV->m_eType = 0;
				pEnd = LTNULL;
			}
			SetEnd(pV, pEnd);
			pV->m_szString = Dup(aBuf);
		}
		else
		{
			pV->m_szString = LTNULL;
			pV->m_eType = 0;
			SetEnd(pV, LTNULL);
		}
	}
}

// With nParse, the text is parsed as a typed value, and without, it
// is the string itself.
DHPropValue::DHPropValue(char *szName, char *szString, int nParse)
{
	m_szName = Dup(szName);
	m_pNext = LTNULL;
	if (nParse)
	{
		ParseValue(this, szString);
	}
	else
	{
		m_eType = 3;
		m_szString = Dup(szString);
	}
}

// The strings, then the rest of the chain
DHPropValue::~DHPropValue()
{
	if (m_szString)
	{
		free(m_szString);
		m_szString = LTNULL;
	}
	if (m_szName)
	{
		free(m_szName);
		m_szName = LTNULL;
	}
	if (m_pNext)
	{
		delete m_pNext;
		m_pNext = LTNULL;
	}
}

namespace
{
	void Clear(void *pList)
	{
		DHPropValue *&pHead = Head(pList);
		if (pHead)
		{
			delete pHead;
			pHead = LTNULL;
		}
	}

	void Prepend(void *pList, DHPropValue *pV)
	{
		DHPropValue *&pHead = Head(pList);
		if (pHead)
			pV->m_pNext = pHead;
		pHead = pV;
	}

	// Parse one value and return where its parse stopped
	char *AddParsed(void *pList, char *szName, char *pText)
	{
		s_pValueEnd = LTNULL;
		DHPropValue *pV = new DHPropValue(szName, pText, 1);
		Prepend(pList, pV);
		return s_pValueEnd;
	}

	// "Name=value, Name=value ...". A name with no '=' runs to
	// the next white space, so `SkinFile "x"` names
	// SkinFile with the value "x", as in retail.
	void Parse(void *pList, char *szProps)
	{
		Clear(pList);
		char *p = szProps;
		while (*p)
		{
			char szName[0x100];
			if (!ReadToken(p, szName, &p, '=', 0xff))
				break;
			p = AddParsed(pList, szName, p);
			if (!p || !*p)
				break;
			p = SkipSpace(p);
			while (*p == ',' || *p == '"' || *p == '>' || *p == ')')
				p++;
		}
	}
}

DHPropListBuilder::DHPropListBuilder()
{
	memset(m_dw, 0, sizeof(m_dw));
	Register(this);
}

DHPropListBuilder::DHPropListBuilder(char *szProps)
{
	memset(m_dw, 0, sizeof(m_dw));
	Register(this);
	Parse(szProps);
}

// The member the script unit calls, which the constructor above reaches too
void DHPropListBuilder::Parse(char *szProps)
{
	::Parse(this, szProps);
}

DHPropListBuilder::~DHPropListBuilder()
{
	Clear(this);
	Unregister(this);
}

// A copy of the value, prepended
void DHPropListBuilder::Add(const DHPropValue &item)
{
	DHPropValue *pV = (DHPropValue *)operator new(sizeof(DHPropValue));
	memcpy((void *)pV, &item, sizeof(DHPropValue));
	pV->m_pNext = LTNULL;
	if (item.m_szString)
		pV->m_szString = Dup(item.m_szString);
	if (item.m_szName)
		pV->m_szName = Dup(item.m_szName);
	Prepend(this, pV);
}

int DHPropList::GetCount()
{
	int n = 0;
	for (DHPropValue *p = Head(this); p; p = p->m_pNext)
		n++;
	return n;
}

DHPropItem *DHPropList::GetItem(int i)
{
	DHPropValue *p = Head(this);
	for (int k = 0; p && k < i; k++)
		p = p->m_pNext;
	return (DHPropItem *)p;
}

// Case insensitive, newest first
DHPropItem *DHPropList::Find(const char *szName)
{
	for (DHPropValue *p = Head(this); p; p = p->m_pNext)
	{
		if (stricmp(szName, p->m_szName) == 0)
			return (DHPropItem *)p;
	}
	return LTNULL;
}

// The live list whose address's low half is dwLow, newest first, or NULL.
DHPropList *DHPort_FindPropList(uint32 dwLow)
{
	std::vector<void *> &v = Live();
	for (size_t i = v.size(); i-- > 0; )
	{
		if ((uint32)(uintptr_t)v[i] == dwLow)
			return (DHPropList *)v[i];
	}
	return LTNULL;
}
