// Die Hard's copy of NOLF's TemplateList.h. DIEHARD: links are allocated one at a time, without a bank.
// The data is deleted inline, not through debug_delete_fn.
// ----------------------------------------------------------------------- //
//
// MODULE  : TList.h
//
// PURPOSE : TList class definition
//
// NOTES:
//		This class uses the == operator to search for items in the list (see
//		Remove()).  If  the == operator isn't defined correctly for the
//		object type you are storing on the list, you may have problems.
//
// CREATED : 7/11/98
//
// (c) 1998-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __TEMPLATE_LIST_H__
#define __TEMPLATE_LIST_H__

#include "ltlink.h"
#include "Globals.h"
#include "BankedList.h"

enum TListItemType { TLIT_FIRST=0, TLIT_NEXT, TLIT_CURRENT, TLIT_LAST };

typedef LTBOOL (*SaveDataFn)(HMESSAGEWRITE hWrite, void* pPtDataItem);
typedef LTBOOL (*LoadDataFn)(HMESSAGEREAD hRead, void* pPtDataItem);

extern int s_cLTLinkBankRefCount;
extern CBankedList<LTLink>* s_pLTLinkBank;

template <class T>
class CTList
{
	public :

		CTList();
		~CTList() { Clear(); }

        void Save(ILTCSBase *pInterface, HMESSAGEWRITE hWrite, SaveDataFn saveFn);
        void Load(ILTCSBase *pInterface, HMESSAGEREAD hRead, LoadDataFn loadFn);

        LTBOOL   Init(LTBOOL bManageData=LTFALSE);
		void	Add(T);
		void	AddTail(T);
        LTBOOL   RemoveHead();
        LTBOOL   Remove(T);
		int		GetLength() const { return m_list.m_nElements; }
		void	Clear();

		T*		GetItem(TListItemType et);

	private :

        LTList   m_list;
        LTBOOL   m_bManageData;
        LTLink*  m_pCurGetItemLink;  // Used to loop over list (not saved)

		void	RemoveAllData();
};

template <class T>
CTList<T>::CTList()
{
    m_bManageData = LTFALSE;
    m_pCurGetItemLink = LTNULL;
	dl_InitList(&m_list);
    m_list.m_Head.m_pData = LTNULL;
}

template <class T>
LTBOOL CTList<T>::Init(LTBOOL bManageData)
{
	m_bManageData = bManageData;

	dl_InitList(&m_list);
    m_list.m_Head.m_pData = LTNULL;

    m_pCurGetItemLink = LTNULL;

    return LTTRUE;
}

template <class T>
void CTList<T>::Add(T t)
{
    LTLink* pLink = new LTLink;
	if (pLink) dl_AddHead(&m_list, pLink, (void*)t);
}

template <class T>
void CTList<T>::AddTail(T t)
{
    LTLink* pLink = new LTLink;
	if (pLink) dl_AddTail(&m_list, pLink, (void*)t);
}

template <class T>
LTBOOL CTList<T>::RemoveHead()
{
    LTLink* pCur = m_list.m_Head.m_pNext;
	if (pCur)
	{
		// Clean up m_pCurGetItemLink if necessary...

		if (m_pCurGetItemLink && m_pCurGetItemLink == pCur)
		{
			m_pCurGetItemLink = m_pCurGetItemLink->m_pNext;
		}

		dl_RemoveAt(&m_list, pCur);

		if (m_bManageData)
		{
			delete (T)pCur->m_pData;
		}

		delete pCur;
        return LTTRUE;
	}

    return LTFALSE;
}

template <class T>
LTBOOL CTList<T>::Remove(T t)
{
    LTLink* pCur = m_list.m_Head.m_pNext;
	while (pCur && pCur != &(m_list.m_Head))
	{
		if (pCur->m_pData == t)
		{
			// Clean up m_pCurGetItemLink if necessary...

			if (m_pCurGetItemLink && m_pCurGetItemLink == pCur)
			{
				m_pCurGetItemLink = m_pCurGetItemLink->m_pNext;
			}

			dl_RemoveAt(&m_list, pCur);

			if (m_bManageData)
			{
				delete (T)pCur->m_pData;
			}

			delete pCur;
            return LTTRUE;
		}

		pCur = pCur->m_pNext;
	}

    return LTFALSE;
}


template <class T>
void CTList<T>::RemoveAllData()
{
	if (!m_bManageData) return;

    LTLink* pCur = m_list.m_Head.m_pNext;
	while (pCur && pCur != &(m_list.m_Head))
	{
		delete (T)pCur->m_pData;
        pCur->m_pData = LTNULL;
		pCur = pCur->m_pNext;
	}
}


template <class T>
void CTList<T>::Clear()
{
	if (m_bManageData)
	{
		RemoveAllData();
	}

    LTLink* pNext;
    LTLink *pCur = m_list.m_Head.m_pNext;
	while (pCur && pCur != &(m_list.m_Head))
	{
		pNext = pCur->m_pNext;
		dl_RemoveAt(&m_list, pCur);
		delete pCur;
		pCur = pNext;
	}

	dl_InitList(&m_list);
}

template <class T>
T* CTList<T>::GetItem(TListItemType et)
{
    T* pT = LTNULL;

    if (m_list.m_nElements < 1) return LTNULL;

	switch(et)
	{
		case TLIT_NEXT:
		{
			if (m_pCurGetItemLink)
			{
				m_pCurGetItemLink = m_pCurGetItemLink->m_pNext;
			}
		}
		break;

		case TLIT_CURRENT:
		{
			// Already on current item. Don't change pointer.
		}
		break;

		case TLIT_FIRST:
		{
			m_pCurGetItemLink = m_list.m_Head.m_pNext;
		}
		break;

		case TLIT_LAST:
		{
			m_pCurGetItemLink = m_list.m_Head.m_pPrev;
		}
		break;

		default : break;
	}

	if (m_pCurGetItemLink && m_pCurGetItemLink->m_pData)
	{
		pT = (T*)&(m_pCurGetItemLink->m_pData);
	}

	return pT;
}

// LT2 had the message calls on ILTCSBase, and Jupiter has them on LT2Compat's CLTCSBase.
// GCC checks template bodies that are never instantiated, so these must compile.

template <class T>
void CTList<T>::Save(ILTCSBase *pInterface, HMESSAGEWRITE hWrite, SaveDataFn saveFn)
{
	if (!hWrite  || !saveFn) return;

    DH_CSBASE(pInterface)->WriteToMessageByte(hWrite, m_bManageData);
    DH_CSBASE(pInterface)->WriteToMessageFloat(hWrite, (LTFLOAT)m_list.m_nElements);

    LTLink *pCur = m_list.m_Head.m_pNext;
	while (pCur && pCur != &(m_list.m_Head) && pCur->m_pData)
	{
		T* pT = (T*)&(pCur->m_pData);
		saveFn(hWrite, (void*)pT);
		pCur = pCur->m_pNext;
	}
}


template <class T>
void CTList<T>::Load(ILTCSBase *pInterface, HMESSAGEREAD hRead, LoadDataFn loadFn)
{
	if (!hRead || !loadFn) return;

    m_bManageData = (LTBOOL) DH_CSBASE(pInterface)->ReadFromMessageByte(hRead);
    int nElements = (int) DH_CSBASE(pInterface)->ReadFromMessageFloat(hRead);

	for (int i=0; i < nElements; i++)
	{
		T t;
		if (loadFn(hRead, (void*)&t))
		{
			AddTail(t);
		}
	}
}


#endif // __TEMPLATE_LIST_H__