// CPolyTrailFX, the trail effect, and the camera facing trail draw Lightning shares.
// No engine object draws the trail. Each Update moves its sections into camera space, writes two
// triangles per segment into the module's shared buffer and draws it through ILTDrawPrim.

#include "polytrailfx.h"
#include "clientfx.h"

// Jupiter's ILTClient has both interfaces the trail draws through behind accessors

#define PT_TEXINTERFACE(pClient)	(pClient)->GetTexInterface()
#define PT_DRAWPRIM(pClient)		(pClient)->GetDrawPrim()


// Helper functions

// The camera transform is forced inline in both callers
#ifdef _MSC_VER
#define PT_FORCEINLINE	__forceinline
#else
#define PT_FORCEINLINE	inline
#endif

inline void SetupVert(LT_POLYGT3 *pPoly, int nIndex, float x, float y, float z, uint8 r, uint8 g, uint8 b, uint8 a, float u, float v)
{
	pPoly->verts[nIndex].x = x;
	pPoly->verts[nIndex].y = y;
	pPoly->verts[nIndex].z = z;
	pPoly->verts[nIndex].rgba.r = r;
	pPoly->verts[nIndex].rgba.g = g;
	pPoly->verts[nIndex].rgba.b = b;
	pPoly->verts[nIndex].rgba.a = a;
	pPoly->verts[nIndex].u = u;
	pPoly->verts[nIndex].v = v;
}

// The world to camera transform of hCamera
PT_FORCEINLINE LTMatrix GetCamTransform(ILTClient *pClientDE, HOBJECT hCamera)
{
	LTVector vPos;
	LTVector vRight, vUp, vForward;
	LTRotation orient;

	pClientDE->GetObjectPos(hCamera, &vPos);
	pClientDE->GetObjectRotation(hCamera, &orient);
	pClientDE->GetRotationVectors(&orient, &vUp, &vRight, &vForward);

	vPos.x = -vPos.x;
	vPos.y = -vPos.y;
	vPos.z = -vPos.z;

	LTMatrix mTran, mRot, mFull;

	Mat_SetBasisVectors(&mRot, &vRight, &vUp, &vForward);
	MatTranspose3x3(&mRot);

	Mat_Identity(&mTran);
	mTran.m[0][3] = vPos.x;
	mTran.m[1][3] = vPos.y;
	mTran.m[2][3] = vPos.z;

	MatMul(&mFull, &mRot, &mTran);

	return mFull;
}

//------------------------------------------------------------------
//
//   FUNCTION : CPolyTrailFX()
//
//   PURPOSE  : Standard constuctor
//
//------------------------------------------------------------------

CPolyTrailFX::CPolyTrailFX()
:	m_dwWidth			(1),
	m_dwHeight			(1)
{
	m_tmAddPtInterval	= 0.1f;
	m_nMaxTrailLength	= 40;
	m_tmSectionLifespan	= 2.0f;
	m_hTexture			= NULL;
	m_uOffset			= 0.0f;
	m_uAdd				= 0.0f;
	m_fTrailWidth		= 20.0f;
	m_bLoadFailed		= false;
}

//------------------------------------------------------------------
//
//   FUNCTION : ~CPolyTrailFX
//
//   PURPOSE  : Standard destructor
//
//------------------------------------------------------------------

