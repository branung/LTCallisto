// The client shell's effect DLL manager, an early copy of LithTech's ClientFX manager, which
// NOLF 2 shipped as CClientFXMgr. Where Die Hard differs from Might and Magic IX's copy:
//  * Init takes the client interface and stores it in g_pLTClient as well;
//  * the special effects are ids 0x34 (on an object) and 0x35 (at a place),
//    and an id that is neither still goes on to play the (unread) name;
//  * LoadFxGroups computes the loop flag properly and never frees the file list;
//  * the frame pass calls fxSetParams without testing it.

#include <windows.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmessage.h"
#include "iltstream.h"

extern ILTClient* g_pLTClient;

#include "ClientFXMgr_dh.h"

#ifdef DH_PORT_CLIENTFX	// The effect module's exports, linked in
extern "C"
{
	int		fxGetNum();
	FX_REF	fxGetRef(int nFx);
	void	fxSetMultiplay(bool bMultiplay);
	void	fxSetDetail(float fDetail);
	void	fxSetPlayer(HOBJECT hPlayer);
	void	fxSetParams(FX_PARAMS *pParams);
}
#endif

static DWORD g_dwID;

inline uint32 GetUniqueID() { return g_dwID++; }

ILTClient *CClientFXMgr::s_pClientDE;

// ----------------------------------------------------------------------- //

CClientFXMgr::CClientFXMgr()
{
	m_f00 = 0.02f;
	m_tmCur = 0.0f;
	m_pfnSetMultiplay = NULL;
	m_pfnSetDetail = NULL;
}

CClientFXMgr::~CClientFXMgr()
{
	Term();
}

// Every ..\*.fxd beside the game's directory is an effect DLL
bool CClientFXMgr::Init(ILTClient *pClientDE)
{
	g_pLTClient = pClientDE;
	s_pClientDE = pClientDE;

#ifdef DH_PORT_CLIENTFX
	// The effect module is linked into the shell, so there is no .fxd to find
	return LoadFxDll((char *)"clientfx.fxd");
#endif

	struct _finddata_t fd;
	// A find handle is pointer sized; long is 32 bits on x64 Windows
	intptr_t hFind = _findfirst("..\\*.fxd", &fd);
	if (hFind != -1)
	{
		do
		{
			if (!LoadFxDll(fd.name))
				return false;
		}
		while (_findnext(hFind, &fd) == 0);
	}
	return true;
}

void CClientFXMgr::Term()
{
	m_collRefs.Term();

	// The instances being played, each with its effects
	CLinkListNode<CLIENTFX_INSTANCE *> *pInstNode = m_collActiveGroupFX.GetHead();
	while (pInstNode)
	{
		CLinkListNode<FX_LINK> *pFxNode = pInstNode->m_Data->m_collActiveFX.GetHead();
		while (pFxNode)
		{
			pFxNode->m_Data.m_pFX->Term();
			pFxNode = pFxNode->m_pNext;
		}
		delete pInstNode->m_Data;
		pInstNode = pInstNode->m_pNext;
	}
	m_collActiveGroupFX.Term();

	// The parked instances
	pInstNode = m_collParked.GetHead();
	while (pInstNode)
	{
		delete pInstNode->m_Data;
		pInstNode = pInstNode->m_pNext;
	}
	m_collParked.Term();

	// The groups, each with its keys
	CLinkListNode<FX_GROUP *> *pGroupNode = m_collGroupFX.GetHead();
	while (pGroupNode)
	{
		CLinkListNode<FX_KEY *> *pKeyNode = pGroupNode->m_Data->m_collFx.GetHead();
		while (pKeyNode)
		{
			delete pKeyNode->m_Data;
			pKeyNode = pKeyNode->m_pNext;
		}
		delete pGroupNode->m_Data;
		pGroupNode = pGroupNode->m_pNext;
	}
	m_collGroupFX.Term();
}

FX_KEY::~FX_KEY()
{
}

FX_GROUP::~FX_GROUP()
{
}

