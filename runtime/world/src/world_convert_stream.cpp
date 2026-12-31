// Engine important LithTech 1.0 and 2.x world loader elements

#include "bdefs.h"

#include "world_convert.h"
#include "genltstream.h"
#include "iltstream.h"
#include "iltlt2lightanims.h"

#include <string.h>
#include <stdio.h>

#include <map>
#include <string>
#include <vector>
#include "era_vars.h"


// A read only stream over the converted image, which it also owns.
// Release() frees the object as well as the buffer.
class CWorldV56Stream : public CGenLTStream
{
public:

	CWorldV56Stream(uint8 *pData, uint32 nLen) : m_pData(pData), m_nLen(nLen), m_nPos(0), m_Status(LT_OK) {}

	virtual void Release()
	{
		delete this;
	}

	virtual LTRESULT Read(void *pOut, uint32 size)
	{
		if (!m_pData || m_nPos + size > m_nLen || m_nPos + size < m_nPos)
		{
			memset(pOut, 0, size);
			m_Status = LT_ERROR;
			return LT_ERROR;
		}
		memcpy(pOut, m_pData + m_nPos, size);
		m_nPos += size;
		return LT_OK;
	}

	virtual LTRESULT Write(const void *, uint32) { return LT_ERROR; }
	virtual LTRESULT ErrorStatus() { return m_Status; }
	virtual LTRESULT GetPos(uint32 *pPos) { *pPos = m_nPos; return LT_OK; }
	virtual LTRESULT GetLen(uint32 *pLen) { *pLen = m_nLen; return LT_OK; }

	virtual LTRESULT SeekTo(uint32 offset)
	{
		if (offset > m_nLen)
		{
			m_Status = LT_ERROR;
			return LT_ERROR;
		}
		m_nPos = offset;
		return LT_OK;
	}

	// The source was a v66/v70 (LT2) world
	bool m_bLT2Source = false;

	// Its world models' PBlockTables
	std::vector<WorldV66ModelPBlocks> m_PBlocks;

	// Its world models' surface group words
	std::vector<WorldV56ModelGroups> m_SurfaceGroups;

	// LT2WorldPVS: which polygons each leaf draws
	WorldV66LeafPolies m_LeafPolies;

private:

	virtual ~CWorldV56Stream() { delete[] m_pData; }

	uint8 *m_pData;
	uint32 m_nLen;
	uint32 m_nPos;
	LTRESULT m_Status;
};


// A converted level that needs render-block splitting says so on the game console
static void V56Warn(const char *pszMessage, void * /*pUser*/)
{
	dsi_ConsolePrint("%s", pszMessage);
}


// Names already warned about during the current conversion.
// GetTexDims is called once per polygon, so each warning would otherwise print hundreds of times.
static std::vector<std::string> g_V56WarnedTextures;

static void V56WarnOnce(const char *pszName, const char *pszWhat)
{
	for (size_t i = 0; i < g_V56WarnedTextures.size(); ++i)
	{
		if (stricmp(g_V56WarnedTextures[i].c_str(), pszName) == 0) return;
	}
	g_V56WarnedTextures.push_back(pszName);

	char szMsg[512];
	snprintf(szMsg, sizeof(szMsg), "world_v56: %s for '%s' - surface UVs fall back to 128x128, so it "
			 "will be drawn at the wrong scale", pszWhat, pszName);
	V56Warn(szMsg, LTNULL);
}


// An LT1 world surface may name an animated sprite instead of a texture, returns frame 0's texture name.
// Jupiter normalises UVs once, so one frame has to be chosen and frame 0 is what LT1 binds at world load.
static bool V56SpriteFrame0(const char *pszSprite, char *pszOut, size_t nOut, WorldV56OpenFn pOpen)
{
	ILTStream *pStream = pOpen(pszSprite);
	if (!pStream) return false;

	uint32 nHead[5];
	uint16 nNameLen = 0;
	bool bOk = (pStream->Read(nHead, sizeof(nHead)) == LT_OK) && nHead[0] != 0;
	if (bOk) bOk = (pStream->Read(&nNameLen, sizeof(nNameLen)) == LT_OK);
	if (bOk) bOk = (nNameLen > 0 && (size_t)nNameLen < nOut);
	if (bOk) bOk = (pStream->Read(pszOut, nNameLen) == LT_OK);
	pStream->Release();

	if (!bOk) return false;
	pszOut[nNameLen] = '\0';
	return true;
}


