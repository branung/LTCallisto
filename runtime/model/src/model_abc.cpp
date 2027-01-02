#include "bdefs.h"
#include "model.h"
#include "model_abc.h"
#include "ltb.h"
#include "iltstream.h"

#include <math.h>
#include <string.h>
#include "era_vars.h"

// D3D vertex stream flags
#define ABC_VERTDATATYPE_POSITION   0x0001
#define ABC_VERTDATATYPE_NORMAL     0x0002
#define ABC_VERTDATATYPE_UVSETS_1   0x0010

#define ABC_STREAM_FLAGS  (ABC_VERTDATATYPE_POSITION | \
                           ABC_VERTDATATYPE_NORMAL   | \
                           ABC_VERTDATATYPE_UVSETS_1)

// float3 position + float3 normal + float2 uv
#define ABC_VERTEX_SIZE   32

// CRenderObject::RENDER_OBJECT_TYPES
#define ABC_RO_RIGIDMESH  4
#define ABC_RO_SKELMESH   5
#define ABC_RO_VAMESH     6   // CRenderObject::eVAMesh

#define ABC_FILE_TOKEN    "MonolithExport Model File v6"

// 1 mirrors model data in z at load, as Shogo's renderer did
// 0 leaves it as authored. 
int32 g_bLT1ModelMirror = 1;

// LT1 node flags
#define ABC_NODEFLAG_NULL         1
#define ABC_NODEFLAG_TRIANGLES    2
#define ABC_NODEFLAG_DEFORMATION  4

#define ABC_MAX_NODES       256
#define ABC_MAX_VERTS       65535
#define ABC_MAX_TRIS        65535
#define ABC_MAX_ANIMS       512
#define ABC_MAX_KEYFRAMES   4096


// Bounds-checked sequential reader over a memory buffer
class CABCReader
{
public:

	CABCReader(const uint8 *pData, uint32 len)
		: m_pData(pData), m_Len(len), m_Pos(0), m_bBad(false) {}

	bool  Bad() const     { return m_bBad; }
	uint32 Pos() const    { return m_Pos; }

	void SeekTo(uint32 pos)
	{
		if (pos > m_Len)
			m_bBad = true;
		else
			m_Pos = pos;
	}

	const uint8* Raw(uint32 n)
	{
		if (m_bBad || m_Pos + n > m_Len || m_Pos + n < m_Pos)
		{
			m_bBad = true;
			return LTNULL;
		}
		const uint8 *p = m_pData + m_Pos;
		m_Pos += n;
		return p;
	}

	uint8  U8()  { const uint8 *p = Raw(1); return p ? *p : 0; }
	int8   I8()  { return (int8)U8(); }

	uint16 U16() { const uint8 *p = Raw(2); uint16 v = 0; if (p) memcpy(&v, p, 2); return v; }
	uint32 U32() { const uint8 *p = Raw(4); uint32 v = 0; if (p) memcpy(&v, p, 4); return v; }
	float  F32() { const uint8 *p = Raw(4); float  v = 0; if (p) memcpy(&v, p, 4); return v; }

	// ABC strings are uint16 length followed by unterminated characters
	void Str(char *pOut, uint32 maxBytes)
	{
		uint16 n = U16();
		const uint8 *p = Raw(n);
		uint32 copy = (n < maxBytes - 1) ? n : maxBytes - 1;
		if (p && maxBytes)
			memcpy(pOut, p, copy);
		if (maxBytes)
			pOut[p ? copy : 0] = 0;
	}

	void Skip(uint32 n) { Raw(n); }

private:

	const uint8 *m_pData;
	uint32       m_Len;
	uint32       m_Pos;
	bool         m_bBad;
};


// Growable output buffer
class CLTBWriter
{
public:

	CLTBWriter() : m_pData(LTNULL), m_Size(0), m_Cap(0), m_bBad(false) {}
	~CLTBWriter() { delete[] m_pData; }

	bool    Bad() const  { return m_bBad; }
	uint32  Size() const { return m_Size; }

	// Hands ownership of the buffer to the caller
	uint8* Detach(uint32 *pSize)
	{
		uint8 *p = m_pData;
		*pSize = m_Size;
		m_pData = LTNULL;
		m_Size = m_Cap = 0;
		return p;
	}

	void Write(const void *pData, uint32 n)
	{
		if (m_bBad)
			return;
		if (!Reserve(m_Size + n))
			return;
		memcpy(m_pData + m_Size, pData, n);
		m_Size += n;
	}

	void U8(uint8 v)   { Write(&v, 1); }
	void U16(uint16 v) { Write(&v, 2); }
	void U32(uint32 v) { Write(&v, 4); }
	void I32(int32 v)  { Write(&v, 4); }
	void F32(float v)  { Write(&v, 4); }

	// Model::LoadString -> CGenLTStream::ReadString: uint16 length, then characters with no terminator
	void Str(const char *p)
	{
		uint32 n = p ? (uint32)strlen(p) : 0;
		U16((uint16)n);
		if (n)
			Write(p, n);
	}

	// Patch a uint32 already written, for sizes only known afterwards.
	void PatchU32(uint32 offset, uint32 v)
	{
		if (!m_bBad && offset + 4 <= m_Size)
			memcpy(m_pData + offset, &v, 4);
	}

private:

	bool Reserve(uint32 need)
	{
		if (need <= m_Cap)
			return true;

		uint32 cap = m_Cap ? m_Cap : 4096;
		while (cap < need)
		{
			if (cap > 0x40000000)
			{
				m_bBad = true;
				return false;
			}
			cap *= 2;
		}

		uint8 *pNew = LTNULL;
		LT_MEM_TRACK_ALLOC(pNew = new uint8[cap], LT_MEM_TYPE_MODEL);
		if (!pNew)
		{
			m_bBad = true;
			return false;
		}

		if (m_pData)
		{
			memcpy(pNew, m_pData, m_Size);
			delete[] m_pData;
		}
		m_pData = pNew;
		m_Cap = cap;
		return true;
	}

	uint8  *m_pData;
	uint32  m_Size;
	uint32  m_Cap;
	bool    m_bBad;
};


// Parsed ABC contents.
namespace
{

struct ABCVert
{
	float  x, y, z;
	float  nx, ny, nz;
	uint8  iNode;
};

struct ABCTri
{
	float   u[3], v[3];
	uint16  idx[3];
};

struct ABCNode
{
	char    szName[64];
	uint16  iIndex;
	uint8   nFlags;
	uint32  nChildren;
	uint32  nMDVerts;

	// Which vertices this node deforms
	uint16 *pMDVerts;
};

struct ABCKey
{
	uint32  nTime;
	char    szString[128];
};

// One node's keyframe track within one animation.
struct ABCNodeTrack
{
	LTVector *pPos;		// nKeyFrames entries
	float    *pQuat;	// nKeyFrames * 4 entries, x,y,z,w as stored

	// Vertex animation for a node that owns an MD vertex list
	float    *pMDPos;

	// That animation's decompression translate for this node, with the same z mirror as pMDPos.
	// LT1's model warble scales a vertex about it. Only meaningful where pMDPos is set
	float     vMDXlate[3];
};

struct ABCAnim
{
	char           szName[64];
	uint32         nLength;
	LTVector       vDims;
	uint32         nKeyFrames;
	ABCKey        *pKeys;
	ABCNodeTrack  *pTracks;   // One per node
};

struct ABCModel
{
	ABCModel()
	{
		memset(this, 0, sizeof(*this));
	}

	~ABCModel()
	{
		delete[] pVerts;
		delete[] pTris;
		if (pNodes)
		{
			for (uint32 i = 0; i < nNodes; i++)
				delete[] pNodes[i].pMDVerts;
		}
		delete[] pNodes;
		delete[] pBindGlobals;

		if (pAnims)
		{
			for (uint32 i = 0; i < nAnims; i++)
			{
				delete[] pAnims[i].pKeys;
				if (pAnims[i].pTracks)
				{
					for (uint32 n = 0; n < nNodes; n++)
					{
						delete[] pAnims[i].pTracks[n].pPos;
						delete[] pAnims[i].pTracks[n].pQuat;
						delete[] pAnims[i].pTracks[n].pMDPos;
					}
					delete[] pAnims[i].pTracks;
				}
			}
			delete[] pAnims;
		}
	}

	char      szCommandString[256];

	ABCVert  *pVerts;
	uint32    nVerts; // Vertices in the full-detail mesh
	ABCTri   *pTris;
	uint32    nTris;

	ABCNode  *pNodes;
	uint32    nNodes;

	ABCAnim  *pAnims;
	uint32    nAnims;

	// Bind-pose global transform per node, composed from animation 0's first keyframe
	LTMatrix *pBindGlobals;

	LTVector  vBoundsMin, vBoundsMax;

	// VertexStartNum[0], the first full detail vertex, where LT1's model warble starts counting
	uint32    iVertStart0;
};

}


// ABC parsing

// Returns the payload offset of a named section, or 0xFFFFFFFF.  
// A section is a name followed by the absolute offset of the next
static uint32 abc_FindSection(const uint8 *pData, uint32 len, const char *pWant)
{
	CABCReader r(pData, len);
	uint32 guard = 0;

	while (!r.Bad() && guard++ < 64)
	{
		char szName[64];
		r.Str(szName, sizeof(szName));
		uint32 nNext = r.U32();

		if (r.Bad())
			break;

		if (stricmp(szName, pWant) == 0)
			return r.Pos();

		if (nNext == 0xFFFFFFFF || nNext >= len)
			break;
		r.SeekTo(nNext);
	}
	return 0xFFFFFFFF;
}


static bool abc_ParseHeader(const uint8 *pData, uint32 len, ABCModel &m)
{
	uint32 off = abc_FindSection(pData, len, "Header");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	char szToken[128];
	r.Str(szToken, sizeof(szToken));
	if (strcmp(szToken, ABC_FILE_TOKEN) != 0)
		return false;

	r.Str(m.szCommandString, sizeof(m.szCommandString));
	return !r.Bad();
}


static bool abc_ParseGeometry(const uint8 *pData, uint32 len, ABCModel &m)
{
	uint32 off = abc_FindSection(pData, len, "Geometry");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	m.vBoundsMin.x = r.F32(); m.vBoundsMin.y = r.F32(); m.vBoundsMin.z = r.F32();
	m.vBoundsMax.x = r.F32(); m.vBoundsMax.y = r.F32(); m.vBoundsMax.z = r.F32();

	uint32 nLODVerts = r.U32();
	if (nLODVerts > ABC_MAX_VERTS)
		return false;

	m.iVertStart0 = r.U16();
	r.Skip(2 * nLODVerts);

	uint32 nTris = r.U32();
	if (r.Bad() || nTris == 0 || nTris > ABC_MAX_TRIS)
		return false;

	LT_MEM_TRACK_ALLOC(m.pTris = new ABCTri[nTris], LT_MEM_TYPE_MODEL);
	if (!m.pTris)
		return false;
	m.nTris = nTris;

	for (uint32 i = 0; i < nTris; i++)
	{
		ABCTri &t = m.pTris[i];
		for (uint32 c = 0; c < 3; c++)
		{
			t.u[c] = r.F32();
			t.v[c] = r.F32();
		}
		t.idx[0] = r.U16();
		t.idx[1] = r.U16();
		t.idx[2] = r.U16();
		r.Skip(3); // Face normal, 3 signed bytes
	}

	uint32 nAllVerts = r.U32();
	uint32 nNormalVerts = r.U32();

	if (r.Bad() || nAllVerts == 0 || nAllVerts > ABC_MAX_VERTS ||
	    nNormalVerts == 0 || nNormalVerts > nAllVerts)
		return false;

	LT_MEM_TRACK_ALLOC(m.pVerts = new ABCVert[nAllVerts], LT_MEM_TYPE_MODEL);
	if (!m.pVerts)
		return false;

	for (uint32 i = 0; i < nAllVerts; i++)
	{
		ABCVert &v = m.pVerts[i];

		// LT1's model mirror, baked in at load.
		// The z is negated on every vertex, normal, keyframe translation and quaternion
		const float fMirrorZ = g_bLT1ModelMirror ? -1.0f : 1.0f;

		v.x = r.F32();
		v.y = r.F32();
		v.z = fMirrorZ * r.F32();

		// Normals are signed bytes over 127, then renormalised. 
		// The z negation is the same mirror. A sign flip preserves magnitude.
		float nx = (float)r.I8() / 127.0f;
		float ny = (float)r.I8() / 127.0f;
		float nz = fMirrorZ * (float)r.I8() / 127.0f;
		float mag = (float)sqrt(nx * nx + ny * ny + nz * nz);
		if (mag > 0.0001f)
		{
			nx /= mag; ny /= mag; nz /= mag;
		}
		else
		{
			nx = 0.0f; ny = 1.0f; nz = 0.0f;
		}
		v.nx = nx; v.ny = ny; v.nz = nz;

		v.iNode = r.U8();
		r.Skip(4); // Replacements[2]
	}

	// The full-detail mesh is what the triangles index.
	// Keep the whole array so indices stay valid, but report the count the format calls normal
	m.nVerts = nAllVerts;

	return !r.Bad();
}


static bool abc_ParseNodes(const uint8 *pData, uint32 len, ABCModel &m)
{
	uint32 off = abc_FindSection(pData, len, "Nodes");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	uint32 startPos = r.Pos();
	uint32 nCount = 0;

	{
		// Counting pass
		// A node is bounds(24) + name + index(2) + flags(1) + numMDVerts(4) + MDVertList + numChildren(4)
		uint32 remaining = 1;
		while (remaining > 0 && !r.Bad() && nCount < ABC_MAX_NODES)
		{
			r.Skip(24);
			char szName[64];
			r.Str(szName, sizeof(szName));
			r.U16();
			r.U8();
			uint32 nMD = r.U32();
			if (nMD > ABC_MAX_VERTS)
				return false;
			r.Skip(2 * nMD);
			uint32 nKids = r.U32();
			if (nKids > ABC_MAX_NODES)
				return false;

			nCount++;
			remaining += nKids;
			remaining--;
		}

		if (r.Bad() || remaining != 0 || nCount == 0)
			return false;
	}

	LT_MEM_TRACK_ALLOC(m.pNodes = new ABCNode[nCount], LT_MEM_TYPE_MODEL);
	if (!m.pNodes)
		return false;
	m.nNodes = nCount;
	memset(m.pNodes, 0, sizeof(ABCNode) * nCount);

	r.SeekTo(startPos);
	for (uint32 i = 0; i < nCount; i++)
	{
		ABCNode &n = m.pNodes[i];
		r.Skip(24);
		r.Str(n.szName, sizeof(n.szName));
		n.iIndex = r.U16();
		n.nFlags = r.U8();
		n.nMDVerts = r.U32();
		if (n.nMDVerts)
		{
			LT_MEM_TRACK_ALLOC(n.pMDVerts = new uint16[n.nMDVerts], LT_MEM_TYPE_MODEL);
			if (!n.pMDVerts)
				return false;
			for (uint32 v = 0; v < n.nMDVerts; v++)
				n.pMDVerts[v] = r.U16();
		}
		n.nChildren = r.U32();
	}
	return !r.Bad();
}


