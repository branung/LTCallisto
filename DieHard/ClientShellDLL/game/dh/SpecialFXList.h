// Die Hard's CSpecialFXList: NOLF's class as Die Hard calls it.
// GetSize, GetNumItems, Create, the constructor and the destructor are out of line, and operator[] has no range check.
// It keeps NOLF's include guard, so NOLF's SFXMgr.h, included after it, builds on this class.

#ifndef __SPECIAL_FX_LIST_H__
#define __SPECIAL_FX_LIST_H__

#include "SpecialFX.h"

#define  DEFAULT_MAX_NUM	50
#define	 MAX_NUM_LINKS	  	500

class CSpecialFXList
{
	public :

		int GetSize()		const;
		int GetNumItems()	const;

		CSpecialFXList();
		~CSpecialFXList();

		LTBOOL Create(unsigned int nMaxNum=50);

		CSpecialFX* operator[] (unsigned int nIndex) { return m_pArray[nIndex]; }

		LTBOOL Add(CSpecialFX* pFX);
		LTBOOL Remove(CSpecialFX* pFX);

	private :

		CSpecialFX**	m_pArray;
		uint32*			m_pAgeArray;
		unsigned int	m_nArraySize;
		unsigned int	m_nElements;
};

#endif // __SPECIAL_FX_LIST_H__