// Loads one effect DLL and lists what it can make; true whatever happens
bool CClientFXMgr::LoadFxDll(char *pName)
{
#ifdef DH_PORT_CLIENTFX
	// The six exports Die Hard looks up, called directly because the module is linked in
	m_pfnSetMultiplay = (FX_SETFUNC)fxSetMultiplay;
	m_pfnSetDetail = fxSetDetail;
	m_pfnSetPlayer = (FX_SETFUNC)fxSetPlayer;
	m_pfnSetParams = fxSetParams;

	int nFx = fxGetNum();
	for (int i = 0; i < nFx; i++)
	{
		FX_REF ref = fxGetRef(i);
		m_collRefs.AddTail(ref);
	}

	return true;
#else
	char sName[256];
	sprintf(sName, "%s", pName);

	HINSTANCE hInst = LoadLibrary(sName);
	if (!hInst)
		return true;

	FX_GETNUM pfnNum = (FX_GETNUM)GetProcAddress(hInst, "fxGetNum");
	if (!pfnNum)
		return true;

	FX_GETREF pfnRef = (FX_GETREF)GetProcAddress(hInst, "fxGetRef");
	if (!pfnRef)
		return true;

	FX_SETFUNC pfnSetMultiplay = (FX_SETFUNC)GetProcAddress(hInst, "fxSetMultiplay");
	if (!pfnSetMultiplay)
		return true;

	FX_SETDETAILFUNC pfnSetDetail = (FX_SETDETAILFUNC)GetProcAddress(hInst, "fxSetDetail");
	if (!pfnSetDetail)
		return true;

	FX_SETFUNC pfnSetPlayer = (FX_SETFUNC)GetProcAddress(hInst, "fxSetPlayer");
	if (!pfnSetPlayer)
		return true;

	FX_SETPARAMSFUNC pfnSetParams = (FX_SETPARAMSFUNC)GetProcAddress(hInst, "fxSetParams");
	if (!pfnSetParams)
		return true;

	m_pfnSetMultiplay = pfnSetMultiplay;
	m_pfnSetDetail = pfnSetDetail;
	m_pfnSetPlayer = pfnSetPlayer;
	m_pfnSetParams = pfnSetParams;

	int nFx = pfnNum();
	for (int i = 0; i < nFx; i++)
	{
		FX_REF ref = pfnRef(i);
		m_collRefs.AddTail(ref);
	}

	return true;
#endif
}

CBaseFX *CClientFXMgr::CreateFX(char *pName, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps)
{
	CBaseFX *pFX = NULL;

	FX_REF *pRef = FindFX(pName);
	if (pRef)
	{
		pFX = pRef->m_pfnCreate();
		if (pFX)
		{
			pData->m_dwID = GetUniqueID();
			if (pFX->Init(g_pLTClient, pData, pProps))
			{
				pFX->Update(g_pLTClient->GetTime());
			}
			else
			{
				pFX->Term();
				pFX = NULL;
			}
		}
	}
	return pFX;
}

bool CClientFXMgr::PreUpdateAllActiveFX(HOBJECT hCamera)
{
	float tmCur = g_pLTClient->GetTime();

	CLinkListNode<CLIENTFX_INSTANCE *> *pInstNode = m_collActiveGroupFX.GetHead();
	while (pInstNode)
	{
		CLinkListNode<FX_LINK> *pActiveNode = pInstNode->m_Data->m_collActiveFX.GetHead();
		while (pActiveNode)
		{
			pActiveNode->m_Data.m_pFX->PreUpdate(tmCur);
			pActiveNode = pActiveNode->m_pNext;
		}
		pInstNode = pInstNode->m_pNext;
	}
	return true;
}

