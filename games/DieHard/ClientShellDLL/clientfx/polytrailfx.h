// CPolyTrailFX, the "PolyTrail" effect, which CLIENTFX.FXF uses once for a rocket trail.
// A section is added every SectionInterval seconds at the effect's position, and each frame Update
// draws a camera facing quad per pair of sections itself. Its engine object only carries the position.

#ifndef __POLYTRAILFX_H__
#define __POLYTRAILFX_H__

#include "basefx.h"

// The draw primitive vertex and triangle the module's buffers hold, which NOLF's SDK lacks.
// Jupiter's header guard keeps them from being defined twice.
#include "iltdrawprim.h"

#ifndef __ILTDRAWPRIM_H__
#define __ILTDRAWPRIM_H__
	struct LT_VERTRGBA
	{
		uint8							b, g, r, a;
	};

	struct LT_VERTGT
	{
		float							x, y, z;
		LT_VERTRGBA						rgba;
		float							u, v;
	};

	struct LT_POLYGT3
	{
		LT_VERTGT						verts[3];
	};
#endif

// DIEHARD: a pointer, so the texture handle keeps its width in a 64 bit build
	typedef HTEXTURE					PTTEXTURE;

// The module's draw buffers, shared with SpriteSystem, with the two counts after them
#define MAX_BUFFER_TRIS						0x2000
#define MAX_BUFFER_VERTS					(MAX_BUFFER_TRIS * 3)

extern LTVector				g_pVerts[MAX_BUFFER_VERTS];
extern LT_POLYGT3			g_pTris[MAX_BUFFER_TRIS];
extern uint32				g_nTris;
extern uint32				g_nVerts;

// One section of the trail
struct PT_TRAIL_SECTION
{
	LTVector			m_vPos;			// world position
	LTVector			m_vTran;		// position in camera space
	LTVector			m_vBisector;	// offset of half the width, in camera space
	uint8				m_red;
	uint8				m_blue;
	uint8				m_green;
	uint8				m_alpha;
	float				m_fScale;		// never read or written here
	float				m_uVal;			// texture u along the trail
	float				m_tmCreated;	// absolute time the section was added
};

class CPolyTrailFX : public CBaseFX
{
	public :

		// Constuctor

								CPolyTrailFX();

		// Destructor

								~CPolyTrailFX();

		// Member Functions

		bool					Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps);
		void					Term();
		bool					Update(float tmCur);
		bool					IsFinished() { return (m_collPathPts.GetSize() == 0) ? true : false; }
		void					OnRendererShutdown();

	protected :

		CLinkList<PT_TRAIL_SECTION>	m_collPathPts;
		float					m_tmLastAddPt;				// GetTime() of the last section added
		float					m_tmAddPtInterval;			// "SectionInterval"
		float					m_tmSectionLifespan;		// "SectionLifespan"
		uint32					m_nMaxTrailLength;			// "TrailLen"
		PTTEXTURE				m_hTexture;
		uint32					m_dwWidth;					// texture width
		uint32					m_dwHeight;					// texture height
		float					m_fTrailWidth;				// "TrailWidth"
		float					m_uOffset;
		float					m_uAdd;						// "UAdd", u per second
		char					m_sPath[128];				// "Texture"
		bool					m_bLoadFailed;
};

// The trail draw Lightning calls: the list in camera space, camera facing at a constant width and color
void DrawPolyTrail(ILTClient *pClientDE, CLinkList<PT_TRAIL_SECTION> *pList, HOBJECT hCamera,
				   float fWidth, uint8 r, uint8 g, uint8 b, uint8 a, PTTEXTURE hTexture, bool bUnused);

void fxGetPolyTrailProps(CFastList<FX_PROP> *pList);

#endif // __POLYTRAILFX_H__