// v56 stores surface texture axes in texel units, so the UV normalisation needs each texture's real size.
// A miss falls back to 128x128.
static bool V56TexDimsRead(const char *pszName, uint32 *pWidth, uint32 *pHeight, void *pUser)
{
	WorldV56OpenFn pOpen = (WorldV56OpenFn)pUser;
	if (!pOpen || !pszName || !pszName[0]) return false;

	// A sprite already carries .spr, and appending .dtx to it finds nothing
	char szPath[256];
	LTStrCpy(szPath, pszName, sizeof(szPath));

	size_t nLen = strlen(szPath);
	if (nLen >= 4 && stricmp(szPath + nLen - 4, ".spr") == 0)
	{
		char szFrame[256];
		if (!V56SpriteFrame0(szPath, szFrame, sizeof(szFrame), pOpen))
		{
			V56WarnOnce(szPath, "cannot read sprite");
			return false;
		}
		LTStrCpy(szPath, szFrame, sizeof(szPath));
		nLen = strlen(szPath);
	}

	if (nLen < 4 || stricmp(szPath + nLen - 4, ".dtx") != 0)
		LTStrCat(szPath, ".dtx", sizeof(szPath));

	ILTStream *pStream = pOpen(szPath);
	if (!pStream)
	{
		V56WarnOnce(szPath, "no such texture");
		return false;
	}

	// The start of the DTX header, as in dtxmgr.h
	struct
	{
		int32 m_nType;
		int32 m_nVersion;
		uint16 m_nWidth;
		uint16 m_nHeight;
		uint16 m_nMipmaps;
		uint16 m_nSections;
		int32 m_nFlags;
		int32 m_nUserFlags;
		uint8 m_Extra[12];
	} head;
	bool bOk = (pStream->Read(&head, sizeof(head)) == LT_OK);
	pStream->Release();

	if (!bOk || !head.m_nWidth || !head.m_nHeight)
	{
		V56WarnOnce(szPath, "unreadable texture header");
		return false;
	}

	// m_Extra[4] places the texture as if it were that many mipmaps smaller, so a 128 can stand in for a 64.
	// Only version -5 defines it. LithTech 1.0 textures carry stray values there.
	uint32 nShift = (head.m_nVersion == -5) ? LTMIN((uint32)head.m_Extra[4], (uint32)15) : 0;

	*pWidth = LTMAX((uint32)head.m_nWidth >> nShift, (uint32)1);
	*pHeight = LTMAX((uint32)head.m_nHeight >> nShift, (uint32)1);
	return true;
}


// One conversion's answers by name, misses included, because the size is asked once per polygon and each read opens the file
struct V56TexDimsAnswer
{
	bool m_bOk;
	uint32 m_nWidth;
	uint32 m_nHeight;
};
static std::map<std::string, V56TexDimsAnswer> g_V56TexDimsCache;

static bool V56TexDims(const char *pszName, uint32 *pWidth, uint32 *pHeight, void *pUser)
{
	if (!pUser || !pszName || !pszName[0]) return false;

	std::map<std::string, V56TexDimsAnswer>::iterator it = g_V56TexDimsCache.find(pszName);
	if (it == g_V56TexDimsCache.end())
	{
		V56TexDimsAnswer a;
		a.m_nWidth = a.m_nHeight = 0;
		a.m_bOk = V56TexDimsRead(pszName, &a.m_nWidth, &a.m_nHeight, pUser);
		it = g_V56TexDimsCache.insert(std::make_pair(std::string(pszName), a)).first;
	}
	if (!it->second.m_bOk) return false;
	*pWidth = it->second.m_nWidth;
	*pHeight = it->second.m_nHeight;
	return true;
}