CPolyTrailFX::~CPolyTrailFX()
{
	if (m_hObject) m_pClientDE->DeleteObject(m_hObject);
	m_hObject = NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : Init()
//
//   PURPOSE  : Initialises class CPolyTrailFX
//
//------------------------------------------------------------------

bool CPolyTrailFX::Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps)
{
	ObjectCreateStruct ocs;
	INIT_OBJECTCREATESTRUCT(ocs);

	LTVector vSave = pData->m_vPos;

	// Perform base class initialisation

	if (!CBaseFX::Init(pClientDE, pData, pProps)) return false;

	// Read in the properties

	CLinkListNode<FX_PROP> *pNode = pProps->GetHead();

	while (pNode)
	{
		if (!stricmp(pNode->m_Data.m_sName, "Texture"))
		{
			char sTmp[128];
			strcpy(sTmp, pNode->m_Data.m_data.m_sVal);

			// The path property is "ext|path": keep the part after the bar

			strtok(sTmp, "|");
			char *sPath = strtok(NULL, "|");
			if (sPath) strcpy(m_sPath, sPath);
		}
		else if (!stricmp(pNode->m_Data.m_sName, "TrailWidth"))
		{
			m_fTrailWidth = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "UAdd"))
		{
			m_uAdd = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "SectionLifespan"))
		{
			m_tmSectionLifespan = pNode->m_Data.m_data.m_fVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "TrailLen"))
		{
			m_nMaxTrailLength = pNode->m_Data.m_data.m_nVal;
		}
		else if (!stricmp(pNode->m_Data.m_sName, "SectionInterval"))
		{
			m_tmAddPtInterval = pNode->m_Data.m_data.m_fVal;
		}

		pNode = pNode->m_pNext;
	}

	// Create the object the trail follows

	LTVector vPos;
	m_pClientDE->GetObjectPos(m_hParent, &vPos);

	LTVector vScale;
	vScale.x = 1.0f;
	vScale.y = 1.0f;
	vScale.z = 1.0f;

	ocs.m_ObjectType	= OT_NORMAL;
	ocs.m_Flags			= FLAG_NOLIGHT;
	ocs.m_Pos			= vPos;
	ocs.m_Scale			= vScale;

	m_hObject = m_pClientDE->CreateObject(&ocs);

	// Make sure we don't exceed the total length of the polytrail....

	LTVector vStart, vEnd;

	vStart = vSave;
	m_pClientDE->GetObjectPos(m_hParent, &vEnd);

	float fLen = (vStart - vEnd).Mag();

	if (fLen > 256.0f)
	{
		// This is too big of a distance, start polytrail at the right spot...

		vSave = m_vPos;
	}

	// Add an initial point, twice

	PT_TRAIL_SECTION ts;
	ts.m_vPos		= vSave + m_vMotionOffset + m_vRandOffset;
	ts.m_tmCreated	= m_pClientDE->GetTime();
	ts.m_uVal		= 0.0f;

	m_collPathPts.AddTail(ts);
	m_collPathPts.AddTail(ts);

	m_tmLastUpdate = m_pClientDE->GetTime();

	// Success !!

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : Term()
//
//   PURPOSE  : Terminates class CPolyTrailFX
//
//------------------------------------------------------------------

void CPolyTrailFX::Term()
{
	if (m_hObject) m_pClientDE->DeleteObject(m_hObject);
	m_hObject = NULL;

	delete this;
}

//------------------------------------------------------------------
//
//   FUNCTION : Update()
//
//   PURPOSE  : Updates class CPolyTrailFX: adds and ages the sections
//              and draws the trail
//
//------------------------------------------------------------------

