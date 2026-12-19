// The dialogue manager. The script's "dlg" command hands Start its property list: the line in the player's language,
// who says it, where and how the client shows it, and the sound. IsDone answers the script's wait.

#include "characterai_dh.h"
#include "dialogmgr_dh.h"
#include <string.h>

LTRESULT FindNamedObject(const char* szName, HOBJECT& hObject, LTBOOL bMultipleOkay);
LTBOOL IsAI(HOBJECT hObject);
LTBOOL IsPlayer(HOBJECT hObject);
HOBJECT DH_GetObjectOf(BaseClass* pObj);
void DH_AIStopAll();
void DH_GetLanguageDir(char* szDir);
HLTSOUND DH_AISayString(CharacterAI* pAI, HSTRING hString);
HLTSOUND DH_AIPlayDialog(CCharacter* pChar, char* szSound);
LTBOOL DH_AIIsSilent(CharacterAI* pAI);

// The player (playerobj_dh.cpp's)
class CPlayerObj;
extern CPlayerObj* g_pDHPlayerObj;

// A property item's value as an int (characterai3_dh.cpp's).
inline int DH_ItemInt(DHPropItem* p)
{
	switch (p->m_eType)
	{
		case 5: return p->m_nInt;
		case 6: return (int)p->m_fReal;
		case 7: return p->m_dwUint;
	}
	return 0;
}

DHDialogMgr g_DHDialogMgr;

DHDialogMgr::DHDialogMgr()
{
	m_n339c = 6;
	m_n33a0 = 6;
	m_nLines = 0;
	strcpy(m_szFont, "font1");
	m_fTime = 0.0f;
	m_n3388 = 0;
	m_n338c = 0;
	m_n3390 = 0;
	m_nChar = 0;
	m_bWaitDone = LTTRUE;
	memset(m_aChars, 0, sizeof(m_aChars));
	m_nPriority = 2;
}

void DHDialogMgr::Load(HMESSAGEREAD hRead, uint32 dwLoadFlags)
{
	// By its members, because the 32-bit offsets move on x64
	hRead->ReadRawFL(&m_bySaveMark + 1, (uint8*)(&m_nPriority + 1) - (uint8*)(&m_bySaveMark + 1));

	HOBJECT hSpeaker;
	hRead->ReadObjectFL(hSpeaker);

	for (int i = 0; i < 3; i++)
	{
		hRead->ReadObjectFL(m_aChars[i].m_hObject);
	}

	m_pSpeaker = hSpeaker ? (CharacterAI*)g_pLTServer->HandleToObject(hSpeaker) : LTNULL;
}

void DHDialogMgr::Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags)
{
	// By its members, because the 32-bit offsets move on x64
	hWrite->WriteRaw(&m_bySaveMark + 1, (uint8*)(&m_nPriority + 1) - (uint8*)(&m_bySaveMark + 1));
	hWrite->WriteObject(m_pSpeaker ? DH_GetObjectOf(m_pSpeaker) : LTNULL);

	for (int i = 0; i < 3; i++)
	{
		hWrite->WriteObject(m_aChars[i].m_hObject);
	}
}

// An AI is going: forget it as a speaker (aiglue_dh.cpp's DH_AIRemoved).
void DHDialogMgr::Forget(HOBJECT hObj, CharacterAI* pAI)
{
	for (int i = 0; i < 3; i++)
	{
		if (m_aChars[i].m_hObject == hObj) m_aChars[i].m_hObject = LTNULL;
	}

	if (m_pSpeaker == pAI) m_pSpeaker = LTNULL;
}

// The lines to the clients
void DHDialogMgr::Send(int nChar)
{
	HMESSAGEWRITE hMessage = g_pLTServer->StartMessage(LTNULL, 0xd2);
	if (!hMessage) return;

	g_pLTServer->WriteToMessageByte(hMessage, 5);
	g_pLTServer->WriteToMessageByte(hMessage, 0);
	g_pLTServer->WriteToMessageObject(hMessage, m_aChars[nChar].m_hObject);
	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_nLines);

	for (int i = 0; i < m_nLines; i++)
	{
		// Freed here and below, where retail leaks both
		HSTRING hLine = g_pLTServer->CreateString(m_aszLines[i]);
		g_pLTServer->WriteToMessageHString(hMessage, hLine);
		g_pLTServer->FreeString(hLine);
	}

	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_aChars[nChar].m_nOrigin);
	g_pLTServer->WriteToMessageByte(hMessage, (uint8)m_aChars[nChar].m_nAlign);
	g_pLTServer->WriteToMessageVector(hMessage, &m_aChars[nChar].m_vPos);
	HSTRING hFont = g_pLTServer->CreateString(m_szFont);
	g_pLTServer->WriteToMessageHString(hMessage, hFont);
	g_pLTServer->FreeString(hFont);
	g_pLTServer->WriteToMessageFloat(hMessage, m_fTime);
	g_pLTServer->EndMessage2(hMessage, MESSAGE_GUARANTEED);

	m_nLines = 0;
	m_fTime = 0.0f;
}

