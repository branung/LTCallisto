// The client shell's effect manager, its list and its records

#ifndef __CLIENTFXMGR_DH_H__
#define __CLIENTFXMGR_DH_H__

#include <windows.h>
#include <string.h>
#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmessage.h"
#include "iltstream.h"

// ----------------------------------------------------------------------- //
// The list. With DH_PORT_CLIENTFX the effect module is linked into the shell, so both
// must share one definition of the list, the property, the effect reference, the base
// data and CBaseFX, and the shell takes the module's basefx.h. The views below are 32 bit.
// ----------------------------------------------------------------------- //

#ifdef DH_PORT_CLIENTFX	// Set by CMake when the effect module is linked in
#include "../../clientfx/include/basefx.h"
#else

template <class T> struct CLinkListNode
{
	CLinkListNode() { m_pPrev = NULL; m_pNext = NULL; }

	CLinkListNode*		m_pPrev;
	CLinkListNode*		m_pNext;
	T					m_Data;
};

template <class T> class CLinkList
{
	public:

		CLinkList() { m_pHead = NULL; m_pTail = NULL; m_nSize = 0; }
		~CLinkList() { Term(); }

		void				Term();

		bool				AddHead(T data);
		bool				AddTail(T data);
		void				Remove(CLinkListNode<T> *pNode);
		void				RemoveAll() { Term(); }

		CLinkListNode<T>*	GetHead() { return m_pHead; }
		CLinkListNode<T>*	GetTail() { return m_pTail; }
		unsigned long		GetSize() { return m_nSize; }

		CLinkListNode<T>	*m_pHead;
		CLinkListNode<T>	*m_pTail;
		unsigned long		m_nSize;
};

template <class T> void CLinkList<T>::Term()
{
	if (m_pHead)
	{
		CLinkListNode<T> *pNext = m_pHead;

		while (pNext)
		{
			CLinkListNode<T> *pCur = pNext;
			if (pNext) pNext = pNext->m_pNext;

			delete pCur;
		}

		m_pHead = NULL;
		m_pTail = NULL;
	}

	m_nSize = 0;
}

template <class T> bool CLinkList<T>::AddHead(T data)
{
	if (!m_pHead)
	{
		m_pHead = new CLinkListNode<T>;
		if (!m_pHead) return false;

		m_pHead->m_Data = data;

		if (!m_pTail) m_pTail = m_pHead;
	}
	else
	{
		CLinkListNode<T> *pNewNode = new CLinkListNode<T>;
		if (!pNewNode) return false;

		m_pHead->m_pPrev  = pNewNode;
		pNewNode->m_pNext = m_pHead;
		pNewNode->m_Data  = data;

		m_pHead = pNewNode;
	}

	m_nSize ++;

	return true;
}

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

	m_nSize ++;

	return true;
}

template <class T> void CLinkList<T>::Remove(CLinkListNode<T> *pNode)
{
	CLinkListNode<T> *pPrev = pNode->m_pPrev;
	CLinkListNode<T> *pNext = pNode->m_pNext;

	if ((pPrev) && (pNext))
	{
		pPrev->m_pNext = pNext;
		pNext->m_pPrev = pPrev;
	}

	if ((!pPrev) && (pNext))
	{
		pNext->m_pPrev = NULL;
		m_pHead = pNext;
	}

	if ((pPrev) && (!pNext))
	{
		pPrev->m_pNext = NULL;
		m_pTail = pPrev;
	}

	if ((!pPrev) && (!pNext))
	{
		m_pTail = NULL;
		m_pHead = NULL;
	}

	delete pNode;

	m_nSize --;
}

#endif // !DH_PORT_CLIENTFX (the list)

// ----------------------------------------------------------------------- //
// The structures
// ----------------------------------------------------------------------- //

#ifndef DH_PORT_CLIENTFX
struct FX_BASEDATA;

// A property of an effect key
struct FX_PROP
{
	enum eDataType
	{
		STRING		= 0,
		INTEGER		= 1,
		FLOAT		= 2,
		COMBO		= 3,
		VECTOR		= 4,
		VECTOR4		= 5,
		CLRKEY		= 6,
		PATH		= 7
	};

	FX_PROP() { memset(this, 0, sizeof(FX_PROP)); }

	char			m_sName[128];
	DWORD			m_nType;
	union
	{
		char		m_sVal[128];
		int			m_nVal;
		float		m_fVal;
		float		m_fVec[3];
		float		m_fVec4[4];
		DWORD		m_clrKey[2];
	} m_data;
};