bool CClientFXMgr::UpdateAllActiveFX(bool bAppHasFocus, HOBJECT hCamera)
{
	HCONSOLEVAR hVar = g_pLTClient->GetConsoleVar("UpdateClientFX");
	if (hVar && g_pLTClient->GetVarValueFloat(hVar) == 0.0f)
		return true;

	hVar = g_pLTClient->GetConsoleVar("GlobalDetail");
	if (hVar)
	{
		float fDetail;
		switch ((int)g_pLTClient->GetVarValueFloat(hVar))
		{
			case 0: fDetail = 0.15f; break;
			case 1: fDetail = 0.5f; break;
			case 2: fDetail = 1.0f; break;
		}
		m_pfnSetDetail(fDetail);
	}

	m_Params.m_bAppFocus = bAppHasFocus;
	m_pfnSetParams(&m_Params);

	float tmCur = g_pLTClient->GetTime();
	m_tmCur = tmCur;

	CLinkListNode<CLIENTFX_INSTANCE *> *pInstNode = m_collActiveGroupFX.GetHead();
	while (pInstNode)
	{
		CLIENTFX_INSTANCE *pInst = pInstNode->m_Data;

		CLinkListNode<FX_LINK> *pActiveNode = pInst->m_collActiveFX.GetHead();
		while (pActiveNode)
		{
			CLinkListNode<FX_LINK> *pDelNode = NULL;
			CBaseFX *pFX = pActiveNode->m_Data.m_pFX;
			if (pFX)
			{
				bool bShutdown = (tmCur >= pFX->m_tmActualEnd || pFX->m_dwState == FS_SHUTDOWN);
				if (pActiveNode->m_Data.m_pRef->m_bContinualLoop && pInst->m_bLoop)
					bShutdown = false;

				if (pInst->m_bShutdown)
				{
					pFX->SetParent(NULL);
					pFX->m_dwState = FS_SHUTDOWN;
					bShutdown = true;
				}

				if (bShutdown)
				{
					if (pFX->IsFinished())
					{
						pDelNode = pActiveNode;
						pFX->Term();
					}
					else
					{
						pFX->SetParent(NULL);
						pFX->m_hCamera = hCamera;
						pFX->m_dwState = FS_SHUTDOWN;
						pFX->Update(tmCur);
					}
				}
				else
				{
					pFX->m_hCamera = hCamera;
					pFX->Update(tmCur);
				}
			}

			pActiveNode = pActiveNode->m_pNext;
			if (pDelNode)
				pInst->m_collActiveFX.Remove(pDelNode);
		}

		if (pInst->m_bShutdown && pInst->m_collNewFX.GetHead())
			pInst->m_collNewFX.RemoveAll();

		CLinkListNode<CLIENTFX_INSTANCE *> *pDelInstNode = NULL;
		if (pInst->m_collNewFX.GetHead())
		{
			CLinkListNode<FX_KEY *> *pKeyNode = pInst->m_collNewFX.GetHead();
			while (pKeyNode)
			{
				FX_KEY *pKey = pKeyNode->m_Data;
				if (tmCur - pInst->m_tmStart >= pKey->m_tmStart)
				{
					FX_BASEDATA fxData;
					memset(&fxData, 0, sizeof(fxData));

					fxData.m_tmStart = pKey->m_tmStart + pInst->m_tmStart;
					fxData.m_tmEnd = pKey->m_tmEnd + pInst->m_tmStart;
					fxData.m_dwReps = pKey->m_dw10;
					fxData.m_vPos = pInst->m_vPos;
					fxData.m_dwID = pInst->m_dwID;
					fxData.m_hTarget = pInst->m_hTarget;

					if (pInst->m_bUseTargetData)
					{
						fxData.m_bUseTargetData = true;
						fxData.m_vTargetPos = pInst->m_vTargetPos;
						fxData.m_vTargetNorm = pInst->m_vTargetNorm;
					}

					if (pInst->m_sNode[0])
						strcpy(fxData.m_sNode, pInst->m_sNode);

					fxData.m_hCamera = hCamera;
					fxData.m_hParent = pInst->m_hObject30;
					if (!fxData.m_hParent && pInst->m_hParent)
						fxData.m_hParent = pInst->m_hParent;

					if (pKey->m_bLinked)
					{
						CLinkListNode<FX_LINK> *pLinkNode = pInst->m_collActiveFX.GetHead();
						while (pLinkNode)
						{
							if (pLinkNode->m_Data.m_dwID == pKey->m_dwLinkedID)
							{
								if (pInst->ExistFX(pLinkNode->m_Data.m_pFX))
								{
									fxData.m_hParent = pLinkNode->m_Data.m_pFX->m_hObject;
									strcpy(fxData.m_sNode, pKey->m_sLinkedNodeName);
								}
								break;
							}
							pLinkNode = pLinkNode->m_pNext;
						}
					}

					CBaseFX *pNewFX = CreateFX(pKey->m_pFxRef->m_sName, &fxData, &pKey->m_collProps);
					if (pNewFX)
					{
						FX_LINK link;
						link.m_dwID = pKey->m_dwID;
						link.m_pFX = pNewFX;
						link.m_pRef = pKey;
						pInst->m_collActiveFX.AddHead(link);
					}

					CLinkListNode<FX_KEY *> *pDelKeyNode = pKeyNode;
					pKeyNode = pKeyNode->m_pNext;
					pInst->m_collNewFX.Remove(pDelKeyNode);
				}
				else
				{
					pKeyNode = pKeyNode->m_pNext;
				}
			}
		}
		else if (tmCur - pInst->m_tmStart > pInst->m_pGroup->m_tmTotalTime)
		{
			if (pInst->m_bLoop && !pInst->m_bShutdown)
			{
				CLinkListNode<FX_KEY *> *pFxNode = pInst->m_pGroup->m_collFx.GetHead();
				while (pFxNode)
				{
					if (!pFxNode->m_Data->m_bContinualLoop)
						pInst->m_collNewFX.AddTail(pFxNode->m_Data);
					pFxNode = pFxNode->m_pNext;
				}
				pInst->m_tmStart = tmCur;
			}
			else if (!pInst->m_collActiveFX.GetSize())
			{
				delete pInst;
				pDelInstNode = pInstNode;
			}
		}

		pInstNode = pInstNode->m_pNext;
		if (pDelInstNode)
			m_collActiveGroupFX.Remove(pDelInstNode);
	}

	return true;
}

