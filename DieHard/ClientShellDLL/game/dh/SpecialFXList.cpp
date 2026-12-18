// Die Hard's copy of NOLF's SpecialFXList.cpp, with its changes marked DIEHARD
//////////////////////////////////////////////////////////////////////////////
// Implementation of the CSpecialFXList class

#include "SpecialFXList.h"	// DIEHARD: Die Hard's, ahead of NOLF's, which dhfx.h would bring

// DIEHARD: Die Hard deletes the effect itself, where NOLF's CSFXMgr::DeleteSFX sorts effects into pools by GetSFXID
#define DH_DELETESFX(p) delete (p)

CSpecialFXList::~CSpecialFXList()
{
	if (m_pArray)
	{

		for (unsigned int i=0; i < m_nArraySize; i++)
		{
			if (m_pArray[i])
			{
				DH_DELETESFX(m_pArray[i]);
			}
		}

		delete [] m_pArray;	// DIEHARD: plain delete, pointers not cleared
	}

	if (m_pAgeArray)
	{
		delete [] m_pAgeArray;
	}
}

LTBOOL CSpecialFXList::Add(CSpecialFX* pFX)
{
    LTBOOL bFoundSlot = LTFALSE;

    if (!m_pArray || !m_pAgeArray) return LTFALSE;

	for (unsigned int i=0; i < m_nArraySize; i++)
	{
		if (!m_pArray[i] && !bFoundSlot)
		{
			m_pArray[i]	= pFX;
			m_pAgeArray[i] = 0;
            bFoundSlot = LTTRUE;
		}
		else if (m_pArray[i])
		{
			m_pAgeArray[i]++;  // Age all elements in array;
		}
	}


	// See if array is full...If so, find the oldest element and
	// remove it...

	if (!bFoundSlot)
	{
		int nSlot = 0;
        uint32 dwOldestYet = 0;
		for (unsigned int i=0; i < m_nArraySize; i++)
		{
			if (m_pAgeArray[i] > dwOldestYet)
			{
				nSlot = i;
				dwOldestYet = m_pAgeArray[i];
			}
		}

		// Replace the element at nSlot with the new fx

		DH_DELETESFX(m_pArray[nSlot]);
		m_pArray[nSlot]	= pFX;
		m_pAgeArray[nSlot] = 0;
	}
	else
	{
		m_nElements++;
	}

    return LTTRUE;
}

LTBOOL CSpecialFXList::Remove(CSpecialFX* pFX)
{
    if (!pFX || !m_pArray) return LTFALSE;

	for (unsigned int i=0; i < m_nArraySize; i++)
	{
		if (m_pArray[i] == pFX)
		{
			DH_DELETESFX(m_pArray[i]);
            m_pArray[i] = LTNULL;
			m_pAgeArray[i] = 0;
			m_nElements--;
            return LTTRUE;
		}
	}

    return LTFALSE;
}

// DIEHARD: NOLF's two inline accessors, out of line in Die Hard
int CSpecialFXList::GetSize() const { return m_nArraySize; }
int CSpecialFXList::GetNumItems() const { return m_nElements; }

// NOLF's inline bodies of the constructor and Create, which nothing else here compiles
CSpecialFXList::CSpecialFXList()
{
	m_nArraySize = 0;
	m_pArray     = LTNULL;
	m_pAgeArray  = LTNULL;
	m_nElements  = 0;
}

LTBOOL CSpecialFXList::Create(unsigned int nMaxNum)
{
	if (m_pArray) return LTFALSE;  // Already created

	m_nArraySize = nMaxNum < MAX_NUM_LINKS ? nMaxNum : MAX_NUM_LINKS;
	m_pArray = new CSpecialFX*[m_nArraySize];
	if (!m_pArray) return LTFALSE;

	m_pAgeArray = new uint32[m_nArraySize];
	if (!m_pAgeArray) return LTFALSE;

	m_nElements = 0;

	memset(m_pArray, 0, sizeof(CSpecialFX*)*m_nArraySize);
	memset(m_pAgeArray, 0, sizeof(uint32)*m_nArraySize);

	return LTTRUE;
}
