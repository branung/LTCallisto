// CSpriteFX, the "Sprite" effect, and the random tables spritefx.cpp fills, which other units read too

#ifndef __SPRITEFX_H__
#define __SPRITEFX_H__

#include "basefx.h"

// The Facing combo, "0,CameraFacing,AlongNormal,ParentAlign" (NOLF2's names).
#define FACE_CAMERAFACING	0
#define FACE_ALONGNORMAL	1
#define FACE_PARENTALIGN	2

// Size of both random tables; indices are taken as rand() & (FX_NUM_RANDOM - 1).
#define FX_NUM_RANDOM		8192

class CSpriteFX : public CBaseFX
{
	public :

		// Constructor

		CSpriteFX();

		// Destructor

		~CSpriteFX();

		// Member Functions

		bool				Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		bool				Update(float tmCur);
		void				Term();

	protected :

		// Member Variables

		char				m_sSpriteName[128];		// "Sprite", the part after the '|'
		LTVector			m_vNormal;				// "Normal", copied as is and not normalized
		bool				m_bFacing;				// "Facing", stored as a bool, so never FACE_PARENTALIGN
		bool				m_bParentRotate;		// "ParentRotate", which nothing here reads
		uint32				m_dwUnused210;			// Never accessed
};

void fxGetSpriteProps(CFastList<FX_PROP> *pList);

// The module's random tables, filled once at start up: g_fFxRandom holds values in [-1, 1) in steps of 0.0001,
// and g_vFxRandomDir unit vectors built from three of them.

extern LTVector		g_vFxRandomDir[FX_NUM_RANDOM];
extern float		g_fFxRandom[FX_NUM_RANDOM];

#endif // __SPRITEFX_H__