// A "dlg" line. A lower priority than the line showing is dropped; "stopall"
// stops every AI talking and ends the line; without "go" (or a line) the
// wait ends at once.
void DHDialogMgr::Start(HOBJECT hObj, DHPropList* pProps)
{
	int nPriority = 2;
	DHPropItem* pItem = pProps->Find("priority");
	if (pItem) nPriority = DH_ItemInt(pItem);
	if (nPriority < m_nPriority) return;

	if (pProps->Find("stopall"))
	{
		DH_AIStopAll();
		m_fEndTime = g_pLTServer->GetTime() - 1.0f;
		return;
	}

	char szLanguage[100];
	DH_GetLanguageDir(szLanguage);
	pItem = pProps->Find(szLanguage);
	if (pItem && pItem->GetString())
	{
		strcpy(m_aszLines[m_nLines], pItem->GetString());
		m_nLines++;
	}

	pItem = pProps->Find("charsel");
	if (pItem)
	{
		int nChar = DH_ItemInt(pItem);
		if (nChar < 0 || nChar >= 3) return;
		m_nChar = nChar;
	}

	pItem = pProps->Find("origin");
	if (pItem) m_aChars[m_nChar].m_nOrigin = DH_ItemInt(pItem);

	pItem = pProps->Find("align");
	if (pItem) m_aChars[m_nChar].m_nAlign = DH_ItemInt(pItem);

	pItem = pProps->Find("waitdone");
	if (pItem) m_bWaitDone = DH_ItemInt(pItem);

	pItem = pProps->Find("loc");
	if (pItem)
	{
		m_aChars[m_nChar].m_nOrigin = DH_ItemInt(pItem);
		m_aChars[m_nChar].m_nAlign = m_aChars[m_nChar].m_nOrigin;
	}

	pItem = pProps->Find("font");
	if (pItem) strcpy(m_szFont, pItem->GetString());

	pItem = pProps->Find("time");
	if (pItem) m_fTime = pItem->GetReal();

	pItem = pProps->Find("pos");
	if (pItem)
	{
		m_aChars[m_nChar].m_vPos.x = pItem->m_vVec.x;
		m_aChars[m_nChar].m_vPos.y = pItem->m_vVec.y;
	}

	pItem = pProps->Find("file");
	if (pItem) strcpy(m_szFile, pItem->GetString());

	pItem = pProps->Find("object");
	if (pItem) FindNamedObject(pItem->GetString(), m_aChars[m_nChar].m_hObject, LTTRUE);

	pItem = pProps->Find("go");
	if (!pItem || !m_nLines)
	{
		m_fEndTime = -100000000000.0f;
		m_bWaitDone = LTFALSE;
		return;
	}

	int nChar = DH_ItemInt(pItem);
	if (!m_aChars[nChar].m_hObject)
	{
		m_pSpeaker = LTNULL;
		m_bWaitDone = LTFALSE;
		return;
	}

	if (IsAI(m_aChars[nChar].m_hObject))
	{
		m_pSpeaker = (CharacterAI*)g_pLTServer->HandleToObject(m_aChars[nChar].m_hObject);
	}
	else if (IsPlayer(m_aChars[nChar].m_hObject))
	{
		m_pSpeaker = LTNULL;
	}
	else
	{
		m_pSpeaker = LTNULL;
		m_bWaitDone = LTFALSE;
		return;
	}

	HSTRING hFile = g_pLTServer->CreateString(m_szFile);
	HLTSOUND hSound;
	if (m_pSpeaker)
	{
		hSound = DH_AISayString(m_pSpeaker, hFile);
	}
	else
	{
		hSound = DH_AIPlayDialog((CCharacter*)g_pDHPlayerObj, m_szFile);
	}

	if (m_fTime == 0.0f)
	{
		g_pLTServer->GetSoundDuration(hSound, &m_fTime);
	}

	m_fEndTime = g_pLTServer->GetTime() + m_fTime;
	m_bWaitDone = LTTRUE;
	g_pLTServer->FreeString(hFile);
	Send(nChar);
	m_nPriority = nPriority;
}

// The script's wait on a line: done when it was not waited on, when its time
// is up, or when the AI saying it has finished.
LTBOOL DHDialogMgr::IsDone()
{
	if (!m_bWaitDone || g_pLTServer->GetTime() > m_fEndTime)
	{
		m_nPriority = 0;
		return LTTRUE;
	}
	if ((m_pSpeaker && DH_AIIsSilent(m_pSpeaker)) || (!m_bWaitDone && !m_pSpeaker))
	{
		m_nPriority = 0;
		return LTTRUE;
	}
	return LTFALSE;
}

void DHSoundFilter::Write(HMESSAGEWRITE hWrite)
{
	hWrite->WriteStringAsHString(m_szName);
	hWrite->WriteByte((uint8)m_nParams);
	hWrite->WriteByte((uint8)m_bActive);

	for (int i = 0; i < m_nParams; i++)
	{
		hWrite->WriteStringAsHString(m_aszParams[i]);
		hWrite->WriteFloat(m_afValues[i]);
	}
}
