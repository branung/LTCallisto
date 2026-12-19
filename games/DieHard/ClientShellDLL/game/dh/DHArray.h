// Die Hard's growable array of pointers, as the menus, the interface surfaces, the level loads and
// the mission record use it.
//  * Indexing grows the array until the index fits; the grow function is out of line.
//  * The destructor and SetSize(0) free the data and clear data, capacity and count, in that order.

#ifndef __DHARRAY_H__
#define __DHARRAY_H__

#include <string.h>

template <class T>
class CDHArray
{
public:
	CDHArray(int nGrowBy = 0x80)	// 0x40 for the level load lists
	{
		m_nSize = 0;
		m_nGrowBy = nGrowBy;
		m_pData = 0;
		m_nCapacity = 0;
	}

	~CDHArray()
	{
		delete m_pData;
		m_pData = 0;
		m_nCapacity = 0;
		m_nSize = 0;
	}

	// The mission record's arrays grow here; the menus' only ever pass 0.
	// Retail clears the capacity on every path, after growing too.
	void SetSize(int nSize)
	{
		if (nSize == 0)
		{
			delete m_pData;
			m_pData = 0;
			m_nCapacity = 0;
			m_nSize = 0;
		}
		else if (m_nCapacity < nSize)
		{
			int nGrowBy = m_nGrowBy;
			m_nGrowBy = nSize - m_nCapacity;
			Grow();
			m_nGrowBy = nGrowBy;
		}

		m_nCapacity = 0;
	}

	void Add(T toAdd)
	{
		if (m_nSize == m_nCapacity)
		{
			Grow();
		}

		m_pData[m_nSize] = toAdd;
		m_nSize++;
	}

	void Remove(int nIndex)
	{
		if (nIndex < 0 || nIndex >= m_nSize) return;

		for (; nIndex < m_nSize - 1; nIndex++)
		{
			m_pData[nIndex] = m_pData[nIndex + 1];
		}

		m_nSize--;
	}

	// Out of line wherever it is used
	int Grow()
	{
		T* pNew = (T*)operator new((m_nCapacity + m_nGrowBy) * sizeof(T));
		if (!pNew) return 0;

		if (m_nSize)
		{
			memcpy(pNew, m_pData, m_nCapacity * sizeof(T));
		}
		else
		{
			for (int i = 0; i < m_nCapacity; i++)
			{
				pNew[i] = m_pData[i];
			}
		}

		delete m_pData;
		m_nCapacity += m_nGrowBy;
		m_pData = pNew;
		return 1;
	}

	int		GetSize() const { return m_nSize; }

	T& operator[](int nIndex)
	{
		while (nIndex >= m_nCapacity)
		{
			Grow();
		}
		return m_pData[nIndex];
	}

	T*		m_pData;
	int		m_nCapacity;
	int		m_nGrowBy;
	int		m_nSize;
};

#endif // __DHARRAY_H__
