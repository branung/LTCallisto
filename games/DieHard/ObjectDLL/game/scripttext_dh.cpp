// Die Hard's text helpers for the script files and the property lists. The script loader
// reads a file a line at a time with DH_ReadLine and splits each line with the token readers,
// and the property list parser uses the same readers on "Name=value, ..." text.

#include "ltbasedefs.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "proplist_dh.h"

// One line of a script: comments (/* */) dropped, leading white space
// skipped, blank lines counted. Answers whether a line ended outside a
// comment; a nested or stray comment mark answers false and leaves the
// position alone.
LTBOOL DH_ReadLine(char** ppText, char* pOut, int* pnLeft, int* pnLine)
{
	char* p = *ppText;
	int nLeft = *pnLeft;
	int nLine = *pnLine;
	LTBOOL bStarted = LTFALSE;
	LTBOOL bResult = LTFALSE;
	LTBOOL bComment = LTFALSE;

	while (1)
	{
		if (nLeft <= 0) goto done;

		char c = *p;
		if (c == '/' && p[1] == '*')
		{
			if (bComment) return LTFALSE;
			bComment = LTTRUE;
		}

		if (c == '*' && p[1] == '/')
		{
			if (!bComment) return LTFALSE;
			bComment = LTFALSE;
			p += 2;
			nLeft -= 2;
			continue;
		}

		if (c == '\n')
		{
			p++;
			nLeft--;
			if (*p == '\r')
			{
				p++;
				nLeft--;
			}

			if (*p == '\t')
			{
				p++;
				nLeft--;
			}

			bResult = !bComment;
			if (bResult) goto done;

			if (!bStarted) nLine++;
			continue;
		}

		if (bComment)
		{
			p++;
			nLeft--;
		}
		else
		{
			if (!bStarted)
			{
				if (isspace(c))
				{
					p++;
					nLeft--;
					continue;
				}

				bStarted = LTTRUE;
			}

			*pOut++ = c;
			p++;
			nLeft--;
		}
	}

done:
	*pOut = 0;
	*ppText = p;
	*pnLeft = nLeft;
	*pnLine = nLine;
	return bResult;
}

// The next word, up to white space.
LTBOOL DH_ReadWord(char* pText, char* pOut, char** ppNext)
{
	int i = 0;
	while (isspace(pText[i])) i++;
	pText += i;

	int n = 0;
	while (pText[n] && !isspace(pText[n]))
	{
		pOut[n] = pText[n];
		n++;
	}

	if (!n) return LTFALSE;

	pOut[n] = 0;
	*ppNext = pText + n;
	return LTTRUE;
}

// The next token, up to white space or the delimiter (which is consumed),
// trailing white space trimmed; at most 100 leading spaces and nMax
// characters.
LTBOOL DH_ReadToken(char* pText, char* pOut, char** ppNext, char cDelim, int nMax)
{
	int i = 0;
	while (isspace(pText[i]))
	{
		if (i > 100) return LTFALSE;
		i++;
	}
	pText += i;

	int n = 0;
	while (pText[n] && !isspace(pText[n]) && pText[n] != cDelim)
	{
		if (n > nMax) return LTFALSE;
		pOut[n] = pText[n];
		n++;
	}

	if (!n) return LTFALSE;

	pOut += n - 1;
	while (isspace(*pOut)) pOut--;
	pOut[1] = 0;

	if (pText[n] == cDelim) n++;
	*ppNext = pText + n;
	return LTTRUE;
}

char DH_FirstChar(char* pText)
{
	int i = 0;
	while (isspace(pText[i])) i++;
	return pText[i];
}

char* DH_SkipSpace(char* pText)
{
	int i = 0;
	while (isspace(pText[i])) i++;
	return &pText[i];
}

// To the end of a number: white space, a comma or the end.
char* DH_NumberEnd(char* pText)
{
	int i = 0;
	while (pText[i] && !isspace(pText[i]) && pText[i] != ',') i++;
	return &pText[i];
}

// What lies between cOpen (within 100 characters) and cClose, at most nMax
// characters; ppNext, when given, is past cClose.
LTBOOL DH_ReadBracketed(char* pText, char* pOut, char cOpen, char cClose, int nMax, char** ppNext)
{
	int i = 0;
	while (pText[i] != cOpen)
	{
		if (!pText[i]) return LTFALSE;
		i++;
		if (i >= 100) return LTFALSE;
	}

	pText += i + 1;
	int n = 0;
	while (pText[n] != cClose)
	{
		pOut[n] = pText[n];
		n++;
		if (n >= nMax) return LTFALSE;
		if (!pText[n]) return LTFALSE;
	}

	pOut[n] = 0;
	if (ppNext)
	{
		*ppNext = pText + n + 1;
	}

	return LTTRUE;
}

LTBOOL DH_ReadFloat(char* pText, LTFLOAT* pfValue)
{
	*pfValue = (LTFLOAT)atof(pText);
	return LTTRUE;
}

LTBOOL DH_ReadQuoted(char* pText, char* pOut, int nMax)
{
	return DH_ReadBracketed(pText, pOut, '"', '"', nMax, LTNULL);
}

// "x, y, z" or "x y z" into three floats (the text is cut up in place).
LTBOOL DH_ReadFloats(char* pText, LTFLOAT* pfValues)
{
	char* pSep = strchr(pText, ',');
	if (!pSep)
	{
		pSep = strchr(pText, ' ');
		if (!pSep) return LTFALSE;
	}

	*pSep = 0;
	*pfValues++ = (LTFLOAT)atof(pText);

	char* pNext = pSep + 1;
	pSep = strchr(pNext, ',');
	if (!pSep)
	{
		pSep = strchr(pNext, ' ');
		if (!pSep) return LTFALSE;
	}

	*pSep = 0;
	pfValues[0] = (LTFLOAT)atof(pNext);
	pfValues[1] = (LTFLOAT)atof(pSep + 1);
	return LTTRUE;
}

LTBOOL DH_ReadVector(char* pText, LTVector* pvValue)
{
	return DH_ReadFloats(pText, &pvValue->x);
}