// The light animation table of the last world loaded.
// Published after each conversion and cleared at the start of every load, so a v85 or v56 world leaves it empty.
class CLT2LightAnimTable : public ILTLT2LightAnims
{
public:
	declare_interface(CLT2LightAnimTable);

	CLT2LightAnimTable() : m_nSerial(0) {}

	virtual uint32 GetSerial() { return m_nSerial; }
	virtual uint32 GetCount() { return (uint32)m_Anims.size(); }
	virtual bool GetAnim(uint32 nIndex, const char **ppName, uint32 *pnFrames, bool *pbShadowMap)
	{
		if (nIndex >= m_Anims.size())
			return false;
		if (ppName) *ppName = m_Anims[nIndex].m_sName.c_str();
		if (pnFrames) *pnFrames = m_Anims[nIndex].m_nFrames;
		if (pbShadowMap) *pbShadowMap = m_Anims[nIndex].m_bShadowMap;
		return true;
	}

	void Publish(std::vector<WorldV66LightAnim> &anims)
	{
		m_Anims.swap(anims);
		++m_nSerial;
	}

private:
	uint32 m_nSerial;
	std::vector<WorldV66LightAnim> m_Anims;
};

define_interface(CLT2LightAnimTable, ILTLT2LightAnims);

static void PublishLightAnims(std::vector<WorldV66LightAnim> &anims)
{
	global_static_impl_instance_CLT2LightAnimTable_Default_.Publish(anims);
}


ILTStream *world_WrapStream(ILTStream *pSrc, WorldV56OpenFn pOpen)
{
	// Whatever this world is, the last one's light animations are not its
	{
		std::vector<WorldV66LightAnim> none;
		PublishLightAnims(none);
	}

	if (!pSrc) return LTNULL;

	g_V56WarnedTextures.clear();
	// Texture sizes are kept for one conversion, because a file may change between loads
	g_V56TexDimsCache.clear();

	uint32 nLen = 0;
	if (pSrc->GetLen(&nLen) != LT_OK || nLen < 4) return LTNULL;

	// Peek the version before reading the whole file.
	// LT1's 56, KISS's 127, and LT2's 66 and 70 are converted. Anything else, Jupiter's own 85 included, returns LTNULL and the engine's loader reads it directly.
	uint32 nVersion = 0;
	if (pSrc->SeekTo(0) != LT_OK) return LTNULL;
	if (pSrc->Read(&nVersion, 4) != LT_OK) return LTNULL;

	const bool bV56 = (nVersion == 56 || nVersion == 127);
	const bool bV66 = (nVersion == 66 || nVersion == 70);
	if (!bV56 && !bV66)
	{
		pSrc->SeekTo(0);
		return LTNULL;
	}

	uint8 *pRaw = new uint8[nLen];
	if (!pRaw) return LTNULL;

	bool bRead = (pSrc->SeekTo(0) == LT_OK) && (pSrc->Read(pRaw, nLen) == LT_OK);
	pSrc->SeekTo(0);
	if (!bRead)
	{
		delete[] pRaw;
		return LTNULL;
	}

	uint8 *pImage = LTNULL;
	uint32 nImageSize = 0;
	LTRESULT nResult = bV56
		? world_v56_BuildV85Image(pRaw, nLen, &pImage, &nImageSize, pOpen ? V56TexDims : LTNULL, (void *)pOpen, V56Warn, LTNULL,
			kWorldV56MaxBlockVerts, g_bLT1FilePlanes != 0)
		: world_v66_BuildV85Image(pRaw, nLen, &pImage, &nImageSize, pOpen ? V56TexDims : LTNULL, (void *)pOpen, V56Warn, LTNULL,
			kWorldV56MaxBlockVerts, g_bLT2_5ObjectLights != 0, g_bLT2AutoDeactivate != 0, g_bLT2_5NoLightGrid != 0,
			g_bLT2FilePlanes != 0);
	delete[] pRaw;

	if (nResult != LT_OK || !pImage)
	{
		dsi_ConsolePrint("world_v56: conversion of a v%u world failed (%d)", (unsigned)nVersion, (int)nResult);
		return LTNULL;
	}

	// The knob is read only here, so the log says whether it was set before the world loaded
	if (bV66)
		dsi_ConsolePrint("world_v56: converted a v%u world (%u -> %u bytes, LT2_5ObjectLights %d, LT2AutoDeactivate %d, LT2_5NoLightGrid %d, LT2FilePlanes %d)",
			(unsigned)nVersion, (unsigned)nLen, (unsigned)nImageSize, (int)(g_bLT2_5ObjectLights != 0), (int)(g_bLT2AutoDeactivate != 0),
			(int)(g_bLT2_5NoLightGrid != 0), (int)(g_bLT2FilePlanes != 0));
	else
		dsi_ConsolePrint("world_v56: converted a v%u world (%u -> %u bytes, LT1FilePlanes %d)", (unsigned)nVersion, (unsigned)nLen,
			(unsigned)nImageSize, (int)(g_bLT1FilePlanes != 0));

	{
		std::vector<WorldV66LightAnim> anims;
		world_v66_TakeLightAnims(anims);
		unsigned nSwitchable = 0;
		for (size_t i = 1; i < anims.size(); ++i)
			if (!anims[i].m_bShadowMap)
				++nSwitchable;
		if (anims.size() > 1)
			dsi_ConsolePrint("world_v56: %u light animations, %u switchable as light groups", (unsigned)anims.size(), nSwitchable);
		PublishLightAnims(anims);
	}

	CWorldV56Stream *pStream = new CWorldV56Stream(pImage, nImageSize);
	pStream->m_bLT2Source = bV66;
	world_v66_TakePBlocks(pStream->m_PBlocks);
	world_v56_TakeSurfaceGroups(pStream->m_SurfaceGroups);
	{
		// Taken either way, so nothing of it outlives the conversion
		WorldV66LeafPolies polies;
		world_v66_TakeLeafPolies(polies);
		if (g_bLT2WorldPVS)
			std::swap(pStream->m_LeafPolies, polies);
	}
	return pStream;
}

