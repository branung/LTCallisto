// CClientFX, Monolith's server side ClientFX code on Die Hard's GameBase: names one effect of the effect files
// and sends it to the client. Also the list of loaded effect headers and the effect file loader.

#include "gamebase_dh.h"
#include <string.h>

// Die Hard's property reader (proplist_dh.cpp).
LTBOOL GetPropString(const char* pName, char* pBuf);
LTBOOL DH_GetPropBool(const char* pName, LTBOOL* pVal);
LTBOOL DH_PropIsSet(const char* pName);
void SetPropSource(uint32 dwSource);

// ----------------------------------------------------------------------- //
// The effect list: a head, a tail and a count; a node is the two links and the element

template <class T> struct CLinkListNode
{
	CLinkListNode() { m_pPrev = LTNULL; m_pNext = LTNULL; }

	CLinkListNode*	m_pPrev;
	CLinkListNode*	m_pNext;
	T				m_Data;
};

template <class T> class CLinkList
{
public:
	CLinkList() { m_pHead = LTNULL; m_pTail = LTNULL; m_nCount = 0; }
	~CLinkList() { RemoveAll(); }

	void RemoveAll();
	bool AddTail(T data);

	CLinkListNode<T>*	m_pHead;
	CLinkListNode<T>*	m_pTail;
	uint32				m_nCount;
};

template <class T> void CLinkList<T>::RemoveAll()
{
	CLinkListNode<T>* pNode = m_pHead;
	if (pNode)
	{
		while (pNode)
		{
			CLinkListNode<T>* pDel = pNode;
			if (pNode)
				pNode = pNode->m_pNext;
			delete pDel;
		}
		m_pHead = LTNULL;
		m_pTail = LTNULL;
	}
	m_nCount = 0;
}

// FxED's CLinkList::AddTail, with a bool result
template <class T> bool CLinkList<T>::AddTail(T data)
{
	if (!m_pTail)
	{
		m_pTail = new CLinkListNode<T>;
		if (!m_pTail) return false;

		m_pTail->m_Data = data;

		if (!m_pHead) m_pHead = m_pTail;
	}
	else
	{
		CLinkListNode<T> *pNewNode = new CLinkListNode<T>;
		if (!pNewNode) return false;

		m_pTail->m_pNext  = pNewNode;
		pNewNode->m_pPrev = m_pTail;
		pNewNode->m_Data  = data;

		m_pTail = pNewNode;
	}

	m_nCount++;
	return true;
}

// One property of an effect key, as DH_LoadFXFile reads it (LT2.5's FX_PROP: the name, the type and the data)
struct FX_PROP
{
	char	m_sName[128];
	uint32	m_nType;
	char	m_sVal[128];
};

// One file an effect uses: its kind, the engine's file type, and its name
struct FX_REZ
{
	uint32	m_nType;
	char	m_szName[128];
};

// One effect: only the name and the file list are read in this unit.
struct FX_HEADER
{
	char				m_szName[0x40];
	float				m_fTotalTime;		// the latest key end (DH_LoadFXFile)
	CLinkList<FX_REZ>	m_Rez;
};

// The loaded effects, and the server interface the effect code keeps, set by DH_ServerInit
struct FX_LIST
{
	FX_LIST();
	~FX_LIST();
	CLinkList<FX_HEADER*>	m_List;
};

static ILTServer* s_pFXServer;

bool CacheClientFX(const char* pName);
void SetClientFXMessage(LPBASECLASS pObject, const char* pName, uint32 dwFlags);

// ----------------------------------------------------------------------- //

class CClientFX : public GameBase
{
public:
	CClientFX();
	virtual ~CClientFX();

	virtual uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
	virtual uint32 ObjectMessageFn(HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead)
	{
		return GameBase::ObjectMessageFn(hSender, messageID, hRead);
	}
	virtual void TriggerMsg(HOBJECT hSender, const char* szMsg);

	void	ReadProp(ObjectCreateStruct* pStruct);

	LTBOOL	m_bStartOn;
	char	m_szFxName[0x40];
	uint32	m_dwFxFlags;			// 1 Loop, 2 SmoothShutdown
	LTBOOL	m_bLoop;
};

// The last CClientFX made, cleared by its destructor
CClientFX* g_pDHClientFX;

BEGIN_CLASS(CClientFX)
	ADD_STRINGPROP(FxName, "")
	ADD_BOOLPROP(Loop, LTTRUE)
	ADD_BOOLPROP(SmoothShutdown, LTFALSE)
	ADD_BOOLPROP(StartOn, LTTRUE)
END_CLASS_DEFAULT(CClientFX, GameBase, LTNULL, LTNULL)

FX_LIST g_ClientFX;

FX_LIST::~FX_LIST()
{
}

FX_LIST::FX_LIST()
{
}

void DH_ServerInit(ILTServer* pServer)
{
	s_pFXServer = pServer;
}

