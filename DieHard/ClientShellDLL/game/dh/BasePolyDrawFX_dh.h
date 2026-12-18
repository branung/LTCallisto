// Die Hard's CBasePolyDrawFX, from NOLF's BasePolyDrawFX.h, edited where Die Hard differs (DIEHARD marks).
// Its name differs so that units which include NOLF's header by that name keep NOLF's. This one uses
// Die Hard's CTList (DHTList.h), so a unit includes one or the other, never both. Draw takes no
// argument and draws through ILTDrawPrim instead of an ILTCustomDraw.

#ifndef __DH_BASE_POLY_DRAW_FX_H__
#define __DH_BASE_POLY_DRAW_FX_H__

#include "SpecialFX.h"
#include "ltbasedefs.h"
#include "DHTList.h"

extern ILTClient* g_pLTClient;

class CBasePolyDrawFX;
typedef CTList<CBasePolyDrawFX*> PolyDrawFXList;

class CBasePolyDrawFX : public CSpecialFX
{
	public :

        virtual LTBOOL CreateObject(ILTClient* pClientDE);

        void DrawAll();	// DIEHARD: no ILTCustomDraw

		~CBasePolyDrawFX()
		{
			s_PolyDrawFXList.Remove(this);

			if (!s_PolyDrawFXList.GetLength())
			{
				if (s_hCanvasObj)
				{
                    g_pLTClient->DeleteObject(s_hCanvasObj);
                    s_hCanvasObj = LTNULL;
				}
			}
		}

		// DIEHARD: out of line
        void		SetPos(LTVector vPos);
        LTVector	GetPos() const;
        void		SetRot(LTRotation rRot);
        LTRotation	GetRot() const;

        void SetFlags(uint32 dwFlags) { m_Flags = dwFlags; }
        uint32 GetFlags()   const { return m_Flags; }
        void SetFlags2(uint32 dwFlags) { m_Flags2 = dwFlags; }
        uint32 GetFlags2()  const { return m_Flags2; }

		static HOBJECT GetGlobalCanvaseObj();	// DIEHARD: out of line

	protected :

		CBasePolyDrawFX();	// DIEHARD: out of line

        virtual LTBOOL Draw()=0;	// DIEHARD: no argument

        LTVector         m_vPos;
        LTRotation       m_rRot;
        uint32          m_Flags;
        uint32          m_Flags2;

        static LTBOOL            s_bListInited;
		static PolyDrawFXList	s_PolyDrawFXList;
		static HOBJECT			s_hCanvasObj;
};

#endif // __DH_BASE_POLY_DRAW_FX_H__