const WorldV66LeafPolies *world_v66_StreamLeafPolies(ILTStream *pStream)
{
	CWorldV56Stream *p = dynamic_cast<CWorldV56Stream *>(pStream);
	return (p && p->m_LeafPolies.m_LeafFirst.size() > 1) ? &p->m_LeafPolies : LTNULL;
}

bool world_v66_StreamIsLT2(ILTStream *pStream)
{
	CWorldV56Stream *p = dynamic_cast<CWorldV56Stream *>(pStream);
	return p && p->m_bLT2Source;
}

const WorldV66PBlocks *world_v66_StreamPBlocks(ILTStream *pStream, uint32 nOffset)
{
	CWorldV56Stream *p = dynamic_cast<CWorldV56Stream *>(pStream);
	if (!p) return LTNULL;
	for (size_t i = 0; i < p->m_PBlocks.size(); ++i)
	{
		if (p->m_PBlocks[i].m_nOffset == nOffset)
			return &p->m_PBlocks[i].m_PBlocks;
	}
	return LTNULL;
}

const uint16 *world_v56_StreamSurfaceGroups(ILTStream *pStream, uint32 nOffset, uint32 nCount)
{
	CWorldV56Stream *p = dynamic_cast<CWorldV56Stream *>(pStream);
	if (!p) return LTNULL;
	for (size_t i = 0; i < p->m_SurfaceGroups.size(); ++i)
	{
		const WorldV56ModelGroups &groups = p->m_SurfaceGroups[i];
		if (groups.m_nOffset == nOffset && groups.m_Groups.size() == nCount && nCount)
			return &groups.m_Groups[0];
	}
	return LTNULL;
}