CClientFX::CClientFX() : GameBase(OT_NORMAL)
{
	g_pDHClientFX = this;
	m_dwFxFlags = 0;
	m_szFxName[0] = 0;
	m_bStartOn = LTTRUE;
	m_bLoop = LTTRUE;
}

CClientFX::~CClientFX()
{
	g_pDHClientFX = LTNULL;
}

// The properties are read after BaseClass's PRECREATE (GameBase's is
// skipped); a new effect is cached and sent at its first update.
uint32 CClientFX::EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData)
{
	switch (messageID)
	{
		case MID_PRECREATE:
		{
			uint32 dwRet = BaseClass::EngineMessageFn(messageID, pData, fData);
			ReadProp((ObjectCreateStruct*)pData);
			return dwRet;
		}

		case MID_INITIALUPDATE:
		{
			if ((uint32)fData == INITIALUPDATE_SAVEGAME) break;

			if (s_pFXServer->GetServerFlags() & SS_CACHING)
			{
				CacheClientFX(m_szFxName);
			}

			SetClientFXMessage(this, m_szFxName, m_dwFxFlags);
			return 0;
		}
	}

	return GameBase::EngineMessageFn(messageID, pData, fData);
}

// "ON" and "OFF" force the object's client updates on and off.
void CClientFX::TriggerMsg(HOBJECT hSender, const char* szMsg)
{
	uint32 dwFlags = g_pLTServer->GetObjectFlags(m_hObject);

	if (_stricmp(szMsg, "ON") == 0)
	{
		g_pLTServer->SetObjectFlags(m_hObject, dwFlags | FLAG_FORCECLIENTUPDATE);
	}
	else if (_stricmp(szMsg, "OFF") == 0)
	{
		g_pLTServer->SetObjectFlags(m_hObject, dwFlags & ~FLAG_FORCECLIENTUPDATE);
	}

	GameBase::TriggerMsg(hSender, szMsg);
}

void CClientFX::ReadProp(ObjectCreateStruct* pStruct)
{
	if (pStruct->m_UserData)
	{
		SetPropSource(pStruct->m_UserData);
	}

	if (DH_GetPropBool("StartOn", &m_bStartOn))
	{
		pStruct->m_Flags |= FLAG_FORCECLIENTUPDATE;
	}

	GetPropString("FxName", m_szFxName);

	if (DH_GetPropBool("Loop", &m_bLoop))
	{
		m_dwFxFlags |= 1;
	}

	if (DH_PropIsSet("SmoothShutdown"))
	{
		m_dwFxFlags |= 2;
	}

	if (pStruct->m_UserData)
	{
		SetPropSource(0);
	}
}

// Frees every loaded effect and empties the list.
void DH_ServerTerm()
{
	CLinkListNode<FX_HEADER*>* pNode = g_ClientFX.m_List.m_pHead;
	while (pNode)
	{
		CLinkListNode<FX_HEADER*>* pCur = pNode;
		pNode = pNode->m_pNext;
		if (pCur)
		{
			pCur->m_Data->m_Rez.RemoveAll();
			delete pCur->m_Data;
		}
	}

	g_ClientFX.m_List.RemoveAll();
}

