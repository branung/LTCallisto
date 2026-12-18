// CSpriteSystem, the "SpriteSystem" effect, which most of CLIENTFX.FXF's keys use.
// The particles are this class's own array, and each Update draws every live one as a camera facing quad
// through ILTDrawPrim. Its sprite object only supplies the frames.

#ifndef __SPRITESYSTEMFX_H__
#define __SPRITESYSTEMFX_H__

#include "basefx.h"
#include "polytrailfx.h"	// LT_POLYGT3, PTTEXTURE and the shared buffer g_pTris / g_nTris

// EmissionType, "0,Point,Plane,Sphere,PlaneOut,Cone,Circle". Plane and Circle share one case of Init's switch.
#define SS_POINT						0
#define SS_PLANE						1
#define SS_SPHERE						2
#define SS_PLANEOUT						3
#define SS_CONE							4
#define SS_CIRCLE						5

// AType, "0,Norm,Add": the draw's blend mode
#define SS_ALPHA_NORM					0
#define SS_ALPHA_ADD					1

// Init precomputes this many emission offsets; Update picks one with rand() & 0xff.
#define SS_NUM_EMISSIONS				256

// One live sprite
struct SS_SPRITE
{
	float								m_tmStart;		// emission time (absolute)
	LTVector							m_vPos;			// world position
	LTVector							m_vVel;			// velocity, units per second
	float								m_fUnused;		// never written or read
};

// One precomputed emission: the offset from the emitter and the start velocity
struct SS_EMISSION
{
	LTVector							m_vPos;
	LTVector							m_vVel;
};

// The sprite array: a fixed block and a used count, removing an element by moving the last one into the hole
#ifdef _MSC_VER
#define SS_FORCEINLINE	__forceinline
#else
#define SS_FORCEINLINE	inline
#endif

template <class T> class CFxSwapList
{
	public :

										CFxSwapList() { m_pData = NULL; m_nSize = 0; m_nUsed = 0; }
										~CFxSwapList() { Term(); }

		void							Term()
										{
											if (m_pData) delete [] m_pData;
											m_pData = NULL;
											m_nSize = 0;
											m_nUsed = 0;
										}

		// Takes a block from the caller's new T[nSize]
		void							Attach(T *pData, uint32 nSize)
										{
											m_pData = pData;
											if (m_pData)
											{
												m_nSize = nSize;
												m_nUsed = 0;
											}
										}

		T*								Add()
										{
											if (m_nUsed < m_nSize) return &m_pData[m_nUsed ++];
											return NULL;
										}

		SS_FORCEINLINE void				Remove(T *pElem)
										{
											if (!m_nUsed) return;

											if ((uint32)(pElem - m_pData) == m_nUsed - 1)
											{
												m_nUsed --;
											}
											else
											{
												*pElem = m_pData[m_nUsed - 1];
												m_nUsed --;
											}
										}

		T*								GetData() { return m_pData; }
		uint32							GetSize() { return m_nSize; }
		uint32							GetUsed() { return m_nUsed; }

	private :

		T							   *m_pData;
		uint32							m_nSize;
		uint32							m_nUsed;
};

class CSpriteSystem : public CBaseFX
{
	public :

		// Constructor

										CSpriteSystem();

		// Destructor

										~CSpriteSystem();

		// Member Functions

		bool							Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		void							Term();
		bool							Update(float tmCur);
		bool							IsFinished() { return m_collSprites.GetUsed() ? false : true; }
		void							Unfreeze(float tmUnfreeze)
										{
											if (m_bFrozen) m_tmLastEmission += tmUnfreeze - m_tmFreeze;

											CBaseFX::Unfreeze(tmUnfreeze);
										}
		void							SetDetail(float fDetail);

	protected :

		void							AddSpriteQuad(LTVector vPos, float fWidth, float fHeight, PTTEXTURE hTex, uint8 r, uint8 g, uint8 b, uint8 a);

		// Member Variables

		uint32							m_nBaseSpritesPerEmission;	// the property, which SetDetail scales into m_nSpritesPerEmission
		char							m_sSpriteName[128];			// "Sprite", the part after the '|'
		CFxSwapList<SS_SPRITE>			m_collSprites;
		uint32							m_nSpritesPerEmission;		// default 1
		float							m_tmLastEmission;			// default -1e9
		float							m_fEmissionInterval;		// default 1 (property default 0.01)
		float							m_fSpriteLifespan;			// default 1 (property default 2)
		uint32							m_nEmissionType;			// SS_ above
		float							m_fRadius;					// default 100 (property default 10)
		LTVector						m_vPlaneDir;				// default (0, 1, 0)
		LTVector						m_vPerp1;					// m_vPerp2 x m_vPlaneDir
		LTVector						m_vPerp2;					// (0, 1, 0) x m_vPlaneDir, or (-1, 0, 0) x it when the plane is (0, 1, 0) or (0, -1, 0)
		float							m_fVelocity;				// default 10
		LTVector						m_vWindDir;					// default (0, -1, 0); Init scales it by WindAmount
		float							m_fWindAmount;				// default 1
		LTMatrix						m_mRotation;				// rebuilt each Update while m_bUseRotation
		bool							m_bUseRotation;				// RotateAdd is not (0, 0, 0)
		LTVector						m_vRotation;				// radians, += RotateAdd per Update
		SS_EMISSION					   *m_pEmissions;				// SS_NUM_EMISSIONS of them
		uint32							m_nAlphaType;				// SS_ALPHA_ above
		HOBJECT							m_hSprite;					// the OT_SPRITE, never shown
		PTTEXTURE					   *m_pTexArray;				// one texture per frame
		float							m_fSpriteLen;				// anim length, seconds
		uint32							m_nSpriteFrames;
		float							m_fStretchU;				// default 1
		float							m_fStretchV;				// default 1
};

void fxGetSpriteSystemProps(CFastList<FX_PROP> *pList);

#endif // __SPRITESYSTEMFX_H__