bool CPolyTrailFX::Update(float tmCur)
{
	if ((!m_hTexture) && (!m_bLoadFailed))
	{
		PT_TEXINTERFACE(m_pClientDE)->FindTextureFromName(m_hTexture, m_sPath);

		if (m_hTexture)
		{
			// Retrieve texture dims

			PT_TEXINTERFACE(m_pClientDE)->GetTextureDims(m_hTexture, m_dwWidth, m_dwHeight);
		}
		else
		{
			m_bLoadFailed = true;
		}
	}

	// Base class update first

	if (!CBaseFX::Update(tmCur)) return false;

	if ((m_collPathPts.GetSize() < 2) && (m_dwState == FS_SHUTDOWN))
	{
		m_collPathPts.RemoveAll();
		return true;
	}

	if (!(m_dwState & FS_SHUTDOWN) &&
		(m_collPathPts.GetSize() < m_nMaxTrailLength) &&
		((m_pClientDE->GetTime() - m_tmLastAddPt > m_tmAddPtInterval) || (m_collPathPts.GetSize() == 1)))
	{
		LTVector vNew; vNew = m_vPos + m_vMotionOffset + m_vRandOffset;

		// Add a new trail section

		PT_TRAIL_SECTION ts;
		ts.m_vPos		= vNew;
		ts.m_tmCreated	= tmCur;

		// Compute u coordinate

		if (m_collPathPts.GetSize())
		{
			LTVector vPrev = m_collPathPts.GetTail()->m_Data.m_vPos;
			float fUPrev = m_collPathPts.GetTail()->m_Data.m_uVal;

			float fWidth = (float)m_dwWidth;
			float fScalar = fWidth / m_fTrailWidth;

			ts.m_uVal = fUPrev + ((((vNew - vPrev).Mag()) / fWidth) * fScalar);
		}
		else
		{
			ts.m_uVal = 0.0f;
		}

		m_collPathPts.AddTail(ts);

		m_tmLastAddPt = tmCur;
	}

	// Render the tube....

	if (m_collPathPts.GetSize() < 2) return true;

	CLinkListNode<PT_TRAIL_SECTION> *pNode = m_collPathPts.GetHead();

	// Fudge the last point to be the current one...

	m_collPathPts.GetTail()->m_Data.m_vPos = m_vPos + m_vMotionOffset + m_vRandOffset;

	// Transform the path

	LTMatrix mCam = GetCamTransform(m_pClientDE, m_hCamera);

	while (pNode)
	{
		mCam.Apply(pNode->m_Data.m_vPos, pNode->m_Data.m_vTran);
		pNode = pNode->m_pNext;
	}

	// Do some precalculations

	pNode = m_collPathPts.GetHead();

	while (pNode)
	{
		LTVector vBisector;
		vBisector.z = 0.0f;

		// Compute the midpoint vectors

		if (pNode == m_collPathPts.GetHead())
		{
			LTVector vStart = pNode->m_Data.m_vTran;
			LTVector vEnd   = pNode->m_pNext->m_Data.m_vTran;

			vBisector.x = vEnd.y - vStart.y;
			vBisector.y = -(vEnd.x - vStart.x);
		}
		else if (pNode == m_collPathPts.GetTail())
		{
			LTVector vEnd   = pNode->m_Data.m_vTran;
			LTVector vStart = pNode->m_pPrev->m_Data.m_vTran;

			vBisector.x = vEnd.y - vStart.y;
			vBisector.y = -(vEnd.x - vStart.x);
		}
		else
		{
			LTVector vPrev  = pNode->m_pPrev->m_Data.m_vTran;
			LTVector vStart = pNode->m_Data.m_vTran;
			LTVector vEnd   = pNode->m_pNext->m_Data.m_vTran;

			float x1 = vEnd.y - vStart.y;
			float y1 = -(vEnd.x - vStart.x);

			float x2 = vStart.y - vPrev.y;
			float y2 = -(vStart.x - vPrev.x);

			vBisector.x = (x1 + x2) / 2.0f;
			vBisector.y = (y1 + y2) / 2.0f;
		}

		vBisector.Norm(m_fTrailWidth);
		pNode->m_Data.m_vBisector = vBisector;

		// Setup the colour

		if (pNode != m_collPathPts.GetTail())
		{
			float r, g, b, a;
			CalcColour(pNode->m_Data.m_tmCreated, tmCur, m_tmSectionLifespan, &r, &g, &b, &a);

			int ir = (int)(r * 255.0f);
			int ig = (int)(g * 255.0f);
			int ib = (int)(b * 255.0f);
			int ia = (int)(a * 255.0f);

			if (ir < 0) ir = 0;
			if (ig < 0) ig = 0;
			if (ib < 0) ib = 0;
			if (ia < 0) ia = 0;

			if (ir > 255) ir = 255;
			if (ig > 255) ig = 255;
			if (ib > 255) ib = 255;
			if (ia > 255) ia = 255;

			pNode->m_Data.m_red		= ir;
			pNode->m_Data.m_green	= ig;
			pNode->m_Data.m_blue	= ib;
			pNode->m_Data.m_alpha	= ia;
		}
		else if (m_collColourKeys.GetSize())
		{
			// The newest section takes the first key's color as it stands

			pNode->m_Data.m_red		= (uint8)m_collColourKeys.GetHead()->m_Data.m_red;
			pNode->m_Data.m_green	= (uint8)m_collColourKeys.GetHead()->m_Data.m_green;
			pNode->m_Data.m_blue	= (uint8)m_collColourKeys.GetHead()->m_Data.m_blue;
			pNode->m_Data.m_alpha	= (uint8)m_collColourKeys.GetHead()->m_Data.m_alpha;
		}

		pNode = pNode->m_pNext;
	}

	LT_POLYGT3 *pTri = g_pTris;
	g_nTris = 0;
	g_nVerts = 0;
	LTVector *pVerts = g_pVerts;

	// Delete any dead nodes

	pNode = m_collPathPts.GetHead();

	while (pNode->m_pNext)
	{
		CLinkListNode<PT_TRAIL_SECTION> *pDelNode = NULL;

		if (m_pClientDE->GetTime() >= pNode->m_Data.m_tmCreated + m_tmSectionLifespan)
		{
			pDelNode = pNode;
		}

		pNode = pNode->m_pNext;

		if (pDelNode) m_collPathPts.Remove(pDelNode);
	}

	// Draw the polylist

	ILTDrawPrim *pDrawPrimLT = PT_DRAWPRIM(m_pClientDE);

	pNode = m_collPathPts.GetHead();

	pDrawPrimLT->SetTexture(m_hTexture);

	// DIEHARD: the inverse of the camera transform is computed and never used

	while (pNode->m_pNext)
	{
		LTVector vStart = pNode->m_Data.m_vTran;
		LTVector vEnd   = pNode->m_pNext->m_Data.m_vTran;

		LTVector vBisector1 = pNode->m_Data.m_vBisector;
		LTVector vBisector2 = pNode->m_pNext->m_Data.m_vBisector;

		*pVerts ++ = vStart + vBisector1;
		*pVerts ++ = vEnd + vBisector2;
		*pVerts ++ = vEnd - vBisector2;
		*pVerts ++ = vStart - vBisector1;

		uint8 r1 = pNode->m_Data.m_red;
		uint8 g1 = pNode->m_Data.m_green;
		uint8 b1 = pNode->m_Data.m_blue;
		uint8 a1 = pNode->m_Data.m_alpha;
		float u1 = pNode->m_Data.m_uVal + m_uOffset;

		uint8 r2 = pNode->m_pNext->m_Data.m_red;
		uint8 g2 = pNode->m_pNext->m_Data.m_green;
		uint8 b2 = pNode->m_pNext->m_Data.m_blue;
		uint8 a2 = pNode->m_pNext->m_Data.m_alpha;
		float u2 = pNode->m_pNext->m_Data.m_uVal + m_uOffset;

		SetupVert(pTri, 0, g_pVerts[g_nVerts].x, g_pVerts[g_nVerts].y, g_pVerts[g_nVerts].z, r1, g1, b1, a1, u1, 0.0f);
		SetupVert(pTri, 1, g_pVerts[g_nVerts + 1].x, g_pVerts[g_nVerts + 1].y, g_pVerts[g_nVerts + 1].z, r2, g2, b2, a2, u2, 0.0f);
		SetupVert(pTri, 2, g_pVerts[g_nVerts + 2].x, g_pVerts[g_nVerts + 2].y, g_pVerts[g_nVerts + 2].z, r2, g2, b2, a2, u2, 1.0f);

		pTri ++;
		g_nTris ++;

		SetupVert(pTri, 0, g_pVerts[g_nVerts].x, g_pVerts[g_nVerts].y, g_pVerts[g_nVerts].z, r1, g1, b1, a1, u1, 0.0f);
		SetupVert(pTri, 1, g_pVerts[g_nVerts + 2].x, g_pVerts[g_nVerts + 2].y, g_pVerts[g_nVerts + 2].z, r2, g2, b2, a2, u2, 1.0f);
		SetupVert(pTri, 2, g_pVerts[g_nVerts + 3].x, g_pVerts[g_nVerts + 3].y, g_pVerts[g_nVerts + 3].z, r1, g1, b1, a1, u1, 1.0f);

		pTri ++;
		g_nTris ++;

		g_nVerts += 4;

		pNode = pNode->m_pNext;
	}

	// Increment the offset

	m_uOffset += (tmCur - m_tmLastUpdate) * m_uAdd;

	if (g_bAppFocus)
	{
		// Jupiter brackets the draw primitive state and projects through the camera it is given
		pDrawPrimLT->BeginDrawPrim();
		pDrawPrimLT->SetCamera(m_hCamera);
		pDrawPrimLT->SetTransformType(DRAWPRIM_TRANSFORM_CAMERA);
		pDrawPrimLT->SetZBufferMode(DRAWPRIM_ZRO);
		pDrawPrimLT->DrawPrim(g_pTris, g_nTris);
		pDrawPrimLT->SetZBufferMode(DRAWPRIM_ZRW);
		pDrawPrimLT->EndDrawPrim();
	}

	m_tmLastUpdate = tmCur;

	// Success !!

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnRendererShutdown()
//
//   PURPOSE  : Forgets the texture; the next Update looks it up again.
//              Die Hard does not release the handle.
//
//------------------------------------------------------------------

void CPolyTrailFX::OnRendererShutdown()
{
	if (m_hTexture)
	{
		m_hTexture = NULL;
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : fxGetPolyTrailProps()
//
//   PURPOSE  : Returns a list of properties for this FX
//
//------------------------------------------------------------------

void fxGetPolyTrailProps(CFastList<FX_PROP> *pList)
{
	FX_PROP fxProp;

	// Add the base props

	AddBaseProps(pList);

	// Add the class props

	fxProp.Path("Texture", "dtx|...");
	pList->AddTail(fxProp);

	fxProp.Float("TrailWidth", 20.0f);
	pList->AddTail(fxProp);

	fxProp.Int("TrailLen", 50);
	pList->AddTail(fxProp);

	fxProp.Float("SectionLifespan", 1.0f);
	pList->AddTail(fxProp);

	fxProp.Float("UAdd", 0.0f);
	pList->AddTail(fxProp);

	fxProp.Float("SectionInterval", 0.1f);
	pList->AddTail(fxProp);
}

//------------------------------------------------------------------
//
//   FUNCTION : DrawPolyTrail()
//
//   PURPOSE  : Draws a list of sections as a camera-facing trail of
//              constant width and color (Lightning's draw)
//
//------------------------------------------------------------------

void DrawPolyTrail(ILTClient *pClientDE, CLinkList<PT_TRAIL_SECTION> *pList, HOBJECT hCamera,
				   float fWidth, uint8 r, uint8 g, uint8 b, uint8 a, PTTEXTURE hTexture, bool bUnused)
{
	CLinkListNode<PT_TRAIL_SECTION> *pNode = pList->GetHead();

	// Transform the path

	LTMatrix mCam = GetCamTransform(pClientDE, hCamera);

	while (pNode)
	{
		MatVMul(&pNode->m_Data.m_vTran, &mCam, &pNode->m_Data.m_vPos);
		pNode = pNode->m_pNext;
	}

	// Do some precalculations

	pNode = pList->GetHead();

	while (pNode)
	{
		LTVector vBisector;
		vBisector.z = 0.0f;

		// Compute the midpoint vectors

		if (pNode == pList->GetHead())
		{
			LTVector vStart = pNode->m_Data.m_vTran;
			LTVector vEnd   = pNode->m_pNext->m_Data.m_vTran;

			vBisector.x = vEnd.y - vStart.y;
			vBisector.y = -(vEnd.x - vStart.x);
		}
		else if (pNode == pList->GetTail())
		{
			LTVector vEnd   = pNode->m_Data.m_vTran;
			LTVector vStart = pNode->m_pPrev->m_Data.m_vTran;

			vBisector.x = vEnd.y - vStart.y;
			vBisector.y = -(vEnd.x - vStart.x);
		}
		else
		{
			LTVector vPrev  = pNode->m_pPrev->m_Data.m_vTran;
			LTVector vStart = pNode->m_Data.m_vTran;
			LTVector vEnd   = pNode->m_pNext->m_Data.m_vTran;

			float x1 = vEnd.y - vStart.y;
			float y1 = -(vEnd.x - vStart.x);

			float x2 = vStart.y - vPrev.y;
			float y2 = -(vStart.x - vPrev.x);

			vBisector.x = (x1 + x2) / 2.0f;
			vBisector.y = (y1 + y2) / 2.0f;
		}

		vBisector.Norm(fWidth);
		pNode->m_Data.m_vBisector = vBisector;

		pNode->m_Data.m_red		= r;
		pNode->m_Data.m_green	= g;
		pNode->m_Data.m_blue	= b;
		pNode->m_Data.m_alpha	= a;

		pNode = pNode->m_pNext;
	}

	g_nTris = 0;
	g_nVerts = 0;

	LT_POLYGT3 *pTri = g_pTris;
	LTVector *pVerts = g_pVerts;

	if (pList->GetSize() < 2) return;

	// Draw the polylist

	ILTDrawPrim *pDrawPrimLT = PT_DRAWPRIM(pClientDE);

	pNode = pList->GetHead();

	pDrawPrimLT->SetTexture(hTexture);

	while (pNode->m_pNext)
	{
		LTVector vStart = pNode->m_Data.m_vTran;
		LTVector vEnd   = pNode->m_pNext->m_Data.m_vTran;

		LTVector vBisector1 = pNode->m_Data.m_vBisector;
		LTVector vBisector2 = pNode->m_pNext->m_Data.m_vBisector;

		*pVerts ++ = vStart + vBisector1;
		*pVerts ++ = vEnd + vBisector2;
		*pVerts ++ = vEnd - vBisector2;
		*pVerts ++ = vStart - vBisector1;

		uint8 r1 = pNode->m_Data.m_red;
		uint8 g1 = pNode->m_Data.m_green;
		uint8 b1 = pNode->m_Data.m_blue;
		uint8 a1 = pNode->m_Data.m_alpha;

		uint8 r2 = pNode->m_pNext->m_Data.m_red;
		uint8 g2 = pNode->m_pNext->m_Data.m_green;
		uint8 b2 = pNode->m_pNext->m_Data.m_blue;
		uint8 a2 = pNode->m_pNext->m_Data.m_alpha;

		SetupVert(pTri, 0, g_pVerts[g_nVerts].x, g_pVerts[g_nVerts].y, g_pVerts[g_nVerts].z, r1, g1, b1, a1, 0.0f, 0.0f);
		SetupVert(pTri, 1, g_pVerts[g_nVerts + 1].x, g_pVerts[g_nVerts + 1].y, g_pVerts[g_nVerts + 1].z, r2, g2, b2, a2, 1.0f, 0.0f);
		SetupVert(pTri, 2, g_pVerts[g_nVerts + 2].x, g_pVerts[g_nVerts + 2].y, g_pVerts[g_nVerts + 2].z, r2, g2, b2, a2, 0.0f, 1.0f);

		pTri ++;

		SetupVert(pTri, 0, g_pVerts[g_nVerts].x, g_pVerts[g_nVerts].y, g_pVerts[g_nVerts].z, r1, g1, b1, a1, 1.0f, 0.0f);
		SetupVert(pTri, 1, g_pVerts[g_nVerts + 2].x, g_pVerts[g_nVerts + 2].y, g_pVerts[g_nVerts + 2].z, r2, g2, b2, a2, 1.0f, 1.0f);
		SetupVert(pTri, 2, g_pVerts[g_nVerts + 3].x, g_pVerts[g_nVerts + 3].y, g_pVerts[g_nVerts + 3].z, r1, g1, b1, a1, 0.0f, 1.0f);

		pTri ++;

		g_nTris += 2;
		g_nVerts += 4;

		pNode = pNode->m_pNext;
	}

	if (g_bAppFocus)
	{
		pDrawPrimLT->BeginDrawPrim();
		pDrawPrimLT->SetCamera(hCamera);
		pDrawPrimLT->SetTransformType(DRAWPRIM_TRANSFORM_CAMERA);
		pDrawPrimLT->DrawPrim(g_pTris, g_nTris);
		pDrawPrimLT->EndDrawPrim();
	}
}