// Reads the binary effect file the way LT2.5's ClientFX code does: a group count, then per group a key count,
// a name and a phase length, then per key its header and properties. Only what the server needs is kept: the group's
// name, its latest key end, and every "XXX|file" path property naming a sprite, a model or a sound.
// bMulti picks "MultiPlaySound" over "Sound". The file list is never freed.
bool DH_LoadFXFile(const char* pDir, const char* pFile, bool bMulti)
{
	DH_ServerTerm();

	FileEntry* pEntry = s_pFXServer->GetFileList((char*)pDir);
	if (!pEntry)
		return false;

	for (; pEntry; pEntry = pEntry->m_pNext)
	{
		if (pEntry->m_Type != TYPE_FILE || _stricmp(pFile, pEntry->m_pBaseFilename))
			continue;

		ILTStream* pStream;
		s_pFXServer->OpenFile(pEntry->m_pFullFilename, &pStream);
		if (!pStream)
			continue;

		uint32 dwNumGroups;
		pStream->Read(&dwNumGroups, 4);

		for (uint32 i = 0; i < dwNumGroups; i++)
		{
			FX_HEADER* pHeader = new FX_HEADER;
			pHeader->m_fTotalTime = 0.0f;

			uint32 dwNumFx;
			pStream->Read(&dwNumFx, 4);

			char sName[256];
			pStream->Read(sName, 128);
			strcpy(pHeader->m_szName, sName);

			uint32 dwDummy;
			pStream->Read(&dwDummy, 4);

			for (uint32 j = 0; j < dwNumFx; j++)
			{
				char sRef[256];
				pStream->Read(sRef, 128);
				pStream->Read(&dwDummy, 4);

				char ls[0x28];
				pStream->Read(ls, 0x28);

				float fTime;
				pStream->Read(&fTime, 4);
				pStream->Read(&fTime, 4);
				if (fTime > pHeader->m_fTotalTime)
					pHeader->m_fTotalTime = fTime;

				pStream->Read(&dwDummy, 4);
				pStream->Read(&dwDummy, 4);
				pStream->Read(&dwDummy, 4);
				pStream->Read(&dwDummy, 4);

				uint32 dwNumProps;
				pStream->Read(&dwNumProps, 4);

				for (uint32 k = 0; k < dwNumProps; k++)
				{
					FX_PROP prop;
					memset(prop.m_sName, 0, 128);

					uint8 nameLen;
					pStream->Read(&nameLen, 1);
					pStream->Read(prop.m_sName, nameLen);
					pStream->Read(&prop.m_nType, 4);

					switch (prop.m_nType)
					{
						case 1: pStream->Read(prop.m_sVal, 4); break;
						case 2: pStream->Read(prop.m_sVal, 4); break;
						case 3: pStream->Read(prop.m_sVal, 128); break;
						case 4: pStream->Read(prop.m_sVal, 12); break;
						case 5: pStream->Read(prop.m_sVal, 16); break;
						case 6: pStream->Read(prop.m_sVal, 8); break;
						case 7:
						{
							pStream->Read(prop.m_sVal, 128);

							char sTmp[256];
							strcpy(sTmp, prop.m_sVal);

							if (strlen(sTmp) > 4 && sTmp[3] == '|')
							{
								sTmp[3] = 0;

								if (!_stricmp(sTmp, "SPR"))
								{
									FX_REZ rez;
									strcpy(rez.m_szName, sTmp + 4);
									rez.m_nType = 1;
									pHeader->m_Rez.AddTail(rez);
								}
								else if (!_stricmp(sTmp, "ABC"))
								{
									FX_REZ rez;
									strcpy(rez.m_szName, sTmp + 4);
									rez.m_nType = 0;
									pHeader->m_Rez.AddTail(rez);
								}
								else if (!_stricmp(sTmp, "WAV"))
								{
									if (bMulti)
									{
										if (!_stricmp(prop.m_sName, "MultiPlaySound"))
										{
											FX_REZ rez;
											strcpy(rez.m_szName, sTmp + 4);
											rez.m_nType = 3;
											pHeader->m_Rez.AddTail(rez);
										}
									}
									else if (!_stricmp(prop.m_sName, "Sound"))
									{
										FX_REZ rez;
										strcpy(rez.m_szName, sTmp + 4);
										rez.m_nType = 3;
										pHeader->m_Rez.AddTail(rez);
									}

									if (!_stricmp(prop.m_sName, "ChunkSound"))
									{
										FX_REZ rez;
										strcpy(rez.m_szName, sTmp + 4);
										rez.m_nType = 3;
										pHeader->m_Rez.AddTail(rez);
									}
								}
							}
						}
						break;
					}
				}
			}

			g_ClientFX.m_List.AddTail(pHeader);
		}

		pStream->Release();
	}

	return true;
}

// Every file of the named effect is cached by its kind
bool CacheClientFX(const char* pName)
{
	if (!pName || !pName[0])
		return false;

	for (CLinkListNode<FX_HEADER*>* pNode = g_ClientFX.m_List.m_pHead; pNode; pNode = pNode->m_pNext)
	{
		if (!_stricmp(pNode->m_Data->m_szName, pName))
		{
			for (CLinkListNode<FX_REZ>* pRez = pNode->m_Data->m_Rez.m_pHead; pRez; pRez = pRez->m_pNext)
			{
				if (pRez->m_Data.m_szName[0] && strcmp(pRez->m_Data.m_szName, "..."))
				{
					switch (pRez->m_Data.m_nType)
					{
						case 0:
							s_pFXServer->CacheFile(FT_MODEL, pRez->m_Data.m_szName);
							break;
						case 1:
							s_pFXServer->CacheFile(FT_SPRITE, pRez->m_Data.m_szName);
							break;
						case 2:
							s_pFXServer->CacheFile(FT_TEXTURE, pRez->m_Data.m_szName);
							break;
						case 3:
							s_pFXServer->CacheFile(FT_SOUND, pRez->m_Data.m_szName);
							break;
					}
				}
			}
			return true;
		}
	}
	return true;
}

// The object's special effect message is the effect, id 0x34 here, the name and the flags
void SetClientFXMessage(LPBASECLASS pObject, const char* pName, uint32 dwFlags)
{
	if (!s_pFXServer)
		return;
	HMESSAGEWRITE hMessage = s_pFXServer->StartSpecialEffectMessage(pObject);
	s_pFXServer->WriteToMessageByte(hMessage, 0x34);
	s_pFXServer->WriteToMessageString(hMessage, (char*)pName);
	s_pFXServer->WriteToMessageDWord(hMessage, dwFlags);
	s_pFXServer->EndMessage(hMessage);
}