#endif // !DH_PORT_CLIENTFX (FX_PROP)

// How a key is linked to another key of its group
struct LINK_STATUS
{
	bool			m_bLinked;
	// Read whole from the file, 0x28 bytes, so the fields are fixed width
	uint32			m_dwLinkedID;
	char			m_sLinkedNodeName[32];
};
static_assert(sizeof(LINK_STATUS) == 0x28, "LINK_STATUS is read whole from CLIENTFX.FXF");

#ifndef DH_PORT_CLIENTFX
class CBaseFX;
typedef CBaseFX *(*FX_CREATEFUNC)();

// One effect an effect DLL can make
struct FX_REF
{
	char			m_sName[0x80];
	DWORD			m_dwType;
	FX_CREATEFUNC	m_pfnCreate;
	DWORD			m_pfnDelete;	// The module's fxDelete, never called here
	DWORD			m_pfnGetProps;	// Never called here
};
#endif // !DH_PORT_CLIENTFX (FX_REF)

typedef int		(*FX_GETNUM)();
typedef FX_REF	(*FX_GETREF)(int nFx);
typedef void	(*FX_SETFUNC)();
typedef void	(*FX_SETDETAILFUNC)(float fDetail);
struct FX_PARAMS;
typedef void	(*FX_SETPARAMSFUNC)(FX_PARAMS *pParams);

#ifndef DH_PORT_CLIENTFX
struct FX_PARAMS
{
	bool			m_bAppFocus;
};

#define FS_SHUTDOWN			0x10

// An effect as its DLL implements it
class CBaseFX
{
public:
	virtual			~CBaseFX();
	virtual bool	Init(ILTClient *pClient, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
	virtual void	Term();
	virtual void	PreUpdate(float tmCur);
	virtual void	Update(float tmCur);
	virtual bool	IsFinished();
	virtual void	OnRendererShutdown();
	virtual void	Freeze(float tmFreeze);
	virtual void	Unfreeze(float tmCur);

	void			SetParent(HOBJECT hParent) { m_hParent = hParent; }

	DWORD			m_pClientDE;
	HOBJECT			m_hObject;
	HOBJECT			m_hParent;
	HOBJECT			m_hTarget;
	HOBJECT			m_hCamera;
	char			m_Pad18[0x3c - 0x18];
	DWORD			m_dwState;
	char			m_Pad40[0x74 - 0x40];
	float			m_tmActualEnd;
};

// What an effect is made from
struct FX_BASEDATA
{
	DWORD			m_dwGroupID;
	DWORD			m_dwID;
	DWORD			m_dwType;
	DWORD			m_dwFlags;
	float			m_tmStart;
	float			m_tmEnd;
	DWORD			m_dwReps;
	LTVector		m_vPos;
	DWORD			m_dw28[3];
	bool			m_bUseTargetData;
	LTVector		m_vTargetPos;
	LTVector		m_vTargetNorm;
	HOBJECT			m_hParent;
	HOBJECT			m_hTarget;
	HOBJECT			m_hCamera;
	char			m_sNode[32];
};
#endif // !DH_PORT_CLIENTFX (CBaseFX, FX_BASEDATA)

struct FX_KEY;

struct FX_LINK
{
	DWORD			m_dwID;
	CBaseFX			*m_pFX;
	FX_KEY			*m_pRef;
};

// One effect of a group
struct FX_KEY
{
	~FX_KEY();

	FX_REF				*m_pFxRef;
	DWORD				m_dwID;
	float				m_tmStart;
	float				m_tmEnd;
	DWORD				m_dw10;
	CLinkList<FX_PROP>	m_collProps;
	bool				m_bLinked;
	DWORD				m_dwLinkedID;
	char				m_sLinkedNodeName[32];
	bool				m_bContinualLoop;
};

// A named group of effects
struct FX_GROUP
{
	~FX_GROUP();

	char				m_sName[0x80];
	CLinkList<FX_KEY *>	m_collFx;
	float				m_tmTotalTime;
};

class CClientFXMgr;

// A group being played
struct CLIENTFX_INSTANCE
{
	CLIENTFX_INSTANCE() { m_sNode[0] = 0; m_hObject80 = NULL; }
	~CLIENTFX_INSTANCE();