static bool abc_ParseAnims(const uint8 *pData, uint32 len, ABCModel &m)
{
	uint32 off = abc_FindSection(pData, len, "Animation");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	uint32 nAnims = r.U32();
	if (r.Bad() || nAnims == 0 || nAnims > ABC_MAX_ANIMS)
		return false;

	LT_MEM_TRACK_ALLOC(m.pAnims = new ABCAnim[nAnims], LT_MEM_TYPE_MODEL);
	if (!m.pAnims)
		return false;
	memset(m.pAnims, 0, sizeof(ABCAnim) * nAnims);
	m.nAnims = nAnims;

	for (uint32 a = 0; a < nAnims; a++)
	{
		ABCAnim &an = m.pAnims[a];

		r.Str(an.szName, sizeof(an.szName));
		an.nLength = r.U32();

		// The animation's visual bounds, not its dims.
		// The dims live in their own AnimDims section (shown later).
		LTVector vMin, vMax;
		vMin.x = r.F32(); vMin.y = r.F32(); vMin.z = r.F32();
		vMax.x = r.F32(); vMax.y = r.F32(); vMax.z = r.F32();

		an.vDims.x = (float)fabs(vMax.x - vMin.x) * 0.5f;
		an.vDims.y = (float)fabs(vMax.y - vMin.y) * 0.5f;
		an.vDims.z = (float)fabs(vMax.z - vMin.z) * 0.5f;

		uint32 nKF = r.U32();
		if (r.Bad() || nKF == 0 || nKF > ABC_MAX_KEYFRAMES)
			return false;
		an.nKeyFrames = nKF;

		LT_MEM_TRACK_ALLOC(an.pKeys = new ABCKey[nKF], LT_MEM_TYPE_MODEL);
		if (!an.pKeys)
			return false;

		for (uint32 k = 0; k < nKF; k++)
		{
			an.pKeys[k].nTime = r.U32();
			r.Skip(24);					// Per-keyframe bounds
			r.Str(an.pKeys[k].szString, sizeof(an.pKeys[k].szString));
		}

		LT_MEM_TRACK_ALLOC(an.pTracks = new ABCNodeTrack[m.nNodes], LT_MEM_TYPE_MODEL);
		if (!an.pTracks)
			return false;
		memset(an.pTracks, 0, sizeof(ABCNodeTrack) * m.nNodes);

		for (uint32 n = 0; n < m.nNodes; n++)
		{
			ABCNodeTrack &tr = an.pTracks[n];

			LT_MEM_TRACK_ALLOC(tr.pPos = new LTVector[nKF], LT_MEM_TYPE_MODEL);
			LT_MEM_TRACK_ALLOC(tr.pQuat = new float[nKF * 4], LT_MEM_TYPE_MODEL);
			if (!tr.pPos || !tr.pQuat)
				return false;

			for (uint32 k = 0; k < nKF; k++)
			{
				// The z negation here and on the quaternion below is LT1's model mirror, baked in at load
				const float fMirrorZ = g_bLT1ModelMirror ? -1.0f : 1.0f;

				tr.pPos[k].x = r.F32();
				tr.pPos[k].y = r.F32();
				tr.pPos[k].z = fMirrorZ * r.F32();

				// ABC stores the conjugate of the rotation this engine expects, 
				// and LT1's mirror negates x and y again, so only the z negation survives
				const float fXY = g_bLT1ModelMirror ? 1.0f : -1.0f;

				tr.pQuat[k * 4 + 0] = fXY * r.F32();
				tr.pQuat[k * 4 + 1] = fXY * r.F32();
				tr.pQuat[k * 4 + 2] =  -r.F32();
				tr.pQuat[k * 4 + 3] =        r.F32();
			}

			// Vertex-animation frames and the scale and transform pair that decompresses them, 
			// value * Scale + Transform per component in the node's own space.
			// Every frame is kept, since CD3DVAMesh lerps at draw time
			const uint32 nMD = m.pNodes[n].nMDVerts;
			uint8 *pRaw = LTNULL;
			if (nMD > 0)
			{
				if (m.pNodes[n].pMDVerts)
				{
					LT_MEM_TRACK_ALLOC(pRaw = new uint8[nMD * 3 * nKF], LT_MEM_TYPE_MODEL);
					if (!pRaw)
						return false;
					for (uint32 v = 0; v < nMD * 3 * nKF; v++)
						pRaw[v] = r.U8();
				}
				else
				{
					r.Skip(3 * nMD * nKF);
				}
			}

			LTVector vScale, vXlate;
			vScale.x = r.F32(); vScale.y = r.F32(); vScale.z = r.F32();
			vXlate.x = r.F32(); vXlate.y = r.F32(); vXlate.z = r.F32();

			if (pRaw)
			{
				const float fMirrorZ2 = g_bLT1ModelMirror ? -1.0f : 1.0f;

				// Every frame, decompressed into the track, with the same model
				// mirror on z as every other position in this file
				LT_MEM_TRACK_ALLOC(tr.pMDPos = new float[(size_t)nKF * nMD * 3], LT_MEM_TYPE_MODEL);
				if (!tr.pMDPos)
				{
					delete[] pRaw;
					return false;
				}
				tr.vMDXlate[0] = vXlate.x;
				tr.vMDXlate[1] = vXlate.y;
				tr.vMDXlate[2] = fMirrorZ2 * vXlate.z;

				for (uint32 k = 0; k < nKF; k++)
				{
					const uint8 *pF = pRaw + (size_t)k * nMD * 3;
					float *pOut = tr.pMDPos + (size_t)k * nMD * 3;
					for (uint32 v = 0; v < nMD; v++)
					{
						pOut[v * 3 + 0] = (float)pF[v * 3 + 0] * vScale.x + vXlate.x;
						pOut[v * 3 + 1] = (float)pF[v * 3 + 1] * vScale.y + vXlate.y;
						pOut[v * 3 + 2] = fMirrorZ2 *
						                  ((float)pF[v * 3 + 2] * vScale.z + vXlate.z);
					}
				}

				// Frame 0 of the first animation still goes into the base vertices as the rest pose
				if (a == 0 && m.pVerts)
				{
					for (uint32 v = 0; v < nMD; v++)
					{
						uint32 iVert = m.pNodes[n].pMDVerts[v];
						if (iVert >= m.nVerts)
							continue;
						ABCVert &vt = m.pVerts[iVert];
						vt.x = tr.pMDPos[v * 3 + 0];
						vt.y = tr.pMDPos[v * 3 + 1];
						vt.z = tr.pMDPos[v * 3 + 2];
					}
				}

				delete[] pRaw;
			}
		}

		if (r.Bad())
			return false;
	}

	return true;
}


static void abc_ParseAnimDims(const uint8 *pData, uint32 len, ABCModel &m)
{
	uint32 off = abc_FindSection(pData, len, "AnimDims");
	if (off == 0xFFFFFFFF)
		return;

	CABCReader r(pData, len);
	r.SeekTo(off);

	for (uint32 a = 0; a < m.nAnims; a++)
	{
		LTVector v;
		v.x = r.F32();
		v.y = r.F32();
		v.z = r.F32();

		// A short or corrupt section leaves every remaining animation on the fallback
		if (r.Bad())
			return;

		m.pAnims[a].vDims = v;
	}
}


// LTB image construction

// Composes a node's global transform from its parent's and its own first keyframe of the first animation, 
// which is where ABC keeps the bind pose.
static void abc_ComposeGlobal(const LTMatrix &mParent, const LTVector &vPos, const float *pQuat, LTMatrix &mOut)
{
	float x = pQuat[0], y = pQuat[1], z = pQuat[2], w = pQuat[3];

	float len = (float)sqrt(x * x + y * y + z * z + w * w);
	if (len > 0.0001f)
	{
		x /= len; y /= len; z /= len; w /= len;
	}
	else
	{
		x = y = z = 0.0f; w = 1.0f;
	}

	LTMatrix mLocal;
	mLocal.Identity();

	mLocal.m[0][0] = 1.0f - 2.0f * (y * y + z * z);
	mLocal.m[0][1] =        2.0f * (x * y - z * w);
	mLocal.m[0][2] =        2.0f * (x * z + y * w);
	mLocal.m[1][0] =        2.0f * (x * y + z * w);
	mLocal.m[1][1] = 1.0f - 2.0f * (x * x + z * z);
	mLocal.m[1][2] =        2.0f * (y * z - x * w);
	mLocal.m[2][0] =        2.0f * (x * z - y * w);
	mLocal.m[2][1] =        2.0f * (y * z + x * w);
	mLocal.m[2][2] = 1.0f - 2.0f * (x * x + y * y);

	mLocal.m[0][3] = vPos.x;
	mLocal.m[1][3] = vPos.y;
	mLocal.m[2][3] = vPos.z;

	mOut = mParent * mLocal;
}


// Composes every node's bind-pose global transform from animation 0's first keyframe (depth first).
// The same walk abc_WriteNode does
static void abc_ComposeBindGlobals_R(ABCModel &m, uint32 &iNode, const LTMatrix &mParent)
{
	if (iNode >= m.nNodes)
		return;

	const ABCNode &n = m.pNodes[iNode];
	uint32 self = iNode;
	iNode++;

	LTMatrix mGlobal;
	if (m.nAnims > 0 && m.pAnims[0].pTracks)
	{
		const ABCNodeTrack &tr = m.pAnims[0].pTracks[self];
		abc_ComposeGlobal(mParent, tr.pPos[0], tr.pQuat, mGlobal);
	}
	else
	{
		mGlobal = mParent;
	}

	m.pBindGlobals[self] = mGlobal;

	for (uint32 c = 0; c < n.nChildren; c++)
		abc_ComposeBindGlobals_R(m, iNode, mGlobal);
}


static bool abc_ComputeBindGlobals(ABCModel &m)
{
	if (m.nNodes == 0)
		return false;

	LT_MEM_TRACK_ALLOC(m.pBindGlobals = new LTMatrix[m.nNodes], LT_MEM_TYPE_MODEL);
	if (!m.pBindGlobals)
		return false;

	LTMatrix mIdent;
	mIdent.Identity();

	uint32 iNode = 0;
	abc_ComposeBindGlobals_R(m, iNode, mIdent);
	return iNode == m.nNodes;
}


// Writes one node and its children matching ModelNode::Load (depth first).
static void abc_WriteNode(CLTBWriter &w, const ABCModel &m, uint32 &iNode)
{
	if (iNode >= m.nNodes)
		return;

	const ABCNode &n = m.pNodes[iNode];
	uint32 self = iNode;
	iNode++;

	const LTMatrix &mGlobal = m.pBindGlobals[self];

	w.Str(n.szName);
	w.U16((uint16)self);

	// Not n.nFlags 
	// ABC's flag byte is 2 on most nodes, and Jupiter's only node flag is MNODE_ROTATIONONLY, 
	// so passing it through freezes the skeleton
	w.U8(0);

	for (uint32 i = 0; i < 4; i++)
		for (uint32 j = 0; j < 4; j++)
			w.F32(mGlobal.m[i][j]);

	w.U32(n.nChildren);

	for (uint32 c = 0; c < n.nChildren; c++)
		abc_WriteNode(w, m, iNode);
}