void CClientFXMgr::ShutdownClientFX(CLIENTFX_INSTANCE *pFxGroup)
{
	CLinkListNode<CLIENTFX_INSTANCE *> *pActiveNode = m_collActiveGroupFX.GetHead();
	while (pActiveNode)
	{
		if (pActiveNode->m_Data == pFxGroup)
		{
			HOBJECT hReplaceParent = NULL;
			bool bSmooth = pActiveNode->m_Data->m_bSmoothShutdown;
			pActiveNode->m_Data->m_bShutdown = true;
			if (bSmooth)
			{
				LTVector vPos;
				if (pFxGroup->m_hObject30)
					g_pLTClient->GetObjectPos(pFxGroup->m_hObject30, &vPos);
				else
					vPos = pFxGroup->m_vPos;

				ObjectCreateStruct ocs;
				INIT_OBJECTCREATESTRUCT(ocs);

				ocs.m_ObjectType = OT_NORMAL;
				ocs.m_Pos = vPos;
				ocs.m_Flags = 0;

				pFxGroup->m_hObject80 = g_pLTClient->CreateObject(&ocs);
				if (pFxGroup->m_hObject80)
					hReplaceParent = pFxGroup->m_hObject80;
			}

			CLinkListNode<FX_LINK> *pFxNode = pActiveNode->m_Data->m_collActiveFX.GetHead();
			while (pFxNode)
			{
				CBaseFX *pFX = pFxNode->m_Data.m_pFX;
				if (pFX)
				{
					pFX->SetParent(hReplaceParent);
					if (!hReplaceParent)
						pFX->Term();
				}
				pFxNode = pFxNode->m_pNext;
			}

			if (!hReplaceParent)
				pActiveNode->m_Data->m_collActiveFX.RemoveAll();
			return;
		}
		pActiveNode = pActiveNode->m_pNext;
	}

	pActiveNode = m_collActiveGroupFX.GetHead();
	while (pActiveNode)
	{
		if (pActiveNode->m_Data == pFxGroup)
		{
			pActiveNode->m_Data->m_bShutdown = true;
			return;
		}
		pActiveNode = pActiveNode->m_pNext;
	}
}