	bool				ExistFX(CBaseFX *pFX)
	{
		CLinkListNode<FX_LINK> *pNode = m_collActiveFX.GetHead();
		while (pNode)
		{
			if (pNode->m_Data.m_pFX == pFX) return true;
			pNode = pNode->m_pNext;
		}
		return false;
	}

	FX_GROUP			*m_pGroup;
	CLinkList<FX_KEY *>	m_collNewFX;
	CLinkList<FX_LINK>	m_collActiveFX;
	float				m_tmStart;
	LTVector			m_vPos;
	DWORD				m_dwID;
	HOBJECT				m_hObject30;
	HOBJECT				m_hTarget;	// Always NULL, because the create struct's is cleared
	bool				m_bLoop;
	bool				m_bSmoothShutdown;
	bool				m_bShutdown;
	char				m_sNode[0x21];
	HOBJECT				m_hParent;
	DWORD				m_dw60;
	bool				m_bUseTargetData;
	LTVector			m_vTargetPos;
	LTVector			m_vTargetNorm;
	HOBJECT				m_hObject80;
};

// What CreateClientFX is asked to play
struct CLIENTFX_CREATESTRUCT
{
	CLIENTFX_CREATESTRUCT(char *pName, uint32 dwFlags, LTVector vPos)
	{
		memset(this, 0, sizeof(CLIENTFX_CREATESTRUCT));
		strcpy(m_sName, pName);
		m_dwFlags = dwFlags;
		m_vPos = vPos;
	}

	char				m_sName[32];
	DWORD				m_dwFlags;
	LTVector			m_vPos;
	HOBJECT				m_hObject30;
	HOBJECT				m_hParent;
	char				m_sNode[32];
	HOBJECT				m_hTarget;
	bool				m_bUseTargetData;
	LTVector			m_vTargetPos;
	LTVector			m_vTargetNorm;
};

#define FXFLAG_LOOP				1
#define FXFLAG_SMOOTHSHUTDOWN	2

// The client shell's effect manager
class CClientFXMgr
{
public:
	CClientFXMgr();
	~CClientFXMgr();

	bool				Init(ILTClient *pClientDE);
	void				Term();
	bool				LoadFxDll(char *pName);
	bool				LoadFxGroups(const char *pDir, const char *pFile);
	bool				PreUpdateAllActiveFX(HOBJECT hCamera);
	bool				UpdateAllActiveFX(bool bAppHasFocus, HOBJECT hCamera);
	void				ShutdownClientFX(CLIENTFX_INSTANCE *pInst);
	CLIENTFX_INSTANCE	*CreateClientFX(const CLIENTFX_CREATESTRUCT &cs);
	void				OnSpecialEffectNotify(uint8 nId, HOBJECT hObj, ILTMessage *pMsg);
	bool				OnObjectRemove(HOBJECT hObj);
	void				SetGroupParent(CLIENTFX_INSTANCE *pInst, HOBJECT hParent);

	CBaseFX				*CreateFX(char *pName, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);

	FX_REF				*FindFX(char *pName)
	{
		CLinkListNode<FX_REF> *pNode = m_collRefs.GetHead();
		while (pNode)
		{
			if (!stricmp(pName, pNode->m_Data.m_sName))
				return &pNode->m_Data;
			pNode = pNode->m_pNext;
		}
		return NULL;
	}

	FX_GROUP			*FindGroupFX(char *pName)
	{
		CLinkListNode<FX_GROUP *> *pNode = m_collGroupFX.GetHead();
		while (pNode)
		{
			if (!stricmp(pNode->m_Data->m_sName, pName))
				return pNode->m_Data;
			pNode = pNode->m_pNext;
		}
		return NULL;
	}

	float							m_f00;	// 0.02
	float							m_tmCur;
	DWORD							m_dw08;	// Never touched here
	CLinkList<FX_REF>				m_collRefs;
	CLinkList<FX_GROUP *>			m_collGroupFX;
	CLinkList<CLIENTFX_INSTANCE *>	m_collActiveGroupFX;
	CLinkList<CLIENTFX_INSTANCE *>	m_collParked;
	FX_SETFUNC						m_pfnSetMultiplay;
	FX_SETDETAILFUNC				m_pfnSetDetail;
	FX_SETFUNC						m_pfnSetPlayer;
	FX_SETPARAMSFUNC				m_pfnSetParams;
	FX_PARAMS						m_Params;

	static ILTClient	*s_pClientDE;
};

#endif // __CLIENTFXMGR_DH_H__