static void abc_NodeLocalAtFrame(const ABCAnim &an, uint32 iNode, uint32 k,
                                 LTMatrix &mOut)
{
	const ABCNodeTrack &tr = an.pTracks[iNode];
	const float *q = tr.pQuat + k * 4;

	const float s  = 2.0f / (q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
	const float xs = q[0]*s, ys = q[1]*s, zs = q[2]*s;
	const float wx = q[3]*xs, wy = q[3]*ys, wz = q[3]*zs;
	const float xx = q[0]*xs, xy = q[0]*ys, xz = q[0]*zs;
	const float yy = q[1]*ys, yz = q[1]*zs;
	const float zz = q[2]*zs;

	mOut.Identity();
	mOut.m[0][0] = 1.0f - (yy + zz);  mOut.m[0][1] = xy - wz;           mOut.m[0][2] = xz + wy;
	mOut.m[1][0] = xy + wz;           mOut.m[1][1] = 1.0f - (xx + zz);  mOut.m[1][2] = yz - wx;
	mOut.m[2][0] = xz - wy;           mOut.m[2][1] = yz + wx;           mOut.m[2][2] = 1.0f - (xx + yy);

	mOut.SetTranslation(tr.pPos[k].x, tr.pPos[k].y, tr.pPos[k].z);
}

// Inverse of a rotation-and-translation matrix.  
// Written out so the test harness links without LTMatrix
static void abc_RigidInverse(const LTMatrix &mIn, LTMatrix &mOut)
{
	mOut.Identity();
	for (uint32 r = 0; r < 3; r++)
		for (uint32 c = 0; c < 3; c++)
			mOut.m[r][c] = mIn.m[c][r];

	const float tx = mIn.m[0][3], ty = mIn.m[1][3], tz = mIn.m[2][3];
	mOut.m[0][3] = -(mOut.m[0][0] * tx + mOut.m[0][1] * ty + mOut.m[0][2] * tz);
	mOut.m[1][3] = -(mOut.m[1][0] * tx + mOut.m[1][1] * ty + mOut.m[1][2] * tz);
	mOut.m[2][3] = -(mOut.m[2][0] * tx + mOut.m[2][1] * ty + mOut.m[2][2] * tz);
}

// bake(parent) * local(n) as the track's own position and quaternion, for a skeletal node under a
// vertex-animated one. A bake with no rotation keeps the quaternion bit for bit and only moves the
// position. The matrix to quaternion step is quat_ConvertFromMatrix written out, so the test harness
// links without it
static void abc_FoldTrack(const LTMatrix &B, const LTVector &vPos, const float *q,
                          float *pOut, float *qOut)
{
	const bool bNoRot = B.m[0][0] == 1.0f && B.m[1][1] == 1.0f && B.m[2][2] == 1.0f &&
	                    B.m[0][1] == 0.0f && B.m[0][2] == 0.0f && B.m[1][0] == 0.0f &&
	                    B.m[1][2] == 0.0f && B.m[2][0] == 0.0f && B.m[2][1] == 0.0f;
	if (bNoRot)
	{
		pOut[0] = vPos.x + B.m[0][3];
		pOut[1] = vPos.y + B.m[1][3];
		pOut[2] = vPos.z + B.m[2][3];
		for (int i = 0; i < 4; i++)
			qOut[i] = q[i];
		return;
	}

	const float s  = 2.0f / (q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
	const float xs = q[0]*s, ys = q[1]*s, zs = q[2]*s;
	const float wx = q[3]*xs, wy = q[3]*ys, wz = q[3]*zs;
	const float xx = q[0]*xs, xy = q[0]*ys, xz = q[0]*zs;
	const float yy = q[1]*ys, yz = q[1]*zs;
	const float zz = q[2]*zs;
	LTMatrix L;
	L.Identity();
	L.m[0][0] = 1.0f - (yy + zz);  L.m[0][1] = xy - wz;           L.m[0][2] = xz + wy;
	L.m[1][0] = xy + wz;           L.m[1][1] = 1.0f - (xx + zz);  L.m[1][2] = yz - wx;
	L.m[2][0] = xz - wy;           L.m[2][1] = yz + wx;           L.m[2][2] = 1.0f - (xx + yy);
	L.SetTranslation(vPos.x, vPos.y, vPos.z);
	const LTMatrix M = B * L;
	pOut[0] = M.m[0][3];
	pOut[1] = M.m[1][3];
	pOut[2] = M.m[2][3];

	static const int NEXT[3] = { 1, 2, 0 };
	const float diag = M.m[0][0] + M.m[1][1] + M.m[2][2];
	if (diag < -0.999f)
	{
		int i = 0;
		if (M.m[1][1] > M.m[0][0])
			i = 1;
		if (M.m[2][2] > M.m[i][i])
			i = 2;
		const int j = NEXT[i], k = NEXT[j];
		float r = sqrtf(M.m[i][i] - (M.m[j][j] + M.m[k][k]) + 1.0f);
		qOut[i] = r * 0.5f;
		r = 0.5f / r;
		qOut[3] = (M.m[k][j] - M.m[j][k]) * r;
		qOut[j] = (M.m[j][i] + M.m[i][j]) * r;
		qOut[k] = (M.m[k][i] + M.m[i][k]) * r;
		return;
	}
	float r = sqrtf(diag + 1.0f);
	qOut[3] = r * 0.5f;
	r = 0.5f / r;
	qOut[0] = (M.m[2][1] - M.m[1][2]) * r;
	qOut[1] = (M.m[0][2] - M.m[2][0]) * r;
	qOut[2] = (M.m[1][0] - M.m[0][1]) * r;
}

static void abc_ComposeVABake_R(const ABCModel &m, const ABCAnim &an, uint32 k,
                                const uint8 *pIsVA, uint32 &iNode,
                                const LTMatrix &mBakeParent, bool bParentIdentity,
                                LTMatrix *pOut, uint8 *pFolded)
{
	if (iNode >= m.nNodes)
		return;

	const ABCNode &n = m.pNodes[iNode];
	const uint32 self = iNode;
	iNode++;

	LTMatrix mLocal;
	abc_NodeLocalAtFrame(an, self, k, mLocal);

	LTMatrix mBake;
	bool bIdentity;

	if (pIsVA[self])
	{
		mBake = bParentIdentity ? mLocal : (mBakeParent * mLocal);
		bIdentity = false;
		pOut[self] = mBake;
	}
	else if (bParentIdentity)
	{
		mBake.Identity();
		bIdentity = true;
	}
	else
	{
		// A skeletal node under a vertex-animated one. LT1 recurses into a vertex-animated node's
		// children with that node's own global, keyframed local included, and Jupiter's NULL channels
		// make the node identity instead. This node's track takes the parent's bake, which makes its
		// runtime global its true one, so nothing below it needs a bake of its own
		pOut[self] = mBakeParent;
		pFolded[self] = 1;
		mBake.Identity();
		bIdentity = true;
	}

	for (uint32 c = 0; c < n.nChildren; c++)
		abc_ComposeVABake_R(m, an, k, pIsVA, iNode, mBake, bIdentity, pOut, pFolded);
}

// Fills pOut[node * nKeyFrames + key] for every vertex-animated node, and for every skeletal node
// whose track must take its parent's bake (pFolded[node])
static bool abc_ComposeVABake(const ABCModel &m, const ABCAnim &an,
                              const uint8 *pIsVA, LTMatrix *pOut, uint8 *pFolded)
{
	LTMatrix mIdent;
	mIdent.Identity();

	for (uint32 k = 0; k < an.nKeyFrames; k++)
	{
		LTMatrix frame[ABC_MAX_NODES];
		for (uint32 i = 0; i < m.nNodes; i++)
			frame[i].Identity();

		uint32 iNode = 0;
		abc_ComposeVABake_R(m, an, k, pIsVA, iNode, mIdent, true, frame, pFolded);
		if (iNode != m.nNodes)
			return false;

		for (uint32 n = 0; n < m.nNodes; n++)
			pOut[(size_t)n * an.nKeyFrames + k] = frame[n];
	}
	return true;
}

static uint32 abc_FindVertexAnimNodes(const ABCModel &m, uint8 *pIsVA)
{
	memset(pIsVA, 0, ABC_MAX_NODES);
	uint32 nFound = 0;

	for (uint32 n = 0; n < m.nNodes; n++)
	{
		if (!m.pNodes[n].nMDVerts || !m.pNodes[n].pMDVerts)
			continue;

		for (uint32 t = 0; t < m.nTris; t++)
		{
			const ABCTri &tri = m.pTris[t];
			if (tri.idx[0] >= m.nVerts || tri.idx[1] >= m.nVerts || tri.idx[2] >= m.nVerts)
				continue;
			const uint8 a = m.pVerts[tri.idx[0]].iNode;
			if (a != n)
				continue;
			if (m.pVerts[tri.idx[1]].iNode != a || m.pVerts[tri.idx[2]].iNode != a)
				continue;

			// Every corner must be in the node's MD list, 
			// or the animation would never write to the vertex the mesh draws.
			bool bAllMapped = true;
			for (uint32 c = 0; c < 3 && bAllMapped; c++)
			{
				bool bFound = false;
				for (uint32 v = 0; v < m.pNodes[n].nMDVerts && !bFound; v++)
					bFound = (m.pNodes[n].pMDVerts[v] == tri.idx[c]);
				bAllMapped = bFound;
			}
			if (bAllMapped)
			{
				pIsVA[n] = 1;
				nFound++;
				break;
			}
		}
	}
	return nFound;
}

// Does this triangle belong to any vertex-animated node?
// Callers pass the set abc_FindVertexAnimNodes filled
static bool abc_TriIsVertexAnim(const ABCModel &m, const ABCTri &tri, const uint8 *pIsVA)
{
	return pIsVA[m.pVerts[tri.idx[0]].iNode] != 0;
}

// LT1's model warble ripples along LT1's vertex order: vertex n, counted from VertexStartNum[lod], takes
// table entry (Offset + n) & 31. ABC keeps UVs per triangle corner, so one LT1 vertex becomes several here,
// and each render object ends with a block giving every emitted vertex its n & 31 and the points it scales
// about. CLT1WarbleData::LoadOptional reads it. It sits inside iObjSize, so a loader that doesn't look for it skips it
#define ABC_LT1WARBLE_MAGIC 0x5731544Cu     // "LT1W"

static uint8 abc_LT1WarblePhase(const ABCModel &m, uint32 iVert)
{
	return (uint8)((iVert - m.iVertStart0) & 31);
}

// Emits the vertex-animated render object as a CD3DVAMesh.
// The first nMD vertices must be the node's MD vertices in pMDVerts order, 
// since UpdateVA writes getValue(i) into vertex i. 
// A vertex whose corners carry different UVs becomes a duplicate with a DupMap entry
static bool abc_WriteVertexAnimObject(CLTBWriter &w, const ABCModel &m,
                                      uint32 iMDNode,
                                      uint32 &nUsedNodesOut, uint8 *pUsedNodes)
{
	const uint32 nMD = m.pNodes[iMDNode].nMDVerts;
	const uint16 *pMD = m.pNodes[iMDNode].pMDVerts;
	if (!nMD || !pMD)
		return false;

	// Model vertex index -> its slot in the undup run, so a triangle corner can find the base vertex it should share or duplicate.
	uint32 slotOf[ABC_MAX_VERTS];
	for (uint32 i = 0; i < m.nVerts && i < ABC_MAX_VERTS; i++)
		slotOf[i] = 0xFFFFFFFFu;
	for (uint32 v = 0; v < nMD; v++)
	{
		if (pMD[v] < m.nVerts)
			slotOf[pMD[v]] = v;
	}

	uint32 nTris = 0;
	for (uint32 t = 0; t < m.nTris; t++)
	{
		if (m.pVerts[m.pTris[t].idx[0]].iNode == iMDNode)
			nTris++;
	}
	if (nTris == 0)
		return false;

	const uint32 nMaxVerts = nMD + nTris * 3;
	if (nMaxVerts > ABC_MAX_VERTS)
		return false;

	float  *pOutVerts = LTNULL;
	uint16 *pOutIdx   = LTNULL;
	uint16 *pDupSrc   = LTNULL;
	uint16 *pDupDst   = LTNULL;
	LT_MEM_TRACK_ALLOC(pOutVerts = new float[(size_t)nMaxVerts * 8], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pOutIdx   = new uint16[(size_t)nTris * 3], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pDupSrc   = new uint16[(size_t)nTris * 3], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pDupDst   = new uint16[(size_t)nTris * 3], LT_MEM_TYPE_MODEL);
	if (!pOutVerts || !pOutIdx || !pDupSrc || !pDupDst)
	{
		delete[] pOutVerts; delete[] pOutIdx;
		delete[] pDupSrc;   delete[] pDupDst;
		return false;
	}

	// The undup run, in pMDVerts order. UVs are filled in as corners claim them. 
	// A slot with no corner yet takes the first one it sees.
	bool bHasUV[ABC_MAX_VERTS];
	for (uint32 v = 0; v < nMD; v++)
	{
		const ABCVert &vt = m.pVerts[pMD[v]];
		float *pv = pOutVerts + (size_t)v * 8;
		pv[0] = vt.x;  pv[1] = vt.y;  pv[2] = vt.z;
		pv[3] = vt.nx; pv[4] = vt.ny; pv[5] = vt.nz;
		pv[6] = 0.0f;  pv[7] = 0.0f;
		bHasUV[v] = false;
	}

	uint32 vOut = nMD, iOut = 0, nDup = 0;

	for (uint32 t = 0; t < m.nTris; t++)
	{
		const ABCTri &tri = m.pTris[t];
		if (m.pVerts[tri.idx[0]].iNode != iMDNode)
			continue;

		for (uint32 c = 0; c < 3; c++)
		{
			const uint32 iVert = tri.idx[c];
			const uint32 slot = (iVert < m.nVerts) ? slotOf[iVert] : 0xFFFFFFFFu;
			if (slot == 0xFFFFFFFFu)
			{
				// A corner on a deformation triangle whose vertex is not in the node's MD list.
				// Refuse, since the animation would never write to that vertex.
				delete[] pOutVerts; delete[] pOutIdx;
				delete[] pDupSrc;   delete[] pDupDst;
				return false;
			}

			float *pBase = pOutVerts + (size_t)slot * 8;
			if (!bHasUV[slot])
			{
				pBase[6] = tri.u[c];
				pBase[7] = tri.v[c];
				bHasUV[slot] = true;
				pOutIdx[iOut++] = (uint16)slot;
			}
			else if (pBase[6] == tri.u[c] && pBase[7] == tri.v[c])
			{
				pOutIdx[iOut++] = (uint16)slot;
			}
			else
			{
				const ABCVert &vt = m.pVerts[iVert];
				float *pv = pOutVerts + (size_t)vOut * 8;
				pv[0] = vt.x;  pv[1] = vt.y;  pv[2] = vt.z;
				pv[3] = vt.nx; pv[4] = vt.ny; pv[5] = vt.nz;
				pv[6] = tri.u[c]; pv[7] = tri.v[c];

				pDupSrc[nDup] = (uint16)slot;
				pDupDst[nDup] = (uint16)vOut;
				nDup++;

				pOutIdx[iOut++] = (uint16)vOut;
				vOut++;
			}
		}
	}

	// One line per vertex-animated piece (capped).
	// A model contributes one per deformation node.
	{
		static uint32 s_nVAPieces = 0;
		if (s_nVAPieces < 120)
		{
			++s_nVAPieces;
			dsi_ConsolePrint("VAMESH: node %u '%s', %u verts (%u undup), %u tris, %u dups",
				iMDNode, m.pNodes[iMDNode].szName, vOut, nMD, nTris, nDup);
		}
	}

	w.U32(ABC_RO_VAMESH);

	uint32 sizeOffset = w.Size();
	w.U32(0);								// iObjSize, patched below
	uint32 payloadStart = w.Size();

	w.U32(vOut);							// m_iVertCount
	w.U32(nMD);								// m_iUnDupVertCount
	w.U32(nTris);							// m_iPolyCount
	w.U32(1);								// m_iMaxBonesPerTri
	w.U32(1);								// m_iMaxBonesPerVert
	w.U32(ABC_STREAM_FLAGS);
	w.U32(0); w.U32(0); w.U32(0);
	w.U32(iMDNode);							// m_iAnimNodeIdx
	w.U32(iMDNode);							// m_iBoneEffector

	w.Write(pOutVerts, (size_t)vOut * ABC_VERTEX_SIZE);
	w.Write(pOutIdx, (size_t)nTris * 3 * sizeof(uint16));

	w.U32(nDup);							// m_iDupMapListCount
	for (uint32 i = 0; i < nDup; i++)
	{
		w.U16(pDupSrc[i]);
		w.U16(pDupDst[i]);
	}

	// LT1's model warble: the undup vertices are the node's MD list, and each scales about its animation's
	// translate. A duplicate needs no entry, as it copies its source after the warble
	{
		w.U32(ABC_LT1WARBLE_MAGIC);
		w.U32(nMD);
		for (uint32 v = 0; v < nMD; v++)
			w.U8(abc_LT1WarblePhase(m, pMD[v]));
		w.U32(m.nAnims);
		for (uint32 a = 0; a < m.nAnims; a++)
		{
			const ABCNodeTrack *pTr = m.pAnims[a].pTracks ? &m.pAnims[a].pTracks[iMDNode] : LTNULL;
			const bool bHas = pTr && pTr->pMDPos;
			w.F32(bHas ? pTr->vMDXlate[0] : 0.0f);
			w.F32(bHas ? pTr->vMDXlate[1] : 0.0f);
			w.F32(bHas ? pTr->vMDXlate[2] : 0.0f);
		}
	}

	w.PatchU32(sizeOffset, w.Size() - payloadStart);

	delete[] pOutVerts; delete[] pOutIdx;
	delete[] pDupSrc;   delete[] pDupDst;

	nUsedNodesOut = 1;
	pUsedNodes[0] = (uint8)iMDNode;
	return true;
}

// Emits the D3D render object for the single piece.

// Triangles are grouped by node - one bone set per node - and vertices are re-emitted 
// in bone-set order so each set is contiguous
static bool abc_WriteRenderObject(CLTBWriter &w, const ABCModel &m, const uint8 *pIsVA,
                                  uint32 &nUsedNodesOut, uint8 *pUsedNodes)
{
	// Which nodes actually carry triangles, and how many each has
	uint32 triCount[ABC_MAX_NODES];
	memset(triCount, 0, sizeof(triCount));

	for (uint32 t = 0; t < m.nTris; t++)
	{
		const ABCTri &tri = m.pTris[t];
		if (tri.idx[0] >= m.nVerts || tri.idx[1] >= m.nVerts || tri.idx[2] >= m.nVerts)
			return false;

		// Deformation triangles belong to the vertex-animated piece
		if (abc_TriIsVertexAnim(m, tri, pIsVA))
			continue;

		uint8 a = m.pVerts[tri.idx[0]].iNode;
		uint8 b = m.pVerts[tri.idx[1]].iNode;
		uint8 c = m.pVerts[tri.idx[2]].iNode;

		// Every corner of a triangle has to sit on one node
		if (a != b || b != c)
			return false;
		if (a >= m.nNodes)
			return false;

		triCount[a]++;
	}

	uint32 nBoneSets = 0;
	for (uint32 n = 0; n < m.nNodes; n++)
	{
		if (triCount[n])
			nBoneSets++;
	}
	if (nBoneSets == 0)
		return false;

	bool bRigid = (nBoneSets == 1);

	// Build the re-ordered vertex and index arrays, one bone set at a time.
	uint32 nOutVerts = m.nTris * 3;
	if (nOutVerts > ABC_MAX_VERTS)
		return false;

	float  *pOutVerts = LTNULL;
	uint16 *pOutIdx = LTNULL;
	uint8  *pOutPhase = LTNULL;
	LT_MEM_TRACK_ALLOC(pOutVerts = new float[nOutVerts * 8], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pOutIdx = new uint16[m.nTris * 3], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pOutPhase = new uint8[nOutVerts], LT_MEM_TYPE_MODEL);
	if (!pOutVerts || !pOutIdx || !pOutPhase)
	{
		delete[] pOutVerts;
		delete[] pOutIdx;
		delete[] pOutPhase;
		return false;
	}

	struct SetInfo { uint16 iFirstVert, nVerts; uint8 iBone; uint32 iIndexInto; };
	SetInfo sets[ABC_MAX_NODES];
	uint32 nSets = 0;

	uint32 vOut = 0, iOut = 0;

	for (uint32 n = 0; n < m.nNodes; n++)
	{
		if (!triCount[n])
			continue;

		SetInfo &s = sets[nSets++];
		s.iFirstVert = (uint16)vOut;
		s.iBone = (uint8)n;

		for (uint32 t = 0; t < m.nTris; t++)
		{
			const ABCTri &tri = m.pTris[t];
			if (m.pVerts[tri.idx[0]].iNode != n)
				continue;

			for (uint32 c = 0; c < 3; c++)
			{
				const ABCVert &v = m.pVerts[tri.idx[c]];
				float *p = pOutVerts + vOut * 8;

				// ABC stores each vertex in its node's space.
				// Jupiter wants model space, since the renderer applies AnimGlobal * inverse(BindGlobal) per bone
				const LTMatrix &mBind = m.pBindGlobals[n];

				LTVector vLocal(v.x, v.y, v.z);
				LTVector vModel;
				MatVMul(&vModel, &mBind, &vLocal);

				// Normals rotate but do not translate.
				LTVector vLocalNormal(v.nx, v.ny, v.nz);
				LTVector vNormal;
				MatVMul_3x3(&vNormal, &mBind, &vLocalNormal);
				float fLen = (float)sqrt(vNormal.x * vNormal.x +
				                         vNormal.y * vNormal.y +
				                         vNormal.z * vNormal.z);
				if (fLen > 0.0001f)
				{
					vNormal.x /= fLen; vNormal.y /= fLen; vNormal.z /= fLen;
				}
				else
				{
					vNormal.x = 0.0f; vNormal.y = 1.0f; vNormal.z = 0.0f;
				}

				p[0] = vModel.x;  p[1] = vModel.y;  p[2] = vModel.z;
				p[3] = vNormal.x; p[4] = vNormal.y; p[5] = vNormal.z;
				p[6] = tri.u[c];
				p[7] = tri.v[c];

				// The LT1 vertex this corner came from, for the model warble
				pOutPhase[vOut] = abc_LT1WarblePhase(m, tri.idx[c]);

				pOutIdx[iOut++] = (uint16)vOut;
				vOut++;
			}
		}

		s.nVerts = (uint16)(vOut - s.iFirstVert);

		// iIndexIntoIndexBuff is the offset one past this set's triangles
		// Render draws (thisSet.iIndexIntoIndexBuff - previousValue) / 3 of them
		s.iIndexInto = iOut;
	}

	nUsedNodesOut = 0;
	for (uint32 i = 0; i < nSets && nUsedNodesOut < 255; i++)
		pUsedNodes[nUsedNodesOut++] = sets[i].iBone;

	w.U32(bRigid ? ABC_RO_RIGIDMESH : ABC_RO_SKELMESH);

	uint32 sizeOffset = w.Size();
	w.U32(0);								// iObjSize, patched below
	uint32 payloadStart = w.Size();

	w.U32(vOut);							// m_iVertCount
	// The emitted triangle count; deformation triangles belong to the vertex-animated piece
	const uint32 nOutTris = iOut / 3;
	w.U32(nOutTris);						// m_iPolyCount
	w.U32(1);								// iMaxBonesPerTri
	w.U32(1);								// iMaxBonesPerVert

	if (bRigid)
	{
		w.U32(ABC_STREAM_FLAGS);
		w.U32(0); w.U32(0); w.U32(0);
		w.U32(sets[0].iBone);				// m_iBoneEffector
	}
	else
	{
		w.U8(0);							// m_bReIndexedBones (bool)
		w.U32(ABC_STREAM_FLAGS);
		w.U32(0); w.U32(0); w.U32(0);
		w.U8(0);							// bUseMatrixPalettes (bool)
	}

	w.Write(pOutVerts, vOut * ABC_VERTEX_SIZE);
	w.Write(pOutIdx, nOutTris * 3 * sizeof(uint16));

	if (!bRigid)
	{
		w.U32(nSets);
		for (uint32 i = 0; i < nSets; i++)
		{
			w.U16(sets[i].iFirstVert);
			w.U16(sets[i].nVerts);
			w.U8(sets[i].iBone);
			w.U8(0xFF); w.U8(0xFF); w.U8(0xFF);
			w.U32(sets[i].iIndexInto);
		}
	}

	// LT1's model warble: each vertex's phase, then the point each bone set scales about,
	// its node's bind origin, where LT1's node space scale is centered after the bind transform
	w.U32(ABC_LT1WARBLE_MAGIC);
	w.U32(vOut);
	w.Write(pOutPhase, vOut);
	w.U32(nSets);
	for (uint32 i = 0; i < nSets; i++)
	{
		LTVector vZero(0.0f, 0.0f, 0.0f), vOrigin;
		MatVMul(&vOrigin, &m.pBindGlobals[sets[i].iBone], &vZero);
		w.F32(vOrigin.x); w.F32(vOrigin.y); w.F32(vOrigin.z);
	}

	w.PatchU32(sizeOffset, w.Size() - payloadStart);

	delete[] pOutVerts;
	delete[] pOutIdx;
	delete[] pOutPhase;

	return !w.Bad();
}


static bool abc_WriteLTB(const ABCModel &m, CLTBWriter &w)
{
	// LTB_Header
	// Written as the engine reads it (a raw sizeof Read)
	LTB_Header hdr;
	memset(&hdr, 0, sizeof(hdr));
	hdr.m_iFileType = LTB_D3D_MODEL_FILE;
	hdr.m_iVersion = CD3D_LTB_LOAD_VERSION;
	w.Write(&hdr, sizeof(hdr));

	w.U32(MODEL_FILE_VERSION);

	// Which nodes are vertex-animated, 
	// resolved once and shared so the header and the writer agree
	uint8 isVANode[ABC_MAX_NODES];
	const uint32 nVAPieces = abc_FindVertexAnimNodes(m, isVANode);

	// ModelAllocations
	uint32 nTotalKeyFrames = 0;
	uint32 nAnimData = 0;
	for (uint32 a = 0; a < m.nAnims; a++)
	{
		nTotalKeyFrames += m.pAnims[a].nKeyFrames;
		nAnimData += m.nNodes * m.pAnims[a].nKeyFrames *
		             (uint32)(sizeof(LTVector) + sizeof(LTRotation));
	}

	uint32 nVertAnimData = 0;
	for (uint32 a = 0; a < m.nAnims; a++)
	{
		for (uint32 n = 0; n < m.nNodes; n++)
		{
			if (isVANode[n] &&
			    m.pNodes[n].nMDVerts && m.pAnims[a].pTracks[n].pMDPos)
				nVertAnimData += m.pAnims[a].nKeyFrames * m.pNodes[n].nMDVerts * 3 * (uint32)sizeof(float);
		}
	}

	uint32 nStrings = 2 + m.nNodes + m.nAnims + nTotalKeyFrames + 4;
	uint32 nStringLen = 64 * nStrings;

	w.U32(nTotalKeyFrames);			// m_nKeyFrames
	w.U32(m.nAnims);				// m_nParentAnims
	w.U32(m.nNodes);				// m_nNodes
	{
		// Must agree with the piece emission below, 
		// including the entirely-vertex-animated case.
		bool bSkel = false;
		for (uint32 t = 0; t < m.nTris && !bSkel; t++)
		{
			if (m.pTris[t].idx[0] < m.nVerts &&
			    !abc_TriIsVertexAnim(m, m.pTris[t], isVANode))
				bSkel = true;
		}
		w.U32((bSkel ? 1u : 0u) + nVAPieces);		// m_nPieces
	}
	w.U32(1); 					// m_nChildModels
	w.U32(m.nTris); 			// m_nTris
	w.U32(m.nVerts);			// m_nVerts
	w.U32(m.nVerts);			// m_nVertexWeights
	w.U32(1);					// m_nLODs
	w.U32(0);					// m_nSockets
	w.U32(0);					// m_nWeightSets
	w.U32(nStrings); 			// m_nStrings
	w.U32(nStringLen);			// m_StringLengths
	w.U32(nVertAnimData);		// m_VertAnimDataSize
	w.U32(nAnimData);			// m_nAnimData

	w.Str(m.szCommandString);

	// Visible radius: the furthest corner of the model's own bounds.
	float r = 0.0f;
	const float ext[6] =
	{
		m.vBoundsMin.x, m.vBoundsMin.y, m.vBoundsMin.z,
		m.vBoundsMax.x, m.vBoundsMax.y, m.vBoundsMax.z
	};
	for (uint32 i = 0; i < 3; i++)
	{
		float lo = (float)fabs(ext[i]), hi = (float)fabs(ext[i + 3]);
		float mx = (lo > hi) ? lo : hi;
		r += mx * mx;
	}
	w.F32((float)sqrt(r));

	w.U32(0);									// Num OBBs

	// Pieces:
	// One piece for the skeletal geometry and one per deformation node.
	// A piece carries one render object, and CD3DVAMesh::Load reads a single anim node index

	// A model can be entirely vertex-animated.
	// An empty skeletal piece gives LT_INVALIDFILE, 
	// so the skeletal piece is emitted only when it has geometry.
	bool bHasSkeletal = false;
	for (uint32 t = 0; t < m.nTris && !bHasSkeletal; t++)
	{
		const ABCTri &tri = m.pTris[t];
		if (tri.idx[0] < m.nVerts && !abc_TriIsVertexAnim(m, tri, isVANode))
			bHasSkeletal = true;
	}

	w.U32((bHasSkeletal ? 1u : 0u) + nVAPieces);

	if (bHasSkeletal)
	{
	w.Str("Piece");
	w.U32(1);									// LOD count
	w.F32(0.0f);								// LOD distance
	w.U32(0);									// unused min LOD offset
	w.U32(0);									// unused max LOD offset

	w.U32(1);									// m_nNumTextures
	w.I32(0); w.I32(0); w.I32(0); w.I32(0);		// m_iTextures[MAX_PIECE_TEXTURES]
	w.I32(0);									// m_iRenderStyle
	w.U8(0);									// m_nRenderPriority (uint8)

	uint32 nUsedNodes = 0;
	uint8 usedNodes[256];
	if (!abc_WriteRenderObject(w, m, isVANode, nUsedNodes, usedNodes))
		return false;

	w.U8((uint8)nUsedNodes);
	for (uint32 i = 0; i < nUsedNodes; i++)
		w.U8(usedNodes[i]);
	}

	for (uint32 iMDNode = 0; iMDNode < m.nNodes; iMDNode++)
	{
		if (!isVANode[iMDNode])
			continue;

		w.Str("VertexAnim");
		w.U32(1); 						// LOD count
		w.F32(0.0f);					// LOD distance
		w.U32(0);
		w.U32(0);

		w.U32(1);						// m_nNumTextures
		w.I32(0); w.I32(0); w.I32(0); w.I32(0);
		w.I32(0);						// m_iRenderStyle
		w.U8(0);						// m_nRenderPriority

		uint32 nVANodes = 0;
		uint8 vaNodes[256];
		if (!abc_WriteVertexAnimObject(w, m, iMDNode, nVANodes, vaNodes))
			return false;

		w.U8((uint8)nVANodes);
		for (uint32 i = 0; i < nVANodes; i++)
			w.U8(vaNodes[i]);
	}

	// Nodes
	uint32 iNode = 0;
	abc_WriteNode(w, m, iNode);
	if (iNode != m.nNodes)
		return false;

	// Weight sets
	w.U32(0);

	// Child models
	w.U32(1); // Just SELF

	// animations

	w.U32(m.nAnims);
	for (uint32 a = 0; a < m.nAnims; a++)
	{
		const ABCAnim &an = m.pAnims[a];

		w.F32(an.vDims.x); w.F32(an.vDims.y); w.F32(an.vDims.z);

		w.Str(an.szName);
		w.U32(0); // Compression type: none

		// m_InterpolationMS is the cross-fade time when switching to this animation, not its length
		w.U32(0);
		w.U32(an.nKeyFrames);

		for (uint32 k = 0; k < an.nKeyFrames; k++)
		{
			w.U32(an.pKeys[k].nTime);
			w.Str(an.pKeys[k].szString);
		}

		// The transform to bake into each vertex-animated node's positions, computed once per keyframe
		LTMatrix *pBake = NULL;
		uint8 folded[ABC_MAX_NODES];
		memset(folded, 0, sizeof(folded));
		if (nVAPieces > 0 && an.nKeyFrames > 0)
		{
			LT_MEM_TRACK_ALLOC(pBake = new LTMatrix[(size_t)m.nNodes * an.nKeyFrames],
			                   LT_MEM_TYPE_MODEL);
			if (!pBake || !abc_ComposeVABake(m, an, isVANode, pBake, folded))
			{
				delete[] pBake;
				return false;
			}
		}

		// Node tracks, depth first, which for ABC is storage order.
		for (uint32 n = 0; n < m.nNodes; n++)
		{
			const ABCNodeTrack &tr = an.pTracks[n];
			const uint32 nMD = m.pNodes[n].nMDVerts;

			// Only the nodes a vertex-animated piece was built from get a
			// vertex channel. The rest keep their pos/quat track
			if (isVANode[n] && nMD > 0 && tr.pMDPos && pBake)
			{
				// A vertex-animated node
				w.U8(1);

				for (uint32 k = 0; k < an.nKeyFrames; k++)
				{
					const LTMatrix &mBake = pBake[(size_t)n * an.nKeyFrames + k];

					w.U32(nMD);
					for (uint32 v = 0; v < nMD; v++)
					{
						const float *pv = tr.pMDPos + ((size_t)k * nMD + v) * 3;
						LTVector vIn(pv[0], pv[1], pv[2]), vOutP;
						mBake.Apply(vIn, vOutP);
						w.F32(vOutP.x); w.F32(vOutP.y); w.F32(vOutP.z);
					}
				}
			}
			else if (folded[n] && pBake)
			{
				// A skeletal node under a vertex-animated one: its track is the parent's bake times its own local, 
				// so the engine's chain gives it LT1's global. 
				// Exact at the keyframes - between them Jupiter interpolates the product where LT1 interpolated the factors
				w.U8(0);
				for (uint32 k = 0; k < an.nKeyFrames; k++)
				{
					float pk[3], qk[4];
					abc_FoldTrack(pBake[(size_t)n * an.nKeyFrames + k], tr.pPos[k], tr.pQuat + k * 4, pk, qk);
					w.F32(pk[0]); w.F32(pk[1]); w.F32(pk[2]);
				}
				for (uint32 k = 0; k < an.nKeyFrames; k++)
				{
					float pk[3], qk[4];
					abc_FoldTrack(pBake[(size_t)n * an.nKeyFrames + k], tr.pPos[k], tr.pQuat + k * 4, pk, qk);
					w.F32(qk[0]); w.F32(qk[1]); w.F32(qk[2]); w.F32(qk[3]);
				}
			}
			else
			{
				w.U8(0); // Not a vertex animation

				for (uint32 k = 0; k < an.nKeyFrames; k++)
				{
					w.F32(tr.pPos[k].x);
					w.F32(tr.pPos[k].y);
					w.F32(tr.pPos[k].z);
				}
				for (uint32 k = 0; k < an.nKeyFrames; k++)
				{
					w.F32(tr.pQuat[k * 4 + 0]);
					w.F32(tr.pQuat[k * 4 + 1]);
					w.F32(tr.pQuat[k * 4 + 2]);
					w.F32(tr.pQuat[k * 4 + 3]);
				}
			}
		}

		delete[] pBake;
	}

	// Sockets
	w.U32(0);

	// Animation bindings, one block per child model (Just SELF)
	w.U32(m.nAnims);
	for (uint32 a = 0; a < m.nAnims; a++)
	{
		const ABCAnim &an = m.pAnims[a];
		w.Str(an.szName);
		w.F32(an.vDims.x); w.F32(an.vDims.y); w.F32(an.vDims.z);
		w.F32(0.0f); w.F32(0.0f); w.F32(0.0f); // Translation
	}

	return !w.Bad();
}



// ABC v12, the LithTech 2.x model format (NOLF, AVP2)
//
// It shares v6's section chain and nothing else: a "Pieces" section instead of "Geometry",
// up to thirteen weighted nodes per vertex instead of one, and bind matrices stored in the file
// instead of derived from animation 0. So it has its own reader, and the v6 path is untouched.

// Jupiter's CD3DSkelMesh blends at most four bones per vertex (Load_MP asserts past that).
// LT2 had no such limit, so the truncation below is a port decision
#define ABC_V12_MAX_WEIGHTS   4

// The corpus has up to 13. A larger count is refused rather than clamped
#define ABC_V12_MAX_IN_FILE   64

namespace
{

struct ABCV12Weight
{
	uint32  iNode;
	float   vLoc[3];
	float   fBias;
};

struct ABCV12Vert
{
	float   vPos[3];        // Already model space, unlike v6's node-local positions
	float   vNormal[3];
	uint16  nLODBlendVert;

	uint8   nKept;                              // After truncation, 1..4
	uint8   aNode[ABC_V12_MAX_WEIGHTS];
	float   aBias[ABC_V12_MAX_WEIGHTS];         // Renormalized to sum 1
};

struct ABCV12Tri
{
	float   u[3], v[3];
	uint16  idx[3];
};

struct ABCV12LOD
{
	uint32      nVerts, nTris;
	ABCV12Vert *pVerts;
	ABCV12Tri  *pTris;
	uint16      nSkinPlus1; // 1 + this LOD's skin index, or 0 to use the piece's nMaterial. Only a compiled Die Hard piece sets it, and every LOD gets LOD 0's because retail draws them all with LOD 0's skin.
};

struct ABCV12Piece
{
	char        szName[64];
	uint16      nMaterial;
	ABCV12LOD  *pLODs;
	uint32      nLODs;
	uint32      nVertsAllLODs;   // Every LOD's vertices, which sizes a v13 morph track
	uint32      nVANodePlus1; // 1 + the node whose v13 morph track animates this piece when it is emitted as a vertex-animated mesh (abcv12_ResolveMorph), else 0
	bool        bHasMaterial; // A compiled LT 2.5 piece's own material, LOD 0's, in mat
	ABCPieceMaterial mat;
};

struct ABCV12Node
{
	char    szName[64];
	uint32  nChildren;
	int32   iParent;    // -1 for the root. Pre-order, so always < this node
	uint8   nFlags;     // LT2's ModelNode::m_Flags, as the file stores it
};

struct ABCV12Key
{
	uint32  nTime;
	char    szString[128];
};

// One animation's bounding data, recorded against a child model.
// Dimensions come before translation on disk, as Model::LoadAnimBindings reads them.
struct ABCV12Binding
{
	char    szName[64];
	float   vDims[3];
	float   vTrans[3];
};

// A child model: another .abc whose animations this one borrows.
// Child 0 is the model itself and has no name. The rest name animation libraries such as
// basemodel.abc, which Jupiter loads by name and merges. A child that fails to load degrades
// the parent instead of failing it.
struct ABCV12Child
{
	char            szName[64];   // Empty for child 0
	ABCV12Binding  *pBindings;
	uint32          nBindings;
};

// An attachment point hung off a node. Rotation comes before location on disk
struct ABCV12Socket
{
	char    szName[64];
	uint32  iNode;
	float   vRot[4];        // x, y, z, w, LTRotation's order too
	float   vPos[3];
};

struct ABCV12Anim
{
	char        szName[64];
	float       vDims[3];
	uint32      nKeyFrames;
	ABCV12Key  *pKeys;

	// v12's interpolation time in ms, LT2's ModelAnim::m_nInterpolationTime. Only written into the LTB under LT2AnimTransition
	uint32      nInterpolationMS;

	// nNodes * nKeyFrames entries. ABC interleaves location and rotation per keyframe and
	// the LTB wants all of a node's positions and then all its rotations, so they are split here
	float      *pPos;       // 3 floats each
	float      *pQuat;      // 4 floats each

	// v13 vertex animation, per node: the piece a morph track names (0xFFFFFFFF on a skeletal
	// track), and its positions, nKeyFrames x verts(piece) float3 in file order and node space.
	// Both NULL below v13.
	uint32     *pMorphPiece;
	float     **ppMorph;
};

// One named weight set, a blend factor per node
struct ABCV12WeightSet
{
	char   szName[64];
	float *pWeights;
	uint32 nWeights;
};

struct ABCV12Model
{
	ABCV12Model()  { memset(this, 0, sizeof(*this)); }
	~ABCV12Model()
	{
		if (pPieces)
		{
			for (uint32 i = 0; i < nPieces; i++)
			{
				for (uint32 j = 0; j < pPieces[i].nLODs; j++)
				{
					delete[] pPieces[i].pLODs[j].pVerts;
					delete[] pPieces[i].pLODs[j].pTris;
				}
				delete[] pPieces[i].pLODs;
			}
			delete[] pPieces;
		}
		if (pAnims)
		{
			for (uint32 i = 0; i < nAnims; i++)
			{
				delete[] pAnims[i].pKeys;
				delete[] pAnims[i].pPos;
				delete[] pAnims[i].pQuat;
				if (pAnims[i].ppMorph)
				{
					for (uint32 n = 0; n < nNodes; n++)
						delete[] pAnims[i].ppMorph[n];
					delete[] pAnims[i].ppMorph;
				}
				delete[] pAnims[i].pMorphPiece;
			}
			delete[] pAnims;
		}
		if (pChildren)
		{
			for (uint32 i = 0; i < nChildren; i++)
				delete[] pChildren[i].pBindings;
			delete[] pChildren;
		}
		if (pWeightSets)
		{
			for (uint32 i = 0; i < nWeightSets; i++)
				delete[] pWeightSets[i].pWeights;
			delete[] pWeightSets;
		}
		delete[] pSockets;
		delete[] pNodes;
		delete[] pBindGlobals;
		delete[] pRelations;
	}

	uint32    nVersion;
	uint32    nLODCount;
	uint32    nNodeCountDeclared;
	// v13 only: the byte size of the vertex animation block in the Animation section, else 0.
	// Kept but not consumed, because the section chain finds the next section.
	uint32    nVertAnimDataSize;

	// The header's LOD switch distances, one fewer than there are LODs.
	// Jupiter never reads element 0 of its own array, so the writer puts a 0 in front of these.
	float     aLODDists[64];
	uint32    nLODDists;
	char      szCommandString[256];
	float     fInternalRadius;

	// Model-space bind transforms read from the file. v6 derives them from animation 0's first
	// keyframe because it stores nothing else, and v12 stores them, so use what the file says.
	LTMatrix    *pBindGlobals;
	ABCV12Node  *pNodes;        // Pre-order, parallel to pBindGlobals
	uint32       nNodes;

	ABCV12Piece *pPieces;
	uint32       nPieces;

	ABCV12Anim  *pAnims;
	uint32       nAnims;

	ABCV12Socket *pSockets;
	uint32        nSockets;

	// Named per-node blend weights from the end of the Nodes section, in the layout
	// Model::LoadWeightSets reads, so they are copied rather than converted.
	// NOLF's animator looks them up by name ("Upper", "Lower", "Null", "Morph0".."Morph100").
	ABCV12WeightSet *pWeightSets;
	uint32           nWeightSets;

	ABCV12Child  *pChildren;     // At least one, [0] is the model itself
	uint32        nChildren;

	// 7 floats for each child's nodes, position then rotation (ChildInfo::SetRelation)
	float        *pRelations;
};

}  // namespace


// Skinning check totals, gathered during the parse while the full weight list is in hand
struct ABCV12Accum
{
	uint32 nOK, nOff, nOutOfRange, nDegenerate, nOverCap, nMaxWeights;
	uint32 nZeroWeight;                   // v13 morph vertices, bound to node 0
};


// Does a vertex's stored position fall out of its own raw weights?
//   pos == SUM M[node_k] . (loc_k, bias_k) / SUM w_k
// It holds only if the node matrices are model-space bind transforms and the file's
// positions are model space, so it tests both. Uses the weights before truncation.
static void abcv12_CheckSkinning(const ABCV12Model &m, const ABCV12Weight *pW,
                                 uint32 nW, const float *pPos, ABCV12Accum &acc)
{
	if (!m.pBindGlobals || !m.nNodes)
		return;

	double vAcc[3] = { 0.0, 0.0, 0.0 };
	double w = 0.0;

	for (uint32 k = 0; k < nW; k++)
	{
		if (pW[k].iNode >= m.nNodes)
		{
			acc.nOutOfRange++;
			return;
		}

		const LTMatrix &M = m.pBindGlobals[pW[k].iNode];
		const float *L = pW[k].vLoc;
		const float  b = pW[k].fBias;

		for (uint32 row = 0; row < 3; row++)
		{
			vAcc[row] += (double)M.m[row][0] * L[0] + (double)M.m[row][1] * L[1] +
			             (double)M.m[row][2] * L[2] + (double)M.m[row][3] * b;
		}
		w += (double)M.m[3][0] * L[0] + (double)M.m[3][1] * L[1] +
		     (double)M.m[3][2] * L[2] + (double)M.m[3][3] * b;
	}

	if (w > -1e-9 && w < 1e-9)
	{
		acc.nDegenerate++;
		return;
	}

	double err = 0.0;
	for (uint32 i = 0; i < 3; i++)
	{
		const double d = vAcc[i] / w - (double)pPos[i];
		err += d * d;
	}
	err = sqrt(err);

	double scale = sqrt((double)pPos[0] * pPos[0] + (double)pPos[1] * pPos[1] +
	                    (double)pPos[2] * pPos[2]);
	if (scale < 1.0)
		scale = 1.0;

	// The misses run to 2.8%, so anything from about 0.5% to 3% gives the same verdict
	if (err / scale < 0.002)
		acc.nOK++;
	else
		acc.nOff++;
}


// Header. The LOD distance count is a u16 followed by a 62-byte skip, as the engine reads it.
// A u32 and a 60-byte skip consume the same bytes on every file that exists, but are not the format.
// Info dword 9 is the LOD count, which must be the distance count + 1.
static bool abcv12_ParseHeader(const uint8 *pData, uint32 len, ABCV12Model &m)
{
	const uint32 off = abc_FindSection(pData, len, "Header");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	m.nVersion = r.U32();
	// NOLF's engine accepts 9 through 12, and no NOLF or AVP2 model is v13. v13 is what the
	// LT2.x licensees shipped (Legends, Alcatraz, MM9 and others), and it differs from v12 in
	// one header field and two Animation section fields. Anything above 13 is refused.
	if (m.nVersion < 9 || m.nVersion > 13)
		return false;

	r.Skip(8);
	m.nNodeCountDeclared = r.U32();
	r.Skip(20);
	const uint32 nLODCountInfo = r.U32();
	r.Skip(4);
	r.U32();                              // Weight set count
	r.Skip(8);
	// v13's extra field is not padding: the byte size of the vertex animation block
	m.nVertAnimDataSize = (m.nVersion >= 13) ? r.U32() : 0;

	r.Str(m.szCommandString, sizeof(m.szCommandString));

	// Radius-like, but not the bind pose's bounding radius, so it is stored and not computed
	m.fInternalRadius = r.F32();

	const uint32 nLODDist = r.U16();
	r.Skip(62);

	if (r.Bad() || nLODDist >= 64)
		return false;

	m.nLODDists = nLODDist;
	for (uint32 i = 0; i < nLODDist; i++)
		m.aLODDists[i] = r.F32();

	m.nLODCount = nLODDist + 1;
	if (nLODCountInfo != m.nLODCount)
		return false;

	return !r.Bad();
}


// Nodes form a depth-first tree where each node declares its own child count.
// Each contributes its model-space bind matrix in pre-order, so pBindGlobals[i] is node i.
static bool abcv12_ParseNodeRec(CABCReader &r, ABCV12Model &m, uint32 &iNode,
                                uint32 nDepth, int32 iParent)
{
	if (r.Bad() || nDepth > ABC_MAX_NODES || iNode >= m.nNodes)
		return false;

	const uint32 self = iNode;
	m.pNodes[self].iParent = iParent;

	r.Str(m.pNodes[self].szName, sizeof(m.pNodes[self].szName));
	r.U16();                              // Index == pre-order position
	// The flag byte. In LT1's v6 it is not Jupiter's node flag (abc_WriteNode), but in the LT2 family it is the engine's.
	// LT2's TransformMaker gives a MNODE_ROTATIONONLY node its bind offset from the parent, as Jupiter's does.
	m.pNodes[self].nFlags = r.U8();

	const uint8 *pMat = r.Raw(64);
	if (!pMat)
		return false;
	memcpy(m.pBindGlobals[self].m, pMat, 64);
	iNode++;

	const uint32 nKids = r.U32();
	if (r.Bad() || nKids > ABC_MAX_NODES)
		return false;
	m.pNodes[self].nChildren = nKids;

	for (uint32 i = 0; i < nKids; i++)
	{
		if (!abcv12_ParseNodeRec(r, m, iNode, nDepth + 1, (int32)self))
			return false;
	}
	return true;
}


static bool abcv12_ParseNodes(const uint8 *pData, uint32 len, ABCV12Model &m)
{
	const uint32 off = abc_FindSection(pData, len, "Nodes");
	if (off == 0xFFFFFFFF)
		return false;

	if (!m.nNodeCountDeclared || m.nNodeCountDeclared > ABC_MAX_NODES)
		return false;

	m.nNodes = m.nNodeCountDeclared;
	LT_MEM_TRACK_ALLOC(m.pBindGlobals = new LTMatrix[m.nNodes], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(m.pNodes = new ABCV12Node[m.nNodes], LT_MEM_TYPE_MODEL);
	if (!m.pBindGlobals || !m.pNodes)
		return false;
	memset(m.pNodes, 0, sizeof(ABCV12Node) * m.nNodes);

	CABCReader r(pData, len);
	r.SeekTo(off);

	uint32 iNode = 0;
	if (!abcv12_ParseNodeRec(r, m, iNode, 0, -1))
		return false;

	// The tree must account for exactly the nodes the header declared
	if (iNode != m.nNodes)
		return false;

	// The weight sets live inside this section, one blend factor per node each
	const uint32 nSets = r.U32();
	if (r.Bad() || nSets > 4096)
		return false;

	if (nSets)
	{
		LT_MEM_TRACK_ALLOC(m.pWeightSets = new ABCV12WeightSet[nSets], LT_MEM_TYPE_MODEL);
		if (!m.pWeightSets)
			return false;
		memset(m.pWeightSets, 0, sizeof(ABCV12WeightSet) * nSets);
	}

	for (uint32 i = 0; i < nSets; i++)
	{
		ABCV12WeightSet &ws = m.pWeightSets[m.nWeightSets];
		r.Str(ws.szName, sizeof(ws.szName));
		const uint32 n = r.U32();
		if (r.Bad() || n > ABC_MAX_NODES)
			return false;

		// Model::LoadWeightSets fails the whole model unless a set has one weight per node,
		// so such a set is dropped here instead. No retail NOLF model has one
		if (n != m.nNodes)
		{
			r.Skip(4 * n);
			continue;
		}

		LT_MEM_TRACK_ALLOC(ws.pWeights = new float[n], LT_MEM_TYPE_MODEL);
		if (!ws.pWeights)
			return false;
		for (uint32 k = 0; k < n; k++)
			ws.pWeights[k] = r.F32();
		ws.nWeights = n;
		m.nWeightSets++;
	}

	return !r.Bad();
}


// Keeps the ABC_V12_MAX_WEIGHTS largest biases and renormalizes them to sum 1.
// D3D blending implies the last weight as 1 minus the others, while the file's biases are a
// homogeneous w the engine divides through by, and need not sum to 1.
static void abcv12_Truncate(const ABCV12Weight *pW, uint32 nW, ABCV12Vert &v)
{
	uint32 aPick[ABC_V12_MAX_WEIGHTS];
	uint32 nPick = 0;

	for (uint32 i = 0; i < nW; i++)
	{
		if (nPick < ABC_V12_MAX_WEIGHTS)
		{
			aPick[nPick++] = i;
			continue;
		}
		// Replace the smallest kept bias, if this one beats it
		uint32 iMin = 0;
		for (uint32 k = 1; k < nPick; k++)
		{
			if (pW[aPick[k]].fBias < pW[aPick[iMin]].fBias)
				iMin = k;
		}
		if (pW[i].fBias > pW[aPick[iMin]].fBias)
			aPick[iMin] = i;
	}

	float fSum = 0.0f;
	for (uint32 k = 0; k < nPick; k++)
		fSum += pW[aPick[k]].fBias;

	v.nKept = (uint8)nPick;
	for (uint32 k = 0; k < nPick; k++)
	{
		v.aNode[k] = (uint8)pW[aPick[k]].iNode;
		v.aBias[k] = (fSum > 1e-9f || fSum < -1e-9f)
		           ? pW[aPick[k]].fBias / fSum
		           : (k == 0 ? 1.0f : 0.0f);
	}
	for (uint32 k = nPick; k < ABC_V12_MAX_WEIGHTS; k++)
	{
		v.aNode[k] = v.nKept ? v.aNode[0] : 0;
		v.aBias[k] = 0.0f;
	}
}


// Pieces. The section's leading u32 is a weight count, not a vertex count.
// Vertex positions are already model space, so unlike v6 they are not multiplied by a bind
// global: the renderer applies AnimGlobal * inverse(BindGlobal) per bone and needs the bind
// pose position, which is what the file stores.
static bool abcv12_ParsePieces(const uint8 *pData, uint32 len, ABCV12Model &m,
                               ABCV12Accum &acc)
{
	const uint32 off = abc_FindSection(pData, len, "Pieces");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	r.U32();                              // Weight count, unused
	const uint32 nPieces = r.U32();
	if (r.Bad() || nPieces > 1024)
		return false;

	// Zero pieces is legal. About a tenth of the models are animation libraries with no geometry
	if (nPieces == 0)
		return !r.Bad();

	LT_MEM_TRACK_ALLOC(m.pPieces = new ABCV12Piece[nPieces], LT_MEM_TYPE_MODEL);
	if (!m.pPieces)
		return false;
	memset(m.pPieces, 0, sizeof(ABCV12Piece) * nPieces);
	m.nPieces = nPieces;

	ABCV12Weight aW[ABC_V12_MAX_IN_FILE];

	for (uint32 p = 0; p < nPieces; p++)
	{
		ABCV12Piece &pc = m.pPieces[p];

		pc.nMaterial = r.U16();
		r.F32();                          // Specular power
		r.F32();                          // Specular scale
		if (m.nVersion > 9)
			r.F32();                      // LOD weight

		// A count with 4 bytes skipped per entry, not padding. It is 0 in every demo piece
		r.Skip(4 * r.U16());

		r.Str(pc.szName, sizeof(pc.szName));
		if (r.Bad())
			return false;

		LT_MEM_TRACK_ALLOC(pc.pLODs = new ABCV12LOD[m.nLODCount], LT_MEM_TYPE_MODEL);
		if (!pc.pLODs)
			return false;
		memset(pc.pLODs, 0, sizeof(ABCV12LOD) * m.nLODCount);
		pc.nLODs = m.nLODCount;

		// Every LOD is kept. They are laid out back to back with no offset to skip by,
		// and none in either game is empty
		for (uint32 lod = 0; lod < m.nLODCount; lod++)
		{
			ABCV12LOD &L = pc.pLODs[lod];

			const uint32 nTris = r.U32();
			if (r.Bad() || nTris > ABC_MAX_VERTS)
				return false;

			const bool bKeep = true;
			if (bKeep && nTris)
			{
				LT_MEM_TRACK_ALLOC(L.pTris = new ABCV12Tri[nTris], LT_MEM_TYPE_MODEL);
				if (!L.pTris)
					return false;
				L.nTris = nTris;
			}

			for (uint32 t = 0; t < nTris; t++)
			{
				// A face is 30 bytes: three corners of f32 u, f32 v, u16 index
				for (uint32 c = 0; c < 3; c++)
				{
					const float fU = r.F32();
					const float fV = r.F32();
					const uint16 iV = r.U16();
					if (bKeep && L.pTris)
					{
						L.pTris[t].u[c] = fU;
						L.pTris[t].v[c] = fV;
						L.pTris[t].idx[c] = iV;
					}
				}
			}

			const uint32 nVerts = r.U32();
			if (r.Bad() || nVerts > ABC_MAX_VERTS)
				return false;
			pc.nVertsAllLODs += nVerts;

			if (bKeep && nVerts)
			{
				LT_MEM_TRACK_ALLOC(L.pVerts = new ABCV12Vert[nVerts], LT_MEM_TYPE_MODEL);
				if (!L.pVerts)
					return false;
				L.nVerts = nVerts;
			}

			for (uint32 i = 0; i < nVerts; i++)
			{
				const uint32 nW = r.U16();
				const uint16 nBlend = r.U16();
				if (r.Bad() || nW > ABC_V12_MAX_IN_FILE)
					return false;
				// A vertex with no weight is how v13 stores a morph model, whose positions per
				// keyframe are in the Animation section. Below v13 no model has one, so it is refused
				if (nW == 0 && m.nVersion < 13)
					return false;
				if (nW == 0)
					acc.nZeroWeight++;

				for (uint32 k = 0; k < nW; k++)
				{
					// The node index comes first on disk
					aW[k].iNode   = r.U32();
					aW[k].vLoc[0] = r.F32();
					aW[k].vLoc[1] = r.F32();
					aW[k].vLoc[2] = r.F32();
					aW[k].fBias   = r.F32();
				}

				float vPos[3], vNrm[3];
				vPos[0] = r.F32(); vPos[1] = r.F32(); vPos[2] = r.F32();
				vNrm[0] = r.F32(); vNrm[1] = r.F32(); vNrm[2] = r.F32();
				if (r.Bad())
					return false;

				if (nW > acc.nMaxWeights)
					acc.nMaxWeights = nW;
				if (nW > ABC_V12_MAX_WEIGHTS)
					acc.nOverCap++;

				// On the raw weights, before truncation, and on every LOD
				abcv12_CheckSkinning(m, aW, nW, vPos, acc);

				if (bKeep && L.pVerts)
				{
					ABCV12Vert &v = L.pVerts[i];
					memcpy(v.vPos, vPos, sizeof(vPos));
					memcpy(v.vNormal, vNrm, sizeof(vNrm));
					// Uninitialized exporter memory in most single-LOD models, so not to be trusted then
					v.nLODBlendVert = nBlend;
					abcv12_Truncate(aW, nW, v);
					if (nW == 0)
					{
						// The v13 morph vertex: a full weight on node 0, so the blend keeps
						// the stored position instead of scaling it by zero
						v.nKept    = 1;
						v.aNode[0] = 0;
						v.aBias[0] = 1.0f;
					}
				}
			}
		}

		// Indices are per piece LOD, so each must be in range for its own LOD's vertices
		for (uint32 lod = 0; lod < pc.nLODs; lod++)
		{
			const ABCV12LOD &L = pc.pLODs[lod];
			for (uint32 t = 0; t < L.nTris; t++)
			{
				for (uint32 c = 0; c < 3; c++)
				{
					if (L.pTris[t].idx[c] >= L.nVerts)
						return false;
				}
			}
		}
	}

	return !r.Bad();
}


// Die Hard: Nakatomi Plaza's compiled pieces.
//
// Die Hard ships every model as a section container: an "LTBHeader" section holding the
// 20-byte LTB_Header, then Header, Pieces, Nodes, ChildModels, Animation, Sockets and
// AnimBindings. Type 4 files (LTB_ABC_MODEL_FILE) are ABC v13 throughout. In type 1 files
// (LTB_D3D_MODEL_FILE) every section but Pieces is still ABC v13, and the pieces hold the
// renderer's own mesh records, so they are read here into the same model as any v13 one.
//
// For each piece: its name, then per LOD a u32 render object type and a mesh record. A record
// is its u32 byte size, then a 0x60-byte material whose first skin slot (at 0x44) is the skin
// index, then by type:
//   4 rigid:    u32 verts, u32 tris, two u32s, u32 bone effector (the node every vertex follows).
//   5 skeletal: u32 verts, u32 tris, u32 max bones per triangle, u32 max bones per vertex, u8
//               matrix palette flag. With the flag, u32 min and max bone, and each vertex carries
//               four bone indices; without it, the bones come from bone sets after the indices.
//   6 and 7:    vertex-animated and null. Die Hard has none, so they are refused.
// A vertex is its position, n-1 blend weights (the last is 1 minus their sum), the four index
// bytes on the palette path, then the normal. The UVs follow as a stream of their own, one float
// pair per vertex, then u16 triangle indices, then on the direct path a u32 count of 12-byte bone
// sets (u16 first vertex, u16 vertex count, u8 bones[4], u32 first index). Palette indices name
// nodes directly. Positions are in model space, as v12's are.
static bool abcdh_IsD3DImage(const uint8 *pData, uint32 len)
{
	const uint32 off = abc_FindSection(pData, len, "LTBHeader");
	return off != 0xFFFFFFFF && off < len && pData[off] == LTB_D3D_MODEL_FILE;
}

static bool abcdh_ParsePieces(const uint8 *pData, uint32 len, ABCV12Model &m,
                              ABCV12Accum &acc)
{
	const uint32 off = abc_FindSection(pData, len, "Pieces");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	const uint32 nPieces = r.U32();
	if (r.Bad() || nPieces > 1024)
		return false;
	if (nPieces == 0)
		return true;

	LT_MEM_TRACK_ALLOC(m.pPieces = new ABCV12Piece[nPieces], LT_MEM_TYPE_MODEL);
	if (!m.pPieces)
		return false;
	memset(m.pPieces, 0, sizeof(ABCV12Piece) * nPieces);
	m.nPieces = nPieces;

	for (uint32 p = 0; p < nPieces; p++)
	{
		ABCV12Piece &pc = m.pPieces[p];
		r.Str(pc.szName, sizeof(pc.szName));
		if (r.Bad())
			return false;

		LT_MEM_TRACK_ALLOC(pc.pLODs = new ABCV12LOD[m.nLODCount], LT_MEM_TYPE_MODEL);
		if (!pc.pLODs)
			return false;
		memset(pc.pLODs, 0, sizeof(ABCV12LOD) * m.nLODCount);
		pc.nLODs = m.nLODCount;

		for (uint32 lod = 0; lod < m.nLODCount; lod++)
		{
			ABCV12LOD &L = pc.pLODs[lod];

			const uint32 nType  = r.U32();
			const uint32 nSize  = r.U32();
			const uint32 nStart = r.Pos();
			if (r.Bad() || nSize > len - nStart)
				return false;

			// The piece's D3D material: diffuse, ambient, emissive, specular, power, then the skin
			ABCPieceMaterial mat;
			for (uint32 c = 0; c < 4; c++) mat.m_Diffuse[c]  = r.F32();
			for (uint32 c = 0; c < 4; c++) mat.m_Ambient[c]  = r.F32();
			for (uint32 c = 0; c < 4; c++) mat.m_Emissive[c] = r.F32();
			for (uint32 c = 0; c < 4; c++) mat.m_Specular[c] = r.F32();
			mat.m_fPower = r.F32();
			const int32 iSkin = (int32)r.U32();
			r.Skip(0x60 - 0x48);
			// Every LOD draws with LOD 0's skin and material
			if (lod == 0)
			{
				L.nSkinPlus1 = (uint16)((iSkin >= 0 && iSkin < MAX_MODEL_TEXTURES) ? iSkin + 1 : 1);
				pc.nMaterial = (uint16)(L.nSkinPlus1 - 1);
				pc.mat = mat;
				pc.bHasMaterial = true;
			}
			else
			{
				L.nSkinPlus1 = pc.pLODs[0].nSkinPlus1;
			}

			uint32 nVerts = 0, nTris = 0, nBlend = 0, iEffector = 0;
			bool bIndexed = false;
			if (nType == 4)
			{
				nVerts = r.U32();
				nTris  = r.U32();
				r.U32();
				r.U32();
				iEffector = r.U32();
				if (iEffector >= m.nNodes)
					return false;
			}
			else if (nType == 5)
			{
				nVerts = r.U32();
				nTris  = r.U32();
				const uint32 nPerTri  = r.U32();
				const uint32 nPerVert = r.U32();
				bIndexed = r.U8() != 0;
				if (bIndexed)
				{
					r.U32();                          // min bone
					r.U32();                          // max bone
					if (nPerVert < 2 || nPerVert > 4)
						return false;
					nBlend = nPerVert - 1;
				}
				else
				{
					nBlend = (nPerTri >= 2 && nPerTri <= 4) ? nPerTri - 1 : 0;
				}
			}
			else
			{
				return false;
			}

			if (r.Bad() || nVerts > ABC_MAX_VERTS || nTris > ABC_MAX_TRIS)
				return false;

			const uint32 nStride = 24 + nBlend * 4 + (bIndexed ? 4 : 0);
			const uint8 *pV   = r.Raw(nVerts * nStride);
			const uint8 *pUV  = r.Raw(nVerts * 8);
			const uint8 *pIdx = r.Raw(nTris * 6);
			const uint8 *pSets = LTNULL;
			uint32 nSets = 0;
			if (nType == 5 && !bIndexed)
			{
				nSets = r.U32();
				if (nSets > ABC_MAX_VERTS)
					return false;
				pSets = r.Raw(nSets * 12);
			}
			if (r.Bad() || r.Pos() != nStart + nSize)
				return false;

			pc.nVertsAllLODs += nVerts;
			if (nVerts)
			{
				LT_MEM_TRACK_ALLOC(L.pVerts = new ABCV12Vert[nVerts], LT_MEM_TYPE_MODEL);
				if (!L.pVerts)
					return false;
				L.nVerts = nVerts;
			}
			if (nTris)
			{
				LT_MEM_TRACK_ALLOC(L.pTris = new ABCV12Tri[nTris], LT_MEM_TYPE_MODEL);
				if (!L.pTris)
					return false;
				L.nTris = nTris;
			}

			uint32 iSet = 0;
			for (uint32 i = 0; i < nVerts; i++)
			{
				const uint8 *q = pV + i * nStride;
				float vPos[3], vNrm[3], aBlend[3];
				memcpy(vPos, q, 12);
				memcpy(aBlend, q + 12, nBlend * 4);
				memcpy(vNrm, q + 12 + nBlend * 4 + (bIndexed ? 4 : 0), 12);

				ABCV12Weight aW[ABC_V12_MAX_WEIGHTS];
				uint32 nW = 0;
				if (nType == 4)
				{
					aW[0].iNode = iEffector;
					aW[0].fBias = 1.0f;
					nW = 1;
				}
				else
				{
					const uint8 *pBones;
					if (bIndexed)
					{
						pBones = q + 12 + nBlend * 4;
					}
					else
					{
						// The sets are contiguous and in vertex order
						while (iSet < nSets &&
						       i >= (uint32)*(const uint16 *)(pSets + iSet * 12) +
						            *(const uint16 *)(pSets + iSet * 12 + 2))
							iSet++;
						if (iSet >= nSets || i < *(const uint16 *)(pSets + iSet * 12))
							return false;
						pBones = pSets + iSet * 12 + 4;
					}

					float fRest = 1.0f;
					for (uint32 k = 0; k <= nBlend; k++)
					{
						const float f = (k < nBlend) ? aBlend[k] : fRest;
						if (k < nBlend)
							fRest -= aBlend[k];
						if (pBones[k] == 0xFF)
							continue;
						if (pBones[k] >= m.nNodes)
							return false;
						aW[nW].iNode = pBones[k];
						aW[nW].fBias = f;
						nW++;
					}
					if (nW == 0)
					{
						aW[0].iNode = 0;
						aW[0].fBias = 1.0f;
						nW = 1;
					}
				}

				ABCV12Vert &v = L.pVerts[i];
				memcpy(v.vPos, vPos, sizeof(vPos));
				memcpy(v.vNormal, vNrm, sizeof(vNrm));
				v.nLODBlendVert = 0;
				abcv12_Truncate(aW, nW, v);
				acc.nOK++;
			}

			for (uint32 t = 0; t < nTris; t++)
			{
				for (uint32 c = 0; c < 3; c++)
				{
					const uint16 iV = *(const uint16 *)(pIdx + (t * 3 + c) * 2);
					if (iV >= nVerts)
						return false;
					float uv[2];
					memcpy(uv, pUV + iV * 8, 8);
					L.pTris[t].idx[c] = iV;
					L.pTris[t].u[c] = uv[0];
					L.pTris[t].v[c] = uv[1];
				}
			}
		}
	}

	return !r.Bad();
}

static bool abcv12_ParseAnyPieces(const uint8 *pData, uint32 len, ABCV12Model &m,
                                  ABCV12Accum &acc)
{
	return abcdh_IsD3DImage(pData, len) ? abcdh_ParsePieces(pData, len, m, acc)
	                                    : abcv12_ParsePieces(pData, len, m, acc);
}


// Animations. A transform is 28 bytes, f32 location[3] then f32 quaternion[4].
// Two fields are version dependent: an i32 from v11 and the interpolation time from v12,
// so in v9 the value after the name is the keyframe count.
// v13 adds 8 bytes to each keyframe transform and a dword before each node track. The dword is
// 0xFFFFFFFF on a skeletal track, otherwise a piece index: the track is vertex-animated (morph),
// and each keyframe's transform is followed by a position for every vertex of that piece over
// all its LODs.
static bool abcv12_ParseAnims(const uint8 *pData, uint32 len, ABCV12Model &m)
{
	const uint32 off = abc_FindSection(pData, len, "Animation");
	if (off == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(off);

	const uint32 nAnims = r.U32();
	if (r.Bad() || nAnims > 4096)
		return false;
	if (nAnims == 0)
		return !r.Bad();

	LT_MEM_TRACK_ALLOC(m.pAnims = new ABCV12Anim[nAnims], LT_MEM_TYPE_MODEL);
	if (!m.pAnims)
		return false;
	memset(m.pAnims, 0, sizeof(ABCV12Anim) * nAnims);
	m.nAnims = nAnims;

	for (uint32 a = 0; a < nAnims; a++)
	{
		ABCV12Anim &an = m.pAnims[a];

		an.vDims[0] = r.F32();
		an.vDims[1] = r.F32();
		an.vDims[2] = r.F32();
		r.Str(an.szName, sizeof(an.szName));

		if (m.nVersion >= 11)
			r.U32();                      // Unnamed i32
		if (m.nVersion >= 12)
			an.nInterpolationMS = r.U32(); // Interpolation time

		const uint32 nKeys = r.U32();
		if (r.Bad() || nKeys > 65535)
			return false;
		an.nKeyFrames = nKeys;

		if (nKeys)
		{
			LT_MEM_TRACK_ALLOC(an.pKeys = new ABCV12Key[nKeys], LT_MEM_TYPE_MODEL);
			if (!an.pKeys)
				return false;
			memset(an.pKeys, 0, sizeof(ABCV12Key) * nKeys);
		}

		for (uint32 k = 0; k < nKeys; k++)
		{
			an.pKeys[k].nTime = r.U32();
			r.Str(an.pKeys[k].szString, sizeof(an.pKeys[k].szString));
		}
		if (r.Bad())
			return false;

		if (nKeys && m.nNodes)
		{
			const size_t n = (size_t)m.nNodes * nKeys;
			LT_MEM_TRACK_ALLOC(an.pPos  = new float[n * 3], LT_MEM_TYPE_MODEL);
			LT_MEM_TRACK_ALLOC(an.pQuat = new float[n * 4], LT_MEM_TYPE_MODEL);
			if (!an.pPos || !an.pQuat)
				return false;
		}
		if (m.nVersion >= 13 && m.nNodes)
		{
			LT_MEM_TRACK_ALLOC(an.pMorphPiece = new uint32[m.nNodes], LT_MEM_TYPE_MODEL);
			LT_MEM_TRACK_ALLOC(an.ppMorph = new float*[m.nNodes], LT_MEM_TYPE_MODEL);
			if (!an.pMorphPiece || !an.ppMorph)
				return false;
			for (uint32 n = 0; n < m.nNodes; n++)
			{
				an.pMorphPiece[n] = 0xFFFFFFFF;
				an.ppMorph[n] = LTNULL;
			}
		}

		for (uint32 n = 0; n < m.nNodes; n++)
		{
			// v13's per-track dword, and the morph positions it may bring with it
			uint32 nMorphVerts = 0;
			float *pMorph = LTNULL;
			if (m.nVersion >= 13)
			{
				const uint32 iPiece = r.U32();
				if (iPiece != 0xFFFFFFFF)
				{
					if (iPiece >= m.nPieces)
						return false;
					nMorphVerts = m.pPieces[iPiece].nVertsAllLODs;
					an.pMorphPiece[n] = iPiece;
					if (nKeys && nMorphVerts)
					{
						LT_MEM_TRACK_ALLOC(an.ppMorph[n] = new float[(size_t)nKeys * nMorphVerts * 3],
						                   LT_MEM_TYPE_MODEL);
						if (!an.ppMorph[n])
							return false;
						pMorph = an.ppMorph[n];
					}
				}
			}
			for (uint32 k = 0; k < nKeys; k++)
			{
				const size_t iT = (size_t)n * nKeys + k;
				float *pP = an.pPos  + iT * 3;
				float *pQ = an.pQuat + iT * 4;

				pP[0] = r.F32(); pP[1] = r.F32(); pP[2] = r.F32();
				pQ[0] = r.F32(); pQ[1] = r.F32(); pQ[2] = r.F32(); pQ[3] = r.F32();
				if (m.nVersion >= 13)
				{
					r.Skip(8);            // The rest of v13's 36-byte transform
					for (uint32 v = 0; v < nMorphVerts; v++)
					{
						float *pv = pMorph + ((size_t)k * nMorphVerts + v) * 3;
						pv[0] = r.F32(); pv[1] = r.F32(); pv[2] = r.F32();
					}
				}
			}
			if (r.Bad())
				return false;
		}
	}

	return !r.Bad();
}


// The v12 writer targets CD3DSkelMesh::Load_MP, the indexed matrix palette path. It switches on
// bones per vertex, which exceeds four far more rarely than Load_RD's bones per triangle.

// Vertex size for an indexed blend of n bones, as d3d_GetVertexSize computes it.
// D3DFVF_LASTBETA_UBYTE4 reuses the last beta slot for the indices and adds no size.
//   2 bones -> XYZB2 -> 5 floats + normal 3 + uv 2 = 40
//   3 bones -> XYZB3 -> 6 + 3 + 2                  = 44
//   4 bones -> XYZB4 -> 7 + 3 + 2                  = 48
static uint32 abcv12_VertexSize(uint32 nBones)
{
	return 4 * ((3 + (nBones - 1) + 1) + 3 + 2);
}


// One piece LOD's render object.
// De-indexed, three vertices per triangle as on the v6 path, because ABC keeps UVs per face corner.
// Positions go through unchanged: the file already stores them in model space.
static bool abcv12_WriteRenderObject(CLTBWriter &w, const ABCV12Model &m,
                                     const ABCV12LOD &pc,
                                     uint32 &nUsedNodesOut, uint8 *pUsedNodes)
{
	const uint32 nOutVerts = pc.nTris * 3;
	if (nOutVerts == 0 || nOutVerts > 65535)
		return false;

	// Bones per vertex, at least two because Load_MP has no single-bone case and would refuse
	// a rigid model. abcv12_Truncate already filled the spare slots with bone 0 at zero weight.
	uint32 nMaxBones = 2;
	uint32 iMinBone = 0xFFFFFFFF, iMaxBone = 0;

	for (uint32 v = 0; v < pc.nVerts; v++)
	{
		const ABCV12Vert &vt = pc.pVerts[v];
		if (vt.nKept > nMaxBones)
			nMaxBones = vt.nKept;
		for (uint32 k = 0; k < vt.nKept; k++)
		{
			if (vt.aNode[k] < iMinBone) iMinBone = vt.aNode[k];
			if (vt.aNode[k] > iMaxBone) iMaxBone = vt.aNode[k];
		}
	}
	if (iMinBone == 0xFFFFFFFF)
		return false;
	if (nMaxBones > ABC_V12_MAX_WEIGHTS)
		return false;                     // Truncation should have prevented this

	const uint32 nVSize = abcv12_VertexSize(nMaxBones);

	// The distinct nodes this piece touches, for the used node list after the render object
	uint8 aSeen[ABC_MAX_NODES];
	memset(aSeen, 0, sizeof(aSeen));
	nUsedNodesOut = 0;
	for (uint32 v = 0; v < pc.nVerts; v++)
	{
		const ABCV12Vert &vt = pc.pVerts[v];
		for (uint32 k = 0; k < vt.nKept; k++)
		{
			const uint8 n = vt.aNode[k];
			if (!aSeen[n] && nUsedNodesOut < 255)
			{
				aSeen[n] = 1;
				pUsedNodes[nUsedNodesOut++] = n;
			}
		}
	}

	w.U32(ABC_RO_SKELMESH);

	const uint32 sizeOffset = w.Size();
	w.U32(0);                             // iObjSize, patched below
	const uint32 payloadStart = w.Size();

	w.U32(nOutVerts);                     // m_iVertCount
	w.U32(pc.nTris);                      // m_iPolyCount

	// Load_MP doesn't use m_iMaxBonesPerTri, but it is written to agree
	w.U32(nMaxBones);                     // m_iMaxBonesPerTri
	w.U32(nMaxBones);                     // m_iMaxBonesPerVert

	w.U8(0);                              // m_bReIndexedBones
	w.U32(ABC_STREAM_FLAGS);
	w.U32(0); w.U32(0); w.U32(0);

	w.U8(1);                              // bUseMatrixPalettes, which selects Load_MP

	// Without re-indexing, a stored bone index is the absolute node index
	w.U32(iMinBone);                      // m_iMinBone
	w.U32(iMaxBone);                      // m_iMaxBone

	const uint32 dataStart = w.Size();

	for (uint32 tri = 0; tri < pc.nTris; tri++)
	{
		const ABCV12Tri &f = pc.pTris[tri];
		for (uint32 c = 0; c < 3; c++)
		{
			const ABCV12Vert &vt = pc.pVerts[f.idx[c]];

			w.F32(vt.vPos[0]); w.F32(vt.vPos[1]); w.F32(vt.vPos[2]);

			// n-1 explicit weights, D3D implies the last
			for (uint32 k = 0; k + 1 < nMaxBones; k++)
				w.F32(k < vt.nKept ? vt.aBias[k] : 0.0f);

			// D3DFVF_LASTBETA_UBYTE4: four bone indices in the last beta slot
			for (uint32 k = 0; k < 4; k++)
				w.U8(k < vt.nKept ? vt.aNode[k] : vt.aNode[0]);

			w.F32(vt.vNormal[0]); w.F32(vt.vNormal[1]); w.F32(vt.vNormal[2]);
			w.F32(f.u[c]); w.F32(f.v[c]);
		}
	}

	for (uint32 i = 0; i < nOutVerts; i++)
		w.U16((uint16)i);

	// Load_MP reads no bone sets

	// The stride the engine computes from m_iMaxBonesPerVert must match what was written
	if (w.Size() - dataStart != nVSize * nOutVerts + 2 * nOutVerts)
		return false;

	w.PatchU32(sizeOffset, w.Size() - payloadStart);

	return !w.Bad();
}


// v13 vertex animation.
// A morph piece becomes a CD3DVAMesh on its node, as the v6 path does for LT1's deformation
// nodes, and the node's channel in every animation becomes a vertex channel.
// The positions are in the node's own space, and Jupiter gives a vertex channel node an identity
// local, so the node's local is baked into them. Only a morph node with no children and no morph
// ancestor is admitted, where the bake reduces to that local; the engine applies the ancestors.
// An animation where the node is skeletal still gets a vertex channel: the stored positions
// under that animation's local, a constant channel.

// The node local a v13 track records at keyframe k, as a matrix (location, then the
// quaternion x, y, z, w through quat_ConvertToMatrix, written out as abc_FoldTrack does)
static void abcv12_TrackLocal(const ABCV12Anim &an, uint32 n, uint32 k, LTMatrix &M)
{
	const float *p = an.pPos  + ((size_t)n * an.nKeyFrames + k) * 3;
	const float *q = an.pQuat + ((size_t)n * an.nKeyFrames + k) * 4;
	const float s  = 2.0f / (q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
	const float xs = q[0]*s, ys = q[1]*s, zs = q[2]*s;
	const float wx = q[3]*xs, wy = q[3]*ys, wz = q[3]*zs;
	const float xx = q[0]*xs, xy = q[0]*ys, xz = q[0]*zs;
	const float yy = q[1]*ys, yz = q[1]*zs;
	const float zz = q[2]*zs;
	M.Identity();
	M.m[0][0] = 1.0f - (yy + zz);  M.m[0][1] = xy - wz;           M.m[0][2] = xz + wy;
	M.m[1][0] = xy + wz;           M.m[1][1] = 1.0f - (xx + zz);  M.m[1][2] = yz - wx;
	M.m[2][0] = xz - wy;           M.m[2][1] = yz + wx;           M.m[2][2] = 1.0f - (xx + yy);
	M.SetTranslation(p[0], p[1], p[2]);
}

// Which pieces are emitted as vertex-animated meshes, and on which node. A piece qualifies when
// exactly one node's morph track names it in every animation where that node has one, that node
// names no other piece, has no children and no morph ancestor, and the piece has one LOD.
// Anything else stays rigid and draws the bind pose.
static void abcv12_ResolveMorph(ABCV12Model &m)
{
	for (uint32 p = 0; p < m.nPieces; p++)
		m.pPieces[p].nVANodePlus1 = 0;
	if (m.nVersion < 13 || !m.pAnims || !m.nNodes)
		return;

	for (uint32 p = 0; p < m.nPieces; p++)
	{
		ABCV12Piece &pc = m.pPieces[p];
		int32 iNode = -1;
		bool bOK = true;
		for (uint32 a = 0; a < m.nAnims && bOK; a++)
		{
			const ABCV12Anim &an = m.pAnims[a];
			if (!an.pMorphPiece)
				continue;
			for (uint32 n = 0; n < m.nNodes; n++)
			{
				if (an.pMorphPiece[n] != p)
					continue;
				if (iNode < 0)
					iNode = (int32)n;
				else if (iNode != (int32)n)
					bOK = false;
			}
		}
		if (iNode < 0 || !bOK)
			continue;

		for (uint32 a = 0; a < m.nAnims && bOK; a++)
		{
			const ABCV12Anim &an = m.pAnims[a];
			if (an.pMorphPiece && an.pMorphPiece[iNode] != 0xFFFFFFFF &&
			    an.pMorphPiece[iNode] != p)
				bOK = false;
		}
		if (pc.nLODs != 1 || !pc.pLODs || pc.pLODs[0].nVerts != pc.nVertsAllLODs ||
		    !pc.pLODs[0].nVerts || !pc.pLODs[0].nTris || !pc.pLODs[0].pVerts ||
		    pc.pLODs[0].nVerts + 3 * pc.pLODs[0].nTris > 65535)
			bOK = false;
		if (m.pNodes[iNode].nChildren != 0)
			bOK = false;
		for (int32 q = m.pNodes[iNode].iParent; q >= 0 && bOK; q = m.pNodes[q].iParent)
		{
			for (uint32 a = 0; a < m.nAnims; a++)
			{
				if (m.pAnims[a].pMorphPiece && m.pAnims[a].pMorphPiece[q] != 0xFFFFFFFF)
					bOK = false;
			}
		}
		if (bOK)
			pc.nVANodePlus1 = (uint32)iNode + 1;
	}
}

// The emitted morph piece on node n, or -1
static int32 abcv12_MorphPieceOfNode(const ABCV12Model &m, uint32 n)
{
	for (uint32 p = 0; p < m.nPieces; p++)
	{
		if (m.pPieces[p].nVANodePlus1 == n + 1)
			return (int32)p;
	}
	return -1;
}

// A morph piece's vertex-animated render object, in CD3DVAMesh::Load's layout as
// abc_WriteVertexAnimObject writes it for v6.
// The undup run is the piece's vertices in file order, the order the morph track stores them and
// UpdateVA indexes them. A vertex whose corners carry different UVs gets duplicates past the run,
// each with a DupMap entry.
static bool abcv12_WriteVAObject(CLTBWriter &w, const ABCV12LOD &L, uint32 iNode,
                                 uint32 &nUsedNodesOut, uint8 *pUsedNodes)
{
	const uint32 nMD = L.nVerts, nTris = L.nTris;
	const uint32 nMaxVerts = nMD + nTris * 3;
	if (!nMD || !nTris || nMaxVerts > 65535)
		return false;

	float  *pOutVerts = LTNULL;
	uint16 *pOutIdx = LTNULL, *pDupSrc = LTNULL, *pDupDst = LTNULL;
	uint8  *pHasUV = LTNULL;
	LT_MEM_TRACK_ALLOC(pOutVerts = new float[(size_t)nMaxVerts * 8], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pOutIdx   = new uint16[(size_t)nTris * 3], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pDupSrc   = new uint16[(size_t)nTris * 3], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pDupDst   = new uint16[(size_t)nTris * 3], LT_MEM_TYPE_MODEL);
	LT_MEM_TRACK_ALLOC(pHasUV    = new uint8[nMD], LT_MEM_TYPE_MODEL);
	bool bOK = pOutVerts && pOutIdx && pDupSrc && pDupDst && pHasUV;

	uint32 vOut = nMD, iOut = 0, nDup = 0;
	if (bOK)
	{
		for (uint32 v = 0; v < nMD; v++)
		{
			const ABCV12Vert &vt = L.pVerts[v];
			float *pv = pOutVerts + (size_t)v * 8;
			pv[0] = vt.vPos[0];    pv[1] = vt.vPos[1];    pv[2] = vt.vPos[2];
			pv[3] = vt.vNormal[0]; pv[4] = vt.vNormal[1]; pv[5] = vt.vNormal[2];
			pv[6] = 0.0f;          pv[7] = 0.0f;
			pHasUV[v] = 0;
		}
		for (uint32 t = 0; t < nTris && bOK; t++)
		{
			const ABCV12Tri &tri = L.pTris[t];
			for (uint32 c = 0; c < 3; c++)
			{
				const uint32 slot = tri.idx[c];
				if (slot >= nMD)
				{
					bOK = false;
					break;
				}
				float *pBase = pOutVerts + (size_t)slot * 8;
				if (!pHasUV[slot])
				{
					pBase[6] = tri.u[c];
					pBase[7] = tri.v[c];
					pHasUV[slot] = 1;
					pOutIdx[iOut++] = (uint16)slot;
				}
				else if (pBase[6] == tri.u[c] && pBase[7] == tri.v[c])
				{
					pOutIdx[iOut++] = (uint16)slot;
				}
				else
				{
					float *pv = pOutVerts + (size_t)vOut * 8;
					memcpy(pv, pBase, 6 * sizeof(float));
					pv[6] = tri.u[c];
					pv[7] = tri.v[c];
					pDupSrc[nDup] = (uint16)slot;
					pDupDst[nDup] = (uint16)vOut;
					nDup++;
					pOutIdx[iOut++] = (uint16)vOut;
					vOut++;
				}
			}
		}
	}

	if (bOK)
	{
		w.U32(ABC_RO_VAMESH);
		const uint32 sizeOffset = w.Size();
		w.U32(0);                             // iObjSize, patched below
		const uint32 payloadStart = w.Size();

		w.U32(vOut);                          // m_iVertCount
		w.U32(nMD);                           // m_iUnDupVertCount
		w.U32(nTris);                         // m_iPolyCount
		w.U32(1);                             // m_iMaxBonesPerTri
		w.U32(1);                             // m_iMaxBonesPerVert
		w.U32(ABC_STREAM_FLAGS);
		w.U32(0); w.U32(0); w.U32(0);
		w.U32(iNode);                         // m_iAnimNodeIdx
		w.U32(iNode);                         // m_iBoneEffector

		w.Write(pOutVerts, (size_t)vOut * ABC_VERTEX_SIZE);
		w.Write(pOutIdx, (size_t)nTris * 3 * sizeof(uint16));

		w.U32(nDup);                          // m_iDupMapListCount
		for (uint32 i = 0; i < nDup; i++)
		{
			w.U16(pDupSrc[i]);
			w.U16(pDupDst[i]);
		}
		w.PatchU32(sizeOffset, w.Size() - payloadStart);

		nUsedNodesOut = 1;
		pUsedNodes[0] = (uint8)iNode;
	}

	delete[] pOutVerts; delete[] pOutIdx;
	delete[] pDupSrc;   delete[] pDupDst;
	delete[] pHasUV;
	return bOK;
}


// Whether abcv12_WriteLTB writes this piece, which it does only if every LOD has geometry.
// abc_BuildLTBImage's material table follows the same rule, so its entries line up with the image's pieces.
static bool abcv12_PieceIsEmitted(const ABCV12Piece &pc)
{
	if (!pc.nLODs)
		return false;
	for (uint32 l = 0; l < pc.nLODs; l++)
	{
		if (!pc.pLODs[l].nTris || !pc.pLODs[l].nVerts)
			return false;
	}
	return true;
}

// The LTB image for a v12 model.
// Unlike v6, the node matrices come from the file, and there is one piece per ABC piece.
static bool abcv12_WriteLTB(const ABCV12Model &m, CLTBWriter &w)
{
	LTB_Header hdr;
	memset(&hdr, 0, sizeof(hdr));
	hdr.m_iFileType = LTB_D3D_MODEL_FILE;
	hdr.m_iVersion = CD3D_LTB_LOAD_VERSION;
	w.Write(&hdr, sizeof(hdr));

	w.U32(MODEL_FILE_VERSION);

	// A piece is emitted only if every LOD has geometry, because Jupiter requires each LOD's
	// render object to load. No shipped piece fails this
	uint32 nEmit = 0, nTotalTris = 0, nTotalVerts = 0, nTotalWeights = 0;
	uint32 nTotalLODs = 0;
	for (uint32 p = 0; p < m.nPieces; p++)
	{
		const ABCV12Piece &pc = m.pPieces[p];

		if (!abcv12_PieceIsEmitted(pc))
			continue;

		nEmit++;
		nTotalLODs += pc.nLODs;
		for (uint32 l = 0; l < pc.nLODs; l++)
		{
			const ABCV12LOD &L = pc.pLODs[l];
			nTotalTris  += L.nTris;
			// A morph piece's VA mesh is its undup run plus at most one duplicate per corner
			nTotalVerts += pc.nVANodePlus1 ? (L.nVerts + L.nTris * 3) : L.nTris * 3;
			for (uint32 v = 0; v < L.nVerts; v++)
				nTotalWeights += L.pVerts[v].nKept;
		}
	}

	// A morph node's channel is a vertex channel in every animation, which AnimNode::Load gives
	// NULL pos and quat channels that take none of m_nAnimData. Its positions go in
	// m_VertAnimDataSize instead.
	uint32 nTotalKeyFrames = 0, nAnimData = 0, nVertAnimData = 0;
	for (uint32 a = 0; a < m.nAnims; a++)
	{
		nTotalKeyFrames += m.pAnims[a].nKeyFrames;
		for (uint32 n = 0; n < m.nNodes; n++)
		{
			const int32 iMP = abcv12_MorphPieceOfNode(m, n);
			if (iMP >= 0)
				nVertAnimData += m.pAnims[a].nKeyFrames *
				                 m.pPieces[iMP].pLODs[0].nVerts * 3 * (uint32)sizeof(float);
			else
				nAnimData += m.pAnims[a].nKeyFrames *
				             (uint32)(sizeof(LTVector) + sizeof(LTRotation));
		}
	}

	uint32 nBindingStrings = 0;
	for (uint32 i = 0; i < m.nChildren; i++)
		nBindingStrings += m.pChildren[i].nBindings;

	// Weight set names share the string table with node and animation names, and a short table
	// fails the load
	const uint32 nStrings = 2 + m.nNodes + m.nAnims + nTotalKeyFrames + 4 +
	                        nEmit + m.nSockets + m.nChildren + nBindingStrings +
	                        m.nWeightSets;
	const uint32 nStringLen = 64 * nStrings;

	w.U32(nTotalKeyFrames);              // m_nKeyFrames
	w.U32(m.nAnims);                     // m_nParentAnims
	w.U32(m.nNodes);                     // m_nNodes
	w.U32(nEmit);                        // m_nPieces
	w.U32(m.nChildren);                  // m_nChildModels
	w.U32(nTotalTris);                   // m_nTris
	w.U32(nTotalVerts);                  // m_nVerts
	w.U32(nTotalWeights);                // m_nVertexWeights
	w.U32(nTotalLODs);                   // m_nLODs
	w.U32(m.nSockets);                   // m_nSockets
	w.U32(m.nWeightSets);                // m_nWeightSets
	w.U32(nStrings);                     // m_nStrings
	w.U32(nStringLen);                   // m_StringLengths
	w.U32(nVertAnimData);                // m_VertAnimDataSize, v13 morph pieces only
	w.U32(nAnimData);                    // m_nAnimData

	w.Str(m.szCommandString);

	// Bounds, from the model-space vertex positions the file already carries
	float lo[3] = {  1e30f,  1e30f,  1e30f };
	float hi[3] = { -1e30f, -1e30f, -1e30f };
	for (uint32 p = 0; p < m.nPieces; p++)
	{
		const ABCV12Piece &pc = m.pPieces[p];
		for (uint32 l = 0; l < pc.nLODs; l++)
		{
			const ABCV12LOD &L = pc.pLODs[l];
			for (uint32 v = 0; v < L.nVerts; v++)
			{
				for (uint32 i = 0; i < 3; i++)
				{
					const float c = L.pVerts[v].vPos[i];
					if (c < lo[i]) lo[i] = c;
					if (c > hi[i]) hi[i] = c;
				}
			}
		}
	}
	if (lo[0] > hi[0])
	{
		lo[0] = lo[1] = lo[2] = 0.0f;
		hi[0] = hi[1] = hi[2] = 0.0f;
	}

	float fRadius = 0.0f;
	for (uint32 i = 0; i < 3; i++)
	{
		const float a = (float)fabs(lo[i]), b = (float)fabs(hi[i]);
		const float mx = (a > b) ? a : b;
		fRadius += mx * mx;
	}
	w.F32((float)sqrt(fRadius));

	w.U32(0);                            // Num OBBs

	// Pieces
	w.U32(nEmit);
	for (uint32 p = 0; p < m.nPieces; p++)
	{
		const ABCV12Piece &pc = m.pPieces[p];

		if (!abcv12_PieceIsEmitted(pc))
			continue;

		w.Str(pc.szName[0] ? pc.szName : "Piece");
		w.U32(pc.nLODs);

		// N distances for N LODs, where ModelPiece::GetLODFromDist never reads the first.
		// ABC keeps them per model and LTB per piece, so every piece gets the same list.
		w.F32(0.0f);
		for (uint32 l = 0; l + 1 < pc.nLODs; l++)
			w.F32(l < m.nLODDists ? m.aLODDists[l] : 0.0f);

		w.U32(0);                        // Unused min LOD offset
		w.U32(0);                        // Unused max LOD offset

		// The piece's material index is its skin index: m_iTextures[n] indexes the instance's
		// m_pSkins[] directly, so NOLF's two-skin characters drew the head with the body's skin
		// when this was 0. A compiled Die Hard piece names it per LOD. Clamped to the skin array.
		for (uint32 l = 0; l < pc.nLODs; l++)
		{
			int32 iSkin = pc.pLODs[l].nSkinPlus1 ? (int32)pc.pLODs[l].nSkinPlus1 - 1
			                                     : (int32)pc.nMaterial;
			if (iSkin < 0 || iSkin >= MAX_MODEL_TEXTURES)
				iSkin = 0;

			w.U32(1);                    // m_nNumTextures
			w.I32(iSkin); w.I32(0); w.I32(0); w.I32(0);
			w.I32(0);                    // m_iRenderStyle
			w.U8(0);                     // m_nRenderPriority

			uint32 nUsed = 0;
			uint8  aUsed[256];
			if (pc.nVANodePlus1)
			{
				if (!abcv12_WriteVAObject(w, pc.pLODs[l], pc.nVANodePlus1 - 1, nUsed, aUsed))
					return false;
			}
			else if (!abcv12_WriteRenderObject(w, m, pc.pLODs[l], nUsed, aUsed))
				return false;

			// m_UsedNodeListSize is a uint8
			w.U8((uint8)nUsed);
			for (uint32 i = 0; i < nUsed; i++)
				w.U8(aUsed[i]);
		}
	}

	// Nodes, in pre-order like the file, each with its model-space bind transform
	for (uint32 n = 0; n < m.nNodes; n++)
	{
		w.Str(m.pNodes[n].szName);
		w.U16((uint16)n);
		// LT2's MNODE_ROTATIONONLY, the one bit LT2's TransformMaker reads. Without it a NormalRef pose built from an
		// animation whose keys move those nodes is not LT2's. Jupiter's bit 0 means something else, so the rest stay 0.
		w.U8((uint8)(m.pNodes[n].nFlags & MNODE_ROTATIONONLY));

		for (uint32 i = 0; i < 4; i++)
			for (uint32 j = 0; j < 4; j++)
				w.F32(m.pBindGlobals[n].m[i][j]);

		w.U32(m.pNodes[n].nChildren);
	}

	// Weight sets, in the same layout the ABC stores and Model::LoadWeightSets reads
	w.U32(m.nWeightSets);
	for (uint32 i = 0; i < m.nWeightSets; i++)
	{
		w.Str(m.pWeightSets[i].szName);
		w.U32(m.pWeightSets[i].nWeights);
		for (uint32 k = 0; k < m.pWeightSets[i].nWeights; k++)
			w.F32(m.pWeightSets[i].pWeights[k]);
	}

	// Child models. Entry 0 is the model itself and has no name; the rest are filenames
	// Jupiter loads through m_LoadChildFn, which brings them back through this converter
	w.U32(m.nChildren);
	for (uint32 i = 1; i < m.nChildren; i++)
		w.Str(m.pChildren[i].szName);

	// Animations
	w.U32(m.nAnims);
	for (uint32 a = 0; a < m.nAnims; a++)
	{
		const ABCV12Anim &an = m.pAnims[a];

		w.F32(an.vDims[0]); w.F32(an.vDims[1]); w.F32(an.vDims[2]);
		w.Str(an.szName);
		w.U32(0);                        // Compression: none

		// m_InterpolationMS is the cross-fade when switching to this animation. LT2 reads v12's interpolation time into it,
		// so LT2AnimTransition writes it through. Otherwise it is 0 as on the v6 path, which keeps every other game's models
		{
			w.U32(g_bLT2AnimTransition ? an.nInterpolationMS : 0);
		}
		w.U32(an.nKeyFrames);

		for (uint32 k = 0; k < an.nKeyFrames; k++)
		{
			w.U32(an.pKeys[k].nTime);
			w.Str(an.pKeys[k].szString);
		}

		for (uint32 n = 0; n < m.nNodes; n++)
		{
			const int32 iMP = abcv12_MorphPieceOfNode(m, n);
			if (iMP >= 0)
			{
				// A morph node: the flag, then one length-prefixed float3 list per keyframe in the
				// order UpdateVA indexes. Each position is the node's local at that keyframe applied
				// to the track's position, or to the stored one where the node is skeletal.
				const ABCV12LOD &L = m.pPieces[iMP].pLODs[0];
				const float *pMorph = (an.ppMorph && an.pMorphPiece[n] == (uint32)iMP)
				                      ? an.ppMorph[n] : LTNULL;
				w.U8(1);
				for (uint32 k = 0; k < an.nKeyFrames; k++)
				{
					LTMatrix M;
					abcv12_TrackLocal(an, n, k, M);
					w.U32(L.nVerts);
					for (uint32 v = 0; v < L.nVerts; v++)
					{
						const float *pv = pMorph ? pMorph + ((size_t)k * L.nVerts + v) * 3
						                         : L.pVerts[v].vPos;
						LTVector vIn(pv[0], pv[1], pv[2]), vOut;
						M.Apply(vIn, vOut);
						w.F32(vOut.x); w.F32(vOut.y); w.F32(vOut.z);
					}
				}
				continue;
			}

			w.U8(0);                     // Not a vertex animation

			for (uint32 k = 0; k < an.nKeyFrames; k++)
			{
				const float *p = an.pPos + ((size_t)n * an.nKeyFrames + k) * 3;
				w.F32(p[0]); w.F32(p[1]); w.F32(p[2]);
			}
			for (uint32 k = 0; k < an.nKeyFrames; k++)
			{
				const float *q = an.pQuat + ((size_t)n * an.nKeyFrames + k) * 4;
				w.F32(q[0]); w.F32(q[1]); w.F32(q[2]); w.F32(q[3]);
			}
		}
	}

	// Sockets, as Model::LoadSockets reads them: node index, name, rotation, position and scale.
	// ABC has no scale, and the identity is required because GetSocketTransform returns it as is.
	w.U32(m.nSockets);
	for (uint32 i = 0; i < m.nSockets; i++)
	{
		const ABCV12Socket &s = m.pSockets[i];

		w.U32(s.iNode);
		w.Str(s.szName);
		w.F32(s.vRot[0]); w.F32(s.vRot[1]); w.F32(s.vRot[2]); w.F32(s.vRot[3]);
		w.F32(s.vPos[0]); w.F32(s.vPos[1]); w.F32(s.vPos[2]);
		w.F32(1.0f); w.F32(1.0f); w.F32(1.0f);
	}

	// Animation bindings, one block per child model. Model::LoadAnimBindings reads one per child,
	// so the count must match the child count above
	for (uint32 i = 0; i < m.nChildren; i++)
	{
		const ABCV12Child &c = m.pChildren[i];

		w.U32(c.nBindings);
		for (uint32 j = 0; j < c.nBindings; j++)
		{
			const ABCV12Binding &b = c.pBindings[j];
			w.Str(b.szName);
			w.F32(b.vDims[0]);  w.F32(b.vDims[1]);  w.F32(b.vDims[2]);
			w.F32(b.vTrans[0]); w.F32(b.vTrans[1]); w.F32(b.vTrans[2]);
		}
	}

	return !w.Bad();
}


// Sockets. The engine refuses a socket whose node is out of range, so the reader does too
static bool abcv12_ParseSockets(const uint8 *pData, uint32 len, ABCV12Model &m)
{
	const uint32 off = abc_FindSection(pData, len, "Sockets");
	if (off == 0xFFFFFFFF)
		return true;                      // Optional

	CABCReader r(pData, len);
	r.SeekTo(off);

	const uint32 nSockets = r.U32();
	if (r.Bad() || nSockets > 4096)
		return false;
	if (nSockets == 0)
		return !r.Bad();

	LT_MEM_TRACK_ALLOC(m.pSockets = new ABCV12Socket[nSockets], LT_MEM_TYPE_MODEL);
	if (!m.pSockets)
		return false;
	memset(m.pSockets, 0, sizeof(ABCV12Socket) * nSockets);
	m.nSockets = nSockets;

	for (uint32 i = 0; i < nSockets; i++)
	{
		ABCV12Socket &s = m.pSockets[i];

		s.iNode = r.U32();
		r.Str(s.szName, sizeof(s.szName));

		s.vRot[0] = r.F32(); s.vRot[1] = r.F32();
		s.vRot[2] = r.F32(); s.vRot[3] = r.F32();
		s.vPos[0] = r.F32(); s.vPos[1] = r.F32(); s.vPos[2] = r.F32();

		if (r.Bad() || s.iNode >= m.nNodes)
			return false;
	}

	return !r.Bad();
}


// ChildModels and AnimBindings, read together because AnimBindings holds one count and array
// per child model. The transforms in ChildModels are kept for ChildInfo::m_pRelation.
static bool abcv12_ParseChildren(const uint8 *pData, uint32 len, ABCV12Model &m)
{
	const uint32 offC = abc_FindSection(pData, len, "ChildModels");
	if (offC == 0xFFFFFFFF)
		return false;

	CABCReader r(pData, len);
	r.SeekTo(offC);

	const uint32 nChildren = r.U32();
	// Jupiter requires at least the model itself and caps at MAX_CHILD_MODELS
	if (r.Bad() || nChildren == 0 || nChildren > MAX_CHILD_MODELS)
		return false;

	LT_MEM_TRACK_ALLOC(m.pChildren = new ABCV12Child[nChildren], LT_MEM_TYPE_MODEL);
	if (!m.pChildren)
		return false;
	memset(m.pChildren, 0, sizeof(ABCV12Child) * nChildren);
	m.nChildren = nChildren;

	LT_MEM_TRACK_ALLOC(m.pRelations = new float[(size_t)nChildren * m.nNodes * 7], LT_MEM_TYPE_MODEL);
	if (!m.pRelations)
		return false;

	for (uint32 i = 0; i < nChildren; i++)
	{
		if (i > 0)
			r.Str(m.pChildren[i].szName, sizeof(m.pChildren[i].szName));
		r.U32();                          // Build number
		for (uint32 k = 0; k < m.nNodes * 7; k++)
			m.pRelations[(size_t)i * m.nNodes * 7 + k] = r.F32();
		if (r.Bad())
			return false;
	}

	// The bindings
	const uint32 offB = abc_FindSection(pData, len, "AnimBindings");
	if (offB == 0xFFFFFFFF)
		return false;

	r.SeekTo(offB);

	for (uint32 i = 0; i < nChildren; i++)
	{
		ABCV12Child &c = m.pChildren[i];

		const uint32 n = r.U32();
		if (r.Bad() || n > 65535)
			return false;
		if (!n)
			continue;

		LT_MEM_TRACK_ALLOC(c.pBindings = new ABCV12Binding[n], LT_MEM_TYPE_MODEL);
		if (!c.pBindings)
			return false;
		memset(c.pBindings, 0, sizeof(ABCV12Binding) * n);
		c.nBindings = n;

		for (uint32 j = 0; j < n; j++)
		{
			ABCV12Binding &b = c.pBindings[j];
			r.Str(b.szName, sizeof(b.szName));
			b.vDims[0]  = r.F32(); b.vDims[1]  = r.F32(); b.vDims[2]  = r.F32();
			b.vTrans[0] = r.F32(); b.vTrans[1] = r.F32(); b.vTrans[2] = r.F32();
		}
		if (r.Bad())
			return false;
	}

	return !r.Bad();
}


// True for an ABC v12-family image. v6 has a "Geometry" section and v12 a "Pieces" section
static bool abcv12_IsV12Image(const uint8 *pData, uint32 len)
{
	return abc_FindSection(pData, len, "Pieces") != 0xFFFFFFFF;
}


// Entry points

bool abc_IsABCFilename(const char *pFilename)
{
	if (!pFilename)
		return false;

	const char *pExt = strrchr(pFilename, '.');
	return pExt && stricmp(pExt, ".abc") == 0;
}


bool abc_IsSectionedLTB(ILTStream *pStream)
{
	if (!pStream)
		return false;

	uint32 pos = 0;
	pStream->GetPos(&pos);
	uint8 a[11];
	const bool bYes = pStream->SeekTo(0) == LT_OK && pStream->Read(a, sizeof(a)) == LT_OK &&
	                  a[0] == 9 && a[1] == 0 && memcmp(a + 2, "LTBHeader", 9) == 0;
	pStream->SeekTo(pos);
	return bYes;
}


LTRESULT abc_BuildLTBImage(ILTStream *pStream, uint8 **ppImage, uint32 *pImageSize,
                           bool *pbLT2, float *pfGlobalRadius,
                           ABCPieceMaterial **ppMaterials, uint32 *pnMaterials, float **ppRelations)
{
	*ppImage = LTNULL;
	*pImageSize = 0;
	if (pfGlobalRadius)
		*pfGlobalRadius = -1.0f;
	if (ppMaterials)
		*ppMaterials = LTNULL;
	if (pnMaterials)
		*pnMaterials = 0;
	if (ppRelations)
		*ppRelations = LTNULL;
	if (pbLT2)
		*pbLT2 = false;

	if (!pStream)
		return LT_INVALIDPARAMS;

	uint32 len = 0;
	if (pStream->GetLen(&len) != LT_OK || len == 0)
		return LT_INVALIDDATA;

	uint8 *pFile = LTNULL;
	LT_MEM_TRACK_ALLOC(pFile = new uint8[len], LT_MEM_TYPE_MODEL);
	if (!pFile)
		return LT_OUTOFMEMORY;

	if (pStream->SeekTo(0) != LT_OK || pStream->Read(pFile, len) != LT_OK)
	{
		delete[] pFile;
		return LT_INVALIDDATA;
	}

	LTRESULT dResult = LT_INVALIDDATA;

	if (abcv12_IsV12Image(pFile, len))
	{
		if (pbLT2)
			*pbLT2 = true;
		ABCV12Model model;
		ABCV12Accum acc;
		memset(&acc, 0, sizeof(acc));

		if (abcv12_ParseHeader(pFile, len, model) &&
		    abcv12_ParseNodes(pFile, len, model) &&
		    abcv12_ParseAnyPieces(pFile, len, model, acc) &&
		    abcv12_ParseAnims(pFile, len, model) &&
		    abcv12_ParseSockets(pFile, len, model) &&
		    abcv12_ParseChildren(pFile, len, model))
		{
			abcv12_ResolveMorph(model);
			CLTBWriter w;
			if (abcv12_WriteLTB(model, w))
			{
				*ppImage = w.Detach(pImageSize);
				dResult = LT_OK;
				if (pfGlobalRadius)
					*pfGlobalRadius = model.fInternalRadius;
				if (ppRelations)
				{
					*ppRelations = model.pRelations;
					model.pRelations = LTNULL;
				}

				// The pieces' own materials in the image's piece order, when the file carries them
				uint32 nEmit = 0;
				bool bAnyMaterial = false;
				for (uint32 p = 0; p < model.nPieces; p++)
				{
					if (abcv12_PieceIsEmitted(model.pPieces[p]))
					{
						nEmit++;
						bAnyMaterial = bAnyMaterial || model.pPieces[p].bHasMaterial;
					}
				}
				if (ppMaterials && pnMaterials && bAnyMaterial && nEmit)
				{
					ABCPieceMaterial *pMats = LTNULL;
					LT_MEM_TRACK_ALLOC(pMats = new ABCPieceMaterial[nEmit], LT_MEM_TYPE_MODEL);
					if (pMats)
					{
						uint32 i = 0;
						for (uint32 p = 0; p < model.nPieces; p++)
						{
							if (abcv12_PieceIsEmitted(model.pPieces[p]))
								pMats[i++] = model.pPieces[p].mat;
						}
						*ppMaterials = pMats;
						*pnMaterials = nEmit;
					}
				}
			}
		}

		delete[] pFile;
		return dResult;
	}

	{
		ABCModel model;

		if (abc_ParseHeader(pFile, len, model) &&
		    abc_ParseGeometry(pFile, len, model) &&
		    abc_ParseNodes(pFile, len, model) &&
		    abc_ParseAnims(pFile, len, model) &&
		    abc_ComputeBindGlobals(model))
		{
			// Optional, and only meaningful once the animations exist
			abc_ParseAnimDims(pFile, len, model);

			CLTBWriter w;
			if (abc_WriteLTB(model, w))
			{
				*ppImage = w.Detach(pImageSize);
				dResult = LT_OK;
			}
		}
	}

	delete[] pFile;
	return dResult;
}


LTRESULT abc_CheckV12(ILTStream *pStream, ABCV12Stats *pStats)
{
	if (!pStream || !pStats)
		return LT_INVALIDPARAMS;

	memset(pStats, 0, sizeof(*pStats));

	uint32 len = 0;
	if (pStream->GetLen(&len) != LT_OK || len == 0)
		return LT_INVALIDDATA;

	uint8 *pFile = LTNULL;
	LT_MEM_TRACK_ALLOC(pFile = new uint8[len], LT_MEM_TYPE_MODEL);
	if (!pFile)
		return LT_OUTOFMEMORY;

	if (pStream->SeekTo(0) != LT_OK || pStream->Read(pFile, len) != LT_OK)
	{
		delete[] pFile;
		return LT_INVALIDDATA;
	}

	LTRESULT dResult = LT_INVALIDDATA;

	if (abcv12_IsV12Image(pFile, len))
	{
		ABCV12Model model;
		ABCV12Accum acc;
		memset(&acc, 0, sizeof(acc));

		if (abcv12_ParseHeader(pFile, len, model) &&
		    abcv12_ParseNodes(pFile, len, model) &&
		    abcv12_ParseAnyPieces(pFile, len, model, acc))
		{
			pStats->nOK          = acc.nOK;
			pStats->nOff         = acc.nOff;
			pStats->nOutOfRange  = acc.nOutOfRange;
			pStats->nDegenerate  = acc.nDegenerate;
			pStats->nOverCap     = acc.nOverCap;
			pStats->nMaxWeights  = acc.nMaxWeights;
			pStats->nZeroWeight  = acc.nZeroWeight;
			pStats->nVerts       = acc.nOK + acc.nOff + acc.nOutOfRange +
			                       acc.nDegenerate;
			pStats->nPieces      = model.nPieces;
			pStats->nNodes       = model.nNodes;
			pStats->nVersion     = model.nVersion;
			dResult = LT_OK;
		}
	}

	delete[] pFile;
	return dResult;
}