// Reads the effect groups of the file pFile in the directory pDir
bool CClientFXMgr::LoadFxGroups(const char *pDir, const char *pFile)
{
	FileEntry *pEntry = g_pLTClient->GetFileList((char *)pDir);
	if (!pEntry)
		return false;

	while (pEntry)
	{
		if (pEntry->m_Type == TYPE_FILE && !stricmp(pFile, pEntry->m_pBaseFilename))
		{
			ILTStream *pFxFile;
			g_pLTClient->OpenFile(pEntry->m_pFullFilename, &pFxFile);
			if (pFxFile)
			{
				uint32 dwNumGroups;
				pFxFile->Read(&dwNumGroups, sizeof(uint32));

				for (uint32 i = 0; i < dwNumGroups; i++)
				{
					FX_GROUP *pFxGroup = new FX_GROUP;

					uint32 dwNumKeys;
					pFxFile->Read(&dwNumKeys, sizeof(uint32));
					pFxFile->Read(pFxGroup->m_sName, 128);
					uint32 dwUnknown;
					pFxFile->Read(&dwUnknown, sizeof(uint32));

					for (uint32 j = 0; j < dwNumKeys; j++)
					{
						FX_KEY *pKey = new FX_KEY;

						char sTmp[128];
						pFxFile->Read(sTmp, 128);
						pKey->m_pFxRef = FindFX(sTmp);

						pFxFile->Read(&pKey->m_dwID, sizeof(uint32));

						LINK_STATUS ls;
						pFxFile->Read(&ls, sizeof(LINK_STATUS));
						pKey->m_bLinked = ls.m_bLinked;
						pKey->m_dwLinkedID = ls.m_dwLinkedID;
						strcpy(pKey->m_sLinkedNodeName, ls.m_sLinkedNodeName);

						pFxFile->Read(&pKey->m_tmStart, sizeof(float));
						pFxFile->Read(&pKey->m_tmEnd, sizeof(float));
						pFxFile->Read(&pKey->m_dw10, sizeof(uint32));

						uint32 dwDummy;
						pFxFile->Read(&dwDummy, sizeof(uint32));
						pFxFile->Read(&dwDummy, sizeof(uint32));
						pFxFile->Read(&dwDummy, sizeof(uint32));

						uint32 dwNumProps;
						pFxFile->Read(&dwNumProps, sizeof(uint32));

						for (uint32 k = 0; k < dwNumProps; k++)
						{
							FX_PROP fxProp;	// Its constructor clears it

							BYTE nameLen;
							pFxFile->Read(&nameLen, 1);
							pFxFile->Read(fxProp.m_sName, nameLen);
							// The file's type is four bytes
							pFxFile->Read(&fxProp.m_nType, sizeof(uint32));

							switch (fxProp.m_nType)
							{
								case FX_PROP::STRING  : pFxFile->Read(&fxProp.m_data.m_sVal, 128); break;
								case FX_PROP::INTEGER : pFxFile->Read(&fxProp.m_data.m_nVal, sizeof(int)); break;
								case FX_PROP::FLOAT   : pFxFile->Read(&fxProp.m_data.m_fVal, sizeof(float)); break;
								case FX_PROP::COMBO   : pFxFile->Read(&fxProp.m_data.m_sVal, 128); break;
								case FX_PROP::VECTOR  : pFxFile->Read(&fxProp.m_data.m_fVec, sizeof(float) * 3); break;
								case FX_PROP::VECTOR4 : pFxFile->Read(&fxProp.m_data.m_fVec4, sizeof(float) * 4); break;
								case FX_PROP::CLRKEY  : pFxFile->Read(&fxProp.m_data.m_clrKey, 8); break;
								case FX_PROP::PATH    : pFxFile->Read(&fxProp.m_data.m_sVal, 128); break;
							}

							pKey->m_collProps.AddTail(fxProp);
						}

						pFxGroup->m_collFx.AddTail(pKey);
					}

					pFxGroup->m_tmTotalTime = 0.0f;
					CLinkListNode<FX_KEY *> *pKeyNode = pFxGroup->m_collFx.GetHead();
					while (pKeyNode)
					{
						if (pKeyNode->m_Data->m_tmEnd > pFxGroup->m_tmTotalTime)
							pFxGroup->m_tmTotalTime = pKeyNode->m_Data->m_tmEnd;
						pKeyNode = pKeyNode->m_pNext;
					}

					m_collGroupFX.AddTail(pFxGroup);
				}

				pFxFile->Release();
			}
		}
		pEntry = pEntry->m_pNext;
	}

	// A key that runs as long as its group loops by itself
	CLinkListNode<FX_GROUP *> *pFxGroupNode = m_collGroupFX.GetHead();
	while (pFxGroupNode)
	{
		CLinkListNode<FX_KEY *> *pKeyNode = pFxGroupNode->m_Data->m_collFx.GetHead();
		while (pKeyNode)
		{
			FX_KEY *pKey = pKeyNode->m_Data;
			float tmLength = pKey->m_tmEnd - pKey->m_tmStart;
			if (tmLength >= pFxGroupNode->m_Data->m_tmTotalTime - 0.01f)
				pKey->m_bContinualLoop = true;
			else
				pKey->m_bContinualLoop = false;
			pKeyNode = pKeyNode->m_pNext;
		}
		pFxGroupNode = pFxGroupNode->m_pNext;
	}

	return true;
}

