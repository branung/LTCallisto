// The client's copy of Die Hard's CTList, from NOLF's TemplateList.h, under another name because the
// special effects find NOLF's TemplateList.h by that one. Die Hard's list has no banked link allocator:
// links are new'd and deleted one at a time, and the constructor keeps no bank reference count.
// Save and Load are left out.

#ifndef __DHTLIST_H__
#define __DHTLIST_H__

#include "ltlink.h"

enum TListItemType { TLIT_FIRST=0, TLIT_NEXT, TLIT_CURRENT, TLIT_LAST };

template <class T>
class CTList
{
	public :

		CTList();
		~CTList() { Clear(); }	// DIEHARD: inline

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

#endif // __DHTLIST_H__
