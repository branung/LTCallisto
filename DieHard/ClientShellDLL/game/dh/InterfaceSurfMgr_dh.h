// Die Hard's interface surface manager, the class InterfaceSurfMgr_dh.cpp implements

#ifndef __INTERFACESURFMGR_DH_H__
#define __INTERFACESURFMGR_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "DHArray.h"
#ifndef intptr_t
#include <stdint.h>
#endif

class CSharedSurface
{
public:
	// Constructor
	CSharedSurface()
	{
		m_lpszPathName=LTNULL;
		m_hSurface=LTNULL;
	}

	// Destructor
	~CSharedSurface()
	{
		if (m_lpszPathName)
		{
			delete [] m_lpszPathName;
			m_lpszPathName=LTNULL;
		}
	}

public:
	char		*m_lpszPathName;
	HSURFACE	m_hSurface;
};

class CInterfaceSurfMgr
{
public:
	CInterfaceSurfMgr();
	virtual ~CInterfaceSurfMgr();

	// Intialization/Termination
	LTBOOL		Init(ILTClient *pClientDE);
	void		Term();

	// Returns a handle to a surface from its bitmap filename.
	HSURFACE	GetSurface(char *lpszSurface);

	// Frees a surface.
	void		FreeSurface(char *lpszSurface);
	void		FreeSurface(HSURFACE hSurface);

	void		FreeAllSurfaces();
	// GetSurface with the name as an int
	intptr_t	GetSurfaceArg(intptr_t n) { return (intptr_t)GetSurface((char*)n); }

protected:
	// Frees a surface based on its index into the surface array
	void		FreeSurface(int nIndex);

	// Finds a surface index into the surface array.  -1 is returned if it cannot be found
	int			FindSurfaceIndex(char *lpszSurface);
	int			FindSurfaceIndex(HSURFACE hSurface);

protected:
	ILTClient	*m_pClientDE;

	// Array of shared surfaces
	CDHArray<CSharedSurface *>	m_sharedSurfaceArray;	// DIEHARD: not a CMoArray
};

#endif // __INTERFACESURFMGR_DH_H__