CLIENTFX_INSTANCE *CClientFXMgr::CreateClientFX(const CLIENTFX_CREATESTRUCT &fxInit)
{
	FX_GROUP *pFxGroup = FindGroupFX((char *)fxInit.m_sName);
	if (!pFxGroup)
		return NULL;

	CLIENTFX_INSTANCE *pNewInst = new CLIENTFX_INSTANCE;

	pNewInst->m_dw60 = 0;
	pNewInst->m_pGroup = pFxGroup;
	pNewInst->m_dwID = GetUniqueID();
	pNewInst->m_hObject30 = fxInit.m_hObject30;
	pNewInst->m_bLoop = (fxInit.m_dwFlags & FXFLAG_LOOP) ? true : false;
	pNewInst->m_bSmoothShutdown = (fxInit.m_dwFlags & FXFLAG_SMOOTHSHUTDOWN) ? true : false;
	pNewInst->m_hParent = fxInit.m_hParent;
	pNewInst->m_bShutdown = false;
	pNewInst->m_hTarget = fxInit.m_hTarget;
	pNewInst->m_bUseTargetData = fxInit.m_bUseTargetData;
	pNewInst->m_vTargetPos = fxInit.m_vTargetPos;
	pNewInst->m_vTargetNorm = fxInit.m_vTargetNorm;

	if (fxInit.m_sNode[0])
		strcpy(pNewInst->m_sNode, fxInit.m_sNode);

	CLinkListNode<FX_KEY *> *pKeyNode = pFxGroup->m_collFx.GetHead();
	while (pKeyNode)
	{
		pNewInst->m_collNewFX.AddTail(pKeyNode->m_Data);
		pKeyNode = pKeyNode->m_pNext;
	}

	m_collActiveGroupFX.AddTail(pNewInst);

	pNewInst->m_vPos = fxInit.m_vPos;
	pNewInst->m_tmStart = g_pLTClient->GetTime();
	return pNewInst;
}

// Special effect 0x34 plays a group on the object the message came with (name, flags);
// 0x35 at a place (name, flags, compressed position, object). A parked instance is reused before a new one is made.
void CClientFXMgr::OnSpecialEffectNotify(uint8 nId, HOBJECT hObj, ILTMessage *pMsg)
{
	char sName[256];
	uint32 dwFxFlags;
	LTVector vPos;

	switch (nId)
	{
		case 0x34:
			if (!hObj)
				return;
			pMsg->ReadStringFL(sName, sizeof(sName));
			dwFxFlags = pMsg->ReadDWord();
			g_pLTClient->GetObjectPos(hObj, &vPos);
			break;

		case 0x35:
			pMsg->ReadStringFL(sName, sizeof(sName));
			dwFxFlags = pMsg->ReadDWord();
			vPos = pMsg->ReadCompPos();
			hObj = pMsg->ReadObject();
			break;
	}

	CLinkListNode<CLIENTFX_INSTANCE *> *pNode = m_collParked.GetHead();
	while (pNode)
	{
		CLIENTFX_INSTANCE *pInst = pNode->m_Data;
		if (!pInst->m_dw60)
		{
			pInst->m_hObject30 = hObj;
			pInst->m_hParent = hObj;
			pInst->m_vPos = vPos;
			SetGroupParent(pInst, hObj);
			m_collParked.Remove(pNode);
			m_collActiveGroupFX.AddTail(pInst);
			return;
		}
		pNode = pNode->m_pNext;
	}

	CLIENTFX_CREATESTRUCT fxcs(sName, dwFxFlags, vPos);
	fxcs.m_hObject30 = hObj;
	fxcs.m_hParent = hObj;

	CLIENTFX_INSTANCE *pNewInst = CreateClientFX(fxcs);
	if (pNewInst)
		pNewInst->m_hParent = hObj;
}

bool CClientFXMgr::OnObjectRemove(HOBJECT hObj)
{
	CLinkListNode<CLIENTFX_INSTANCE *> *pInstNode = m_collActiveGroupFX.GetHead();
	while (pInstNode)
	{
		CLIENTFX_INSTANCE *pInst = pInstNode->m_Data;
		if (pInst->m_hParent && (pInst->m_hParent == hObj || pInst->m_hObject30 == hObj))
		{
			pInst->m_hParent = NULL;
			pInst->m_bShutdown = true;
			ShutdownClientFX(pInst);
		}
		pInstNode = pInstNode->m_pNext;
	}
	return false;
}

void CClientFXMgr::SetGroupParent(CLIENTFX_INSTANCE *pInst, HOBJECT hParent)
{
	CLinkListNode<FX_LINK> *pLinkNode = pInst->m_collActiveFX.GetHead();
	float tmCur = g_pLTClient->GetTime();

	while (pLinkNode)
	{
		pLinkNode->m_Data.m_pFX->Unfreeze(tmCur);
		pLinkNode->m_Data.m_pFX->SetParent(hParent);
		pLinkNode = pLinkNode->m_pNext;
	}
}

CLIENTFX_INSTANCE::~CLIENTFX_INSTANCE()
{
	if (m_hObject80)
		CClientFXMgr::s_pClientDE->DeleteObject(m_hObject80);
}
