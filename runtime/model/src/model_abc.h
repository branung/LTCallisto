#ifndef __MODEL_ABC_H__
#define __MODEL_ABC_H__

// Runtime support for LithTech 1.0 models (ABC version 6)

// Model::Load requires a .ltb extension and an LTB_D3D_MODEL_FILE header,
// so the original .abc files are rejected before the geometry is even read.
// This reads ABC directly, so the engine can be pointed at an original install.

#ifndef __GENLTSTREAM_H__
#include "genltstream.h"
#endif

// A read-only stream over the converted image, which it also owns.
// Model::Load keeps one on the stack, so every exit path frees the buffer.
class CModelABCStream : public CGenLTStream
{
public:

	CModelABCStream() : m_pData(LTNULL), m_Len(0), m_Pos(0), m_Status(LT_OK) {}
	~CModelABCStream() { delete[] m_pData; }

	// Takes ownership of pData.
	void Init(uint8 *pData, uint32 len)
	{
		delete[] m_pData;
		m_pData = pData;
		m_Len = len;
		m_Pos = 0;
		m_Status = LT_OK;
	}

	bool IsInited() const { return m_pData != LTNULL; }

	virtual void Release() {}

	virtual LTRESULT Read(void *pOut, uint32 size)
	{
		if (!m_pData || m_Pos + size > m_Len)
		{
			memset(pOut, 0, size);
			m_Status = LT_ERROR;
			return LT_ERROR;
		}
		memcpy(pOut, m_pData + m_Pos, size);
		m_Pos += size;
		return LT_OK;
	}

	virtual LTRESULT Write(const void *, uint32)  { return LT_ERROR; }
	virtual LTRESULT ErrorStatus()                { return m_Status; }
	virtual LTRESULT GetPos(uint32 *pPos)         { *pPos = m_Pos; return LT_OK; }
	virtual LTRESULT GetLen(uint32 *pLen)         { *pLen = m_Len; return LT_OK; }

	virtual LTRESULT SeekTo(uint32 offset)
	{
		if (offset > m_Len)
		{
			m_Status = LT_ERROR;
			return LT_ERROR;
		}
		m_Pos = offset;
		return LT_OK;
	}

private:

	uint8    *m_pData;
	uint32    m_Len;
	uint32    m_Pos;
	LTRESULT  m_Status;
};

// True if the filename ends in .abc (case-insensitive).
bool abc_IsABCFilename(const char *pFilename);

// True if the stream begins with an "LTBHeader" section, the LTB container Die Hard and the
// other LT 2.5 licensees ship, which abc_BuildLTBImage reads. The stream's position is restored.
bool abc_IsSectionedLTB(ILTStream *pStream);

// What abc_CheckV12 reports, counted over vertices in every LOD of every piece
struct ABCV12Stats
{
	uint32  nVerts;         // Vertices examined
	uint32  nOK;            // Reconstructed from their own weights
	uint32  nOff;           // Missed the tolerance
	uint32  nOutOfRange;    // A weight named a node that doesn't exist
	uint32  nDegenerate;    // Accumulated w was zero
	uint32  nOverCap;       // More weights than Jupiter can blend
	uint32  nMaxWeights;    // Most weights on any one vertex
	uint32  nZeroWeight;    // v13 vertices with no weight (morph models), bound to node 0
	uint32  nPieces;
	uint32  nNodes;
	uint32  nVersion;
};

// Parses an ABC v12-family model and checks each vertex against the skinning identity.
// A test entry point that builds no LTB. Returns LT_INVALIDDATA if the image is not v12 or does not parse.
LTRESULT abc_CheckV12(ILTStream *pStream, ABCV12Stats *pStats);

// A compiled LT 2.5 piece's D3D material
struct ABCPieceMaterial
{
	float m_Diffuse[4];
	float m_Ambient[4];
	float m_Emissive[4];
	float m_Specular[4];
	float m_fPower;
};

// Reads an ABC v6 or v9-v13 model, or a sectioned LT 2.5 .ltb, and produces the equivalent LTB image.
// *pbLT2, when given, says whether the source was the LT2 family (v12 and on) rather than LT1's v6.
// *pfGlobalRadius, when given, gets an LT2 model's own radius from its header, or -1.
// *ppMaterials, when given, gets one material per image piece in image order, for a compiled LT 2.5 .ltb only.
// Every other model leaves it NULL. The caller delete[]s it.
// *ppRelations, when given, gets an LT2 model's ChildModels transforms, 7 floats for each node of
// each child model, in order. NULL for v6. The caller delete[]s it.
LTRESULT abc_BuildLTBImage(ILTStream *pStream, uint8 **ppImage, uint32 *pImageSize,
                           bool *pbLT2 = LTNULL, float *pfGlobalRadius = LTNULL,
                           ABCPieceMaterial **ppMaterials = LTNULL, uint32 *pnMaterials = LTNULL,
                           float **ppRelations = LTNULL);

#endif  // __MODEL_ABC_H__
