// Die Hard's polygon debris effect: NOLF's PolyDebrisFX.h on Die Hard's debris base, with its lines held by value and no bank

#ifndef __POLYGON_DEBRIS_FX_H__
#define __POLYGON_DEBRIS_FX_H__

#include "PolyLineFX_dh.h"	// Die Hard's CPolyLineFX
#include "DebrisFX_dh.h"		// Die Hard's CDHDebrisFX
#include "FXStructs_dh.h"	// CPolyDebrisFX, the record

struct POLYDEBRISCREATESTRUCT : public SFXCREATESTRUCT
{
	POLYDEBRISCREATESTRUCT();

    LTVector         vPos;
    LTVector         vNormal;
    LTVector         vDir;

	CPolyDebrisFX	PolyDebrisFX;
};

inline POLYDEBRISCREATESTRUCT::POLYDEBRISCREATESTRUCT()
{
	vPos.Init();
	vNormal.Init();
	vDir.Init();
}

#define DH_PLWS_BIG_TO_SMALL	0
#define DH_PLWS_CONSTANT		3

class CPolygonDebrisFX : public CDHDebrisFX
{
	public :

		CPolygonDebrisFX();
		// DIEHARD: no destructor of its own

        virtual LTBOOL Update();
        virtual LTBOOL Init(SFXCREATESTRUCT* psfxCreateStruct);

	protected :

		POLYDEBRISCREATESTRUCT m_cs;

		CPolyLineFX		m_PolyLines[DH_MAX_DEBRIS];		// DIEHARD: no bank
		LTBOOL			m_Polies[DH_MAX_DEBRIS];		// DIEHARD: a flag per line

		int				m_nNumPolies;

        virtual LTBOOL   IsValidDebris(int i);
        virtual void    CreateDebris(int i, LTVector vPos);
        virtual LTBOOL   OkToRemoveDebris(int i);
		virtual void	RemoveDebris(int i);
		virtual void	RotateDebrisToRest(int i);
        virtual void    SetDebrisPos(int i, LTVector vPos);
        virtual LTBOOL   GetDebrisPos(int i, LTVector & vPos);
        virtual void    SetDebrisRot(int i, LTRotation rRot);
};

#endif // __POLYGON_DEBRIS_FX_H__
