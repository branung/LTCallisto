// The v85 world image both readers convert into: the world models, the light grid, render blocks, the world tree and the vis tree

#include "world_convert_internal.h"

using namespace worldconv;

namespace worldconv {



class Writer
{
public:
	void U8(uint8 v) { m_Buf.push_back(v); }
	void U16(uint16 v) { Append(&v, 2); }
	void U32(uint32 v) { Append(&v, 4); }
	void I32(int32 v) { Append(&v, 4); }
	void F32(float v) { Append(&v, 4); }
	void V3(const float *p) { Append(p, 12); }
	void V3(float x, float y, float z) { float v[3] = {x, y, z}; Append(v, 12); }

	void Raw(const void *p, size_t n) { Append(p, n); }

	// CGenLTStream::ReadString: uint16 length then characters
	void LTString(const std::string &s)
	{
		U16((uint16)s.size());
		Append(s.data(), s.size());
	}

	void PatchU32(size_t nAt, uint32 v) { memcpy(&m_Buf[nAt], &v, 4); }

	size_t Size() const { return m_Buf.size(); }
	const uint8 *Data() const { return m_Buf.empty() ? NULL : &m_Buf[0]; }

private:
	void Append(const void *p, size_t n)
	{
		const uint8 *b = (const uint8 *)p;
		m_Buf.insert(m_Buf.end(), b, b + n);
	}

	std::vector<uint8> m_Buf;
};



// Appends a decimal unsigned without pulling in stdio
void AppendUInt(std::string &s, uint32 v)
{
	char szBuf[16];
	int n = 0;
	do { szBuf[n++] = (char)('0' + (v % 10)); v /= 10; } while (v && n < (int)sizeof(szBuf));
	while (n--) s += szBuf[n];
}

void PlaneFromPoints(const std::vector<const float *> &pts, float *pNormal, float *pDist)
{
	pNormal[0] = 0.0f; pNormal[1] = 1.0f; pNormal[2] = 0.0f;
	*pDist = 0.0f;
	if (pts.size() < 3) return;

	double nx = 0.0, ny = 0.0, nz = 0.0;
	size_t n = pts.size();
	for (size_t i = 0; i < n; ++i)
	{
		const float *a = pts[i];
		const float *b = pts[(i + 1) % n];
		nx += ((double)a[1] - (double)b[1]) * ((double)a[2] + (double)b[2]);
		ny += ((double)a[2] - (double)b[2]) * ((double)a[0] + (double)b[0]);
		nz += ((double)a[0] - (double)b[0]) * ((double)a[1] + (double)b[1]);
	}

	double mag = sqrt(nx * nx + ny * ny + nz * nz);
	if (mag < 1e-12) return;

	nx /= mag; ny /= mag; nz /= mag;
	pNormal[0] = (float)nx;
	pNormal[1] = (float)ny;
	pNormal[2] = (float)nz;
	*pDist = (float)(nx * pts[0][0] + ny * pts[0][1] + nz * pts[0][2]);
}


// Synthesised due to the v56 word in that position not being a bitfield
uint32 V85WorldInfoFlags(bool bRoot)
{
	return bRoot ? (kWifMainWorld | kWifPhysicsBsp) : kWifMoveable;
}


struct RenderVert
{
	float m_Pos[3];
	float m_U, m_V;
	uint32 m_Color;
};

// One polygon's lightmap
// In double until the block is atlased
struct PolyLM
{
	bool m_bHas;
	uint8 m_nW, m_nH;
	std::vector<uint8> m_Texels;	// RGB565
	std::vector<double> m_LU, m_LV;
	std::vector<WorldModel::LMAnimFrame> m_Anims; // v66 switchable lights, on the same texel grid

	PolyLM() : m_bHas(false), m_nW(0), m_nH(0) {}
};

// Synthesised occluders derived per block from the level's large opaque polygons
const double kMinOccluderArea = 4000.0;
// Off, since the engine's occluder is two sided and a one sided surface would leave holes from behind
const size_t kOccludersPerBlock = 0;


// A polygon's eligibility to be used as an occluder
// Decided once when the sections are built
struct PolyOcc
{
	bool m_bEligible;
	double m_Area;
	float m_Normal[3];
	float m_Dist;

	PolyOcc() : m_bEligible(false), m_Area(0.0), m_Dist(0.0)
	{
		m_Normal[0] = 0.0f; m_Normal[1] = 1.0f; m_Normal[2] = 0.0f;
	}
};


// Fills pOut if this polygon may be used as an occluder.
// The engine requires it to be convex, planar, and nondegenerate, 
// and the caller checks it draws opaque
void OccluderCandidate(const std::vector<const float *> &pts, PolyOcc *pOut)
{
	size_t n = pts.size();
	if (n < 3 || n > 255) return;

	double nx = 0.0, ny = 0.0, nz = 0.0;
	for (size_t i = 0; i < n; ++i)
	{
		const float *a = pts[i];
		const float *b = pts[(i + 1) % n];
		nx += ((double)a[1] - (double)b[1]) * ((double)a[2] + (double)b[2]);
		ny += ((double)a[2] - (double)b[2]) * ((double)a[0] + (double)b[0]);
		nz += ((double)a[0] - (double)b[0]) * ((double)a[1] + (double)b[1]);
	}

	double mag = sqrt(nx * nx + ny * ny + nz * nz);
	if (mag < 1e-12) return;

	double area = mag * 0.5;
	if (area < kMinOccluderArea) return;

	nx /= mag; ny /= mag; nz /= mag;

	// Convexity
	// Every corner must turn the same way about the face normal, skipping collinear corners
	int nSign = 0;
	for (size_t i = 0; i < n; ++i)
	{
		const float *a = pts[i];
		const float *b = pts[(i + 1) % n];
		const float *c = pts[(i + 2) % n];

		double e1[3], e2[3];
		for (int k = 0; k < 3; ++k)
		{
			e1[k] = (double)b[k] - (double)a[k];
			e2[k] = (double)c[k] - (double)b[k];
		}

		double cx = e1[1] * e2[2] - e1[2] * e2[1];
		double cy = e1[2] * e2[0] - e1[0] * e2[2];
		double cz = e1[0] * e2[1] - e1[1] * e2[0];
		double d = cx * nx + cy * ny + cz * nz;

		if (d > -1e-6 && d < 1e-6) continue;

		int sd = (d > 0.0) ? 1 : -1;
		if (nSign == 0) nSign = sd;
		else if (sd != nSign) return;
	}

	pOut->m_bEligible = true;
	pOut->m_Area = area;
	pOut->m_Normal[0] = (float)nx;
	pOut->m_Normal[1] = (float)ny;
	pOut->m_Normal[2] = (float)nz;
	pOut->m_Dist = (float)(nx * (double)pts[0][0] + ny * (double)pts[0][1] + nz * (double)pts[0][2]);
}


// A drawn polygon: its model's place in the list being drawn, then its index there.
// BuildLeafPolies turns it into a WorldV66LeafPolies number.
uint32 LocalPolyId(size_t nModel, size_t nPoly)
{
    return (nModel < 0xFFF && nPoly < 0x100000) ? (uint32)((nModel << 20) | nPoly)
                                                : kLeafPolyNone;
}

struct Section
{
	// Texture effect name synthesised from an LT1 surface effect (empty for none)
	std::string m_sEffectName;

	std::string m_sTexture;
	uint8 m_nShader;					// ePCShader_* code written to the section
	std::vector<RenderVert> m_Polys;	// Flattened with m_PolyStarts
	std::vector<uint32> m_PolyStarts;	// Index into m_Polys, plus a terminator
	std::vector<PolyLM> m_PolyLMs;		// Parallel to the polys
	std::vector<PolyOcc> m_PolyOcc;		// Parallel to the polys
	std::vector<uint32> m_PolyIds;		// Parallel to the polys, from LocalPolyId

	// Part of the section's key so every polygon in a section agrees about it
	bool m_bSkypan;

	Section() : m_nShader(0), m_bSkypan(false) {}
};


void GetTexDims(WorldV56TexDimsFn pFn, void *pUser, const std::string &sName, float *pW, float *pH)
{
	*pW = 128.0f;
	*pH = 128.0f;
	if (!pFn) return;

	uint32 w = 0, h = 0;
	if (pFn(sName.c_str(), &w, &h, pUser) && w && h)
	{
		*pW = (float)w;
		*pH = (float)h;
	}
}


// A SURF_SKY polygon
// Kept as a portal for ExtendSkyBounds
struct SkyPortal
{
	std::vector<float> m_Verts; // xyz per vertex
	float m_Normal[3];
	float m_Dist;
};

// Group a world model's polygons by texture and accumulate the bounds
void BuildSections(const std::vector<const WorldModel *> &models, WorldV56TexDimsFn pTexDims, void *pUser, 
	std::vector<Section> &out, float *pMin, float *pMax, std::vector<SkyPortal> *pSkyPortals)
{
	for (int k = 0; k < 3; ++k) { pMin[k] = 1e30f; pMax[k] = -1e30f; }

	std::map<std::string, size_t> index;

	for (size_t mi = 0; mi < models.size(); ++mi)
	{
		const WorldModel &m = *models[mi];

		// LT1 sorts a whole WorldModel into the blended list from polygon 0's flag alone.
		// A verdict of -1 keeps the per polygon reading.
		const int nLT1Translucent = m.m_nLT1Translucent;

		for (size_t pi = 0; pi < m.m_Polies.size(); ++pi)
		{
			const Poly &p = m.m_Polies[pi];
			if (p.m_nSurface >= m.m_Surfaces.size()) continue;
			const Surface &surf = m.m_Surfaces[p.m_nSurface];
			if (surf.m_nTexture >= m.m_Textures.size()) continue;
			const bool bTransparent = (nLT1Translucent < 0) ? ((surf.m_nFlags & kSurfTransparent) != 0) : (nLT1Translucent != 0);

			// A sky surface is a portal - not geometry. As such it is kept out of the drawn set
			if (surf.m_nFlags & kSurfSky)
			{
				if (pSkyPortals && p.m_Verts.size() >= 3)
				{
					std::vector<const float *> pts;
					pts.reserve(p.m_Verts.size());
					for (size_t vi = 0; vi < p.m_Verts.size(); ++vi)
					{
						uint32 nPoint = p.m_Verts[vi].m_nVert;
						if (nPoint < m.m_nPoints)
							pts.push_back(&m.m_Points[(size_t)nPoint * 3]);
					}
					if (pts.size() >= 3)
					{
						SkyPortal portal;
						portal.m_Verts.reserve(pts.size() * 3);
						for (size_t vi = 0; vi < pts.size(); ++vi)
						{
							portal.m_Verts.push_back(pts[vi][0]);
							portal.m_Verts.push_back(pts[vi][1]);
							portal.m_Verts.push_back(pts[vi][2]);
						}
						PlaneFromPoints(pts, portal.m_Normal, &portal.m_Dist);
						pSkyPortals->push_back(portal);
					}
				}
				continue;
			}

			// LT1 skips these! Drawing them puts placeholders on screen
			if (surf.m_nFlags & (kSurfInvisible | kSurfNonExistent)) continue;

			const std::string &sTex = m.m_Textures[surf.m_nTexture];
			float tw, th;
			GetTexDims(pTexDims, pUser, sTex, &tw, &th);

			std::vector<RenderVert> verts;
			verts.reserve(p.m_Verts.size());
			bool bOk = true;

			for (size_t vi = 0; vi < p.m_Verts.size(); ++vi)
			{
				uint32 nPoint = p.m_Verts[vi].m_nVert;
				if (nPoint >= m.m_nPoints) { bOk = false; break; }

				const float *V = &m.m_Points[(size_t)nPoint * 3];

				double d[3] = { (double)V[0] - (double)surf.m_O[0], (double)V[1] - (double)surf.m_O[1], (double)V[2] - (double)surf.m_O[2] };

				RenderVert rv;
				rv.m_Pos[0] = V[0]; rv.m_Pos[1] = V[1]; rv.m_Pos[2] = V[2];
				rv.m_U = (float)((d[0] * (double)surf.m_P[0] + d[1] * (double)surf.m_P[1] + d[2] * (double)surf.m_P[2]) / (double)tw);
				rv.m_V = (float)((d[0] * (double)surf.m_Q[0] + d[1] * (double)surf.m_Q[1] + d[2] * (double)surf.m_Q[2]) / (double)th);

				// The per vertex color is the level's baked lighting
				const uint8 *rgb = p.m_Verts[vi].m_RGB;
				rv.m_Color = ((uint32)rgb[0] << 16) | ((uint32)rgb[1] << 8) |
							  (uint32)rgb[2] | 0xFF000000u;

				verts.push_back(rv);
				for (int k = 0; k < 3; ++k)
				{
					if (V[k] < pMin[k]) pMin[k] = V[k];
					if (V[k] > pMax[k]) pMax[k] = V[k];
				}
			}

			if (!bOk || verts.size() < 3) continue;

			// A lightmapped polygon becomes two passes: a lightmap section with the atlased page and a texture section blended over it.
			// Transparent polygons are not lightmapped since the lightmap base under them would double blend.
			// A sky object is never lightmapped and shades from its vertex colors.
			PolyLM lm;
			if ((surf.m_nFlags & kSurfLightMap) && !bTransparent && !m.m_bSkyObject)
			{
				std::map<uint32, WorldModel::LMPage>::const_iterator itLM = m.m_Lightmaps.find((uint32)pi);
				if (itLM != m.m_Lightmaps.end() && itLM->second.m_nW >= 1 && itLM->second.m_nH >= 1 && !(m.m_dLMGrid > 0.0 && surf.m_bLMBasisMissing))
				{
					lm.m_bHas = true;
					lm.m_nW = itLM->second.m_nW;
					lm.m_nH = itLM->second.m_nH;
					lm.m_Texels = itLM->second.m_Texels;
					lm.m_Anims = itLM->second.m_Anims;
					lm.m_LU.reserve(verts.size());
					lm.m_LV.reserve(verts.size());
					const double dW = (double)lm.m_nW, dH = (double)lm.m_nH;
					for (size_t k = 0; k < verts.size(); ++k)
					{
						const float *V = verts[k].m_Pos;
						double d[3] = { (double)V[0] - (double)p.m_LMOrigin[0], (double)V[1] - (double)p.m_LMOrigin[1], (double)V[2] - (double)p.m_LMOrigin[2] };
						double lu, lv;
						if (m.m_dLMGrid > 0.0)
						{
							// LT2: dot(V - ref, U) / LMGridSize + 0.5
							lu = (d[0] * surf.m_LMUd[0] + d[1] * surf.m_LMUd[1] + d[2] * surf.m_LMUd[2]) / m.m_dLMGrid + 0.5;
							lv = (d[0] * surf.m_LMVd[0] + d[1] * surf.m_LMVd[1] + d[2] * surf.m_LMVd[2]) / m.m_dLMGrid + 0.5;
						}
						else
						{
							lu = (d[0] * (double)surf.m_LMU[0] + d[1] * (double)surf.m_LMU[1] + d[2] * (double)surf.m_LMU[2]) * 0.05 + 0.5;
							lv = (d[0] * (double)surf.m_LMV[0] + d[1] * (double)surf.m_LMV[1] + d[2] * (double)surf.m_LMV[2]) * 0.05 + 0.5;
						}
						// Clamped to the page, as the atlas puts another polygon's page right beside it
						if (lu < 0.0) lu = 0.0; else if (lu > dW) lu = dW;
						if (lv < 0.0) lv = 0.0; else if (lv > dH) lv = dH;
						lm.m_LU.push_back(lu);
						lm.m_LV.push_back(lv);
					}
				}
			}

			// LT1 draws a SURF_PANNINGSKY polygon as cloud * vertex color with the texture over it,
			// so it converts like a lightmapped surface with the pan texture standing in for the page.
			// SURF_LIGHTMAP wins where a surface has both, as LT1 tests it first.
			const bool bSkypan = ((surf.m_nFlags & kSurfPanningSky) != 0) && !lm.m_bHas && !bTransparent && !m.m_bSkyObject;

			// The shader is part of the section's key. As such glass and a wall sharing a texture do not merge
			uint8 nShader;
			if (bTransparent)
				nShader = kShaderGouraudTranslucent;
			else if (lm.m_bHas || bSkypan)
				nShader = kShaderLightmapTexture;
			else
				nShader = kShaderGouraud;

			// An LT1 Pan becomes a UV rate here cuz the rate is part of the section's key.
			// LT1 pans by moving the texture origin along P and Q, so shifting O by a*P moves u by -a*|P|^2 / tw.
			std::string sEffectName;
			if (!surf.m_sEffect.empty() && stricmp(surf.m_sEffect.c_str(), "Pan") == 0)
			{
				double uRate = 0.0, vRate = 0.0;
				if (!surf.m_sEffectParams.empty())
				{
					const char *pArg = surf.m_sEffectParams.c_str();
					uRate = atof(pArg);
					while (*pArg == ' ' || *pArg == 9) ++pArg;
					while (*pArg && *pArg != ' ' && *pArg != 9) ++pArg;
					while (*pArg == ' ' || *pArg == 9) ++pArg;
					if (*pArg) vRate = atof(pArg);
				}

				const double pLenSq = (double)surf.m_P[0]*surf.m_P[0] + (double)surf.m_P[1]*surf.m_P[1] + (double)surf.m_P[2]*surf.m_P[2];
				const double qLenSq = (double)surf.m_Q[0]*surf.m_Q[0] + (double)surf.m_Q[1]*surf.m_Q[1] + (double)surf.m_Q[2]*surf.m_Q[2];

				const double du = (tw > 0) ? -uRate * pLenSq / (double)tw : 0.0;
				const double dv = (th > 0) ? -vRate * qLenSq / (double)th : 0.0;

				if (du != 0.0 || dv != 0.0)
				{
					char szEffect[128];
					sprintf(szEffect, "@LT1Pan %.8f %.8f", du, dv);
					sEffectName = szEffect;
				}
			}
			// An LT1 Warble scales P by cos(a0) + 1.2 and Q by sin(a1) + 1.3, a0 from 0 and a1 from 0.5, each at its own
			// rate in radians per second. argv[0] is a <center> spec and the rates are argv[1] and argv[2].
			// LT1 never applies the center, so the scale is about the authored origin: a plain scale of the UVs, which needs
			// no texture size. Written even at zero rates, where the scale is static but not 1
			else if (!surf.m_sEffect.empty() && stricmp(surf.m_sEffect.c_str(), "Warble") == 0)
			{
				double rates[2] = { 0.0, 0.0 };
				const char *pArg = surf.m_sEffectParams.c_str();
				for (int nArg = 0; nArg < 3; ++nArg)
				{
					while (*pArg == ' ' || *pArg == 9) ++pArg;
					if (!*pArg)
						break;
					if (nArg > 0)
						rates[nArg - 1] = atof(pArg);
					while (*pArg && *pArg != ' ' && *pArg != 9) ++pArg;
				}

				char szEffect[128];
				sprintf(szEffect, "@LT1Warble %.8f %.8f", rates[0], rates[1]);
				sEffectName = szEffect;
			}

			// Key is texture name, shader code, and effect name in first encounter order.
			const char SEP = (char)1;
			std::string sKey = sTex;
			sKey += SEP;
			sKey += (char)nShader;
			sKey += SEP;
			sKey += sEffectName;
			sKey += SEP;
			sKey += (char)(bSkypan ? 1 : 0);

			std::map<std::string, size_t>::iterator it = index.find(sKey);
			size_t nSection;
			if (it == index.end())
			{
				nSection = out.size();
				index[sKey] = nSection;
				out.resize(nSection + 1);
				out[nSection].m_sTexture = sTex;
				out[nSection].m_nShader = nShader;
				out[nSection].m_sEffectName = sEffectName;
				out[nSection].m_bSkypan = bSkypan;
			}
			else
			{
				nSection = it->second;
			}

			Section &sec = out[nSection];
			sec.m_PolyStarts.push_back((uint32)sec.m_Polys.size());
			sec.m_Polys.insert(sec.m_Polys.end(), verts.begin(), verts.end());
			sec.m_PolyLMs.push_back(lm);
			sec.m_PolyIds.push_back(LocalPolyId(mi, pi));

			// An occluder is only built from a polygon the renderer draws opaque
			PolyOcc occ;
			if (nShader != kShaderGouraudTranslucent)
			{
				std::vector<const float *> opts;
				opts.reserve(verts.size());
				for (size_t k = 0; k < verts.size(); ++k)
					opts.push_back(verts[k].m_Pos);
				OccluderCandidate(opts, &occ);
			}
			sec.m_PolyOcc.push_back(occ);
		}
	}

	// Terminate each section's polygon index so each polygon's extent can be found without a stored length
	for (size_t i = 0; i < out.size(); ++i)
		out[i].m_PolyStarts.push_back((uint32)out[i].m_Polys.size());

	if (out.empty())
	{
		for (int k = 0; k < 3; ++k) { pMin[k] = -1.0f; pMax[k] = 1.0f; }
	}
}



struct SecLM
{
	uint32 m_nW, m_nH;
	std::vector<uint8> m_Data;
	SecLM() : m_nW(0), m_nH(0) {}
};

// A lightmapped polygon carried through block assembly to the atlas step
struct BlockLMPoly
{
	std::vector<RenderVert> m_Verts;
	PolyLM m_LM;
	uint32 m_nPolyId;
};

// One rectangle of one light group's share of a lightmap section, in the shape SRBLightGroup::SSubLM::Load reads:
// left, top, width, height, then the run coded intensities
struct BlockSubLM
{
	uint32 m_nLeft, m_nTop, m_nW, m_nH;
	std::vector<uint8> m_Data;
};

// A light group's sub-lightmaps in a block, by section index
struct BlockLightGroup
{
	std::map<uint32, std::vector<BlockSubLM> > m_Secs;
};

// A block's light groups are keyed by animation, frame and channel, so they come out in that order
uint32 LightGroupKey(uint32 nAnim, uint32 nFrame, uint32 nChannel)
{
	return (nAnim << 16) | (nFrame << 2) | nChannel;
}

// A sub-lightmap's intensities in the run code the renderer reads: a literal byte, or 0xFF, n, v for n + 1 texels of v.
// A run of two or more is always coded as a run, and so is a 0xFF texel, which can't be a literal.
void EncodeSubLM(const std::vector<uint8> &px, std::vector<uint8> &out)
{
	out.clear();
	size_t i = 0, n = px.size();
	while (i < n)
	{
		uint8 v = px[i];
		size_t j = i + 1;
		while (j < n && px[j] == v && j - i < 256)
			++j;
		size_t nRun = j - i;
		if (nRun >= 2 || v == 0xFF)
		{
			out.push_back(0xFF);
			out.push_back((uint8)(nRun - 1));
			out.push_back(v);
			i = j;
		}
		else
		{
			out.push_back(v);
			++i;
		}
	}
}

// A light group's per vertex intensities, which are all skips because LT2's animations touch only lightmaps.
// The renderer reads a 0 as a skip of the next byte's count plus one vertex, so each 0, n pair covers n + 1 vertices.
void EncodeVertexSkips(size_t nVerts, std::vector<uint8> &out)
{
	out.clear();
	while (nVerts > 0)
	{
		size_t c = nVerts < 256 ? nVerts : 256;
		out.push_back(0);
		out.push_back((uint8)(c - 1));
		nVerts -= c;
	}
}

struct BlockOccluder
{
	std::vector<float> m_Verts; // xyz triples
	float m_Normal[3];
	float m_Dist;
	uint32 m_nPolyId;
};

struct Block
{
	std::vector<RenderVert> m_Verts;
	std::vector<std::string> m_SecNames;
	std::vector<uint8> m_SecShaders;				// Parallel to m_SecNames
	std::vector<std::string> m_SecEffects;			// Parallel (empty = none)
	std::vector<std::vector<uint32> > m_SecTris;	// Triples (flattened)
	std::vector<std::vector<uint32> > m_SecTriIds;	// One LocalPolyId per triangle
	std::vector<SecLM> m_SecLMs;					// Parallel (empty = none)

	// Part of a section's key but never written. 
	// It's base pass is emitted as a section of its own as a result
	std::vector<uint8> m_SecSkypan;

	std::vector<BlockLMPoly> m_LMPolys; // Atlased after assembly
	std::map<uint32, BlockLightGroup> m_LightGroups; // LT2's switchable lights, by LightGroupKey

	// Copies of every SkyPan polygon in the block.
	// Turned into one kShaderSkypan section after assembly
	std::vector<std::vector<RenderVert> > m_SkypanPolys;
	std::vector<uint32>                m_SkypanIds;  // parallel to it
	std::vector<BlockOccluder> m_Occluders; // Chosen after assembly
	float m_Min[3], m_Max[3];

	// False for an interior block - has no geometry or bounds of its own
	bool m_bHasBounds;

	Block() : m_bHasBounds(false) {}
};

// Render block tree shape
// The vertex cost a leaf aims for, the leaf cap, and the ceiling the vertex budget may push to
const uint32 kBlockTargetVerts = 1024;
const uint32 kMaxTreeLeaves = 64;
const uint32 kHardTreeLeaves = 1024;

// World tree: Jupiter's object quadtree with one subdivide bit per node in preorder
const double kWorldTreeCellTarget = 1024.0;
const uint32 kMaxWorldTreeDepth = 6;

// The span is taken in double so both halves of the byte identical pair round alike
static uint32 WorldTreeDepth(const float bmin[3], const float bmax[3])
{
	double dx = (double)bmax[0] - (double)bmin[0];
	double dz = (double)bmax[2] - (double)bmin[2];
	double span = (dx > dz) ? dx : dz;
	uint32 depth = 0;
	while (depth < kMaxWorldTreeDepth && span > kWorldTreeCellTarget * (double)(1u << depth))
	{
		++depth;
	}
	return depth;
}

static void WorldTreeWalk(uint32 d, uint32 depth, std::vector<uint8> &bits)
{
	bool bSub = (d < depth);
	bits.push_back(bSub ? 1 : 0);
	if (bSub)
	{
		for (int i = 0; i < 4; ++i)
			WorldTreeWalk(d + 1, depth, bits);
	}
}

// LT1's compressed vis tree (the PVS)
// Built here as the prune reads a surface byte the v85 surface record cannot carry.

static const int32 kVisSolid = -2;	// child slot 0 terminates in -2
static const int32 kVisEmpty = -1;	// child slot 1 terminates in -1

struct VisNodeOut
{
	uint32 m_nBspNode;
	int32 m_Slot0, m_Slot1; // Vis node index.. or -1 for either sentinel
};

// Returns the visnode index for this BSP node, 
// -1 for a sentinel or -2 when pruned
static int32 BuildVisTree(const WorldModel &m, int32 nIdx, std::vector<VisNodeOut> &order)
{
	for (;;)
	{
		if (nIdx == kVisEmpty || nIdx == kVisSolid)
			return -1;
		if (nIdx < 0 || (size_t)nIdx >= m.m_Nodes.size())
			return -1;
		const Node &n = m.m_Nodes[nIdx];
		if (n.m_nPoly < m.m_Polies.size())
		{
			uint32 nSurf = m.m_Polies[n.m_nPoly].m_nSurface;
			if (nSurf < m.m_Surfaces.size() && m.m_Surfaces[nSurf].m_nVisPrune != 0)
				return -2; // prune: emit nothing, no recursion
		}
		if (n.m_nLeaf != 0xFFFF) // Carries a leaf -> always emitted
			break;
		if (n.m_Child1 == kVisEmpty)
			break;
		if (n.m_Child0 != kVisSolid)
			break;
		nIdx = n.m_Child1; // Collapse: descend, emit nothing
	}

	// Emitted in preorder, the order the bitstream is written against
	size_t nSelf = order.size();
	order.push_back(VisNodeOut());
	order[nSelf].m_nBspNode = (uint32)nIdx;
	order[nSelf].m_Slot0 = -1;
	order[nSelf].m_Slot1 = -1;

	const Node &n = m.m_Nodes[nIdx];
	int32 s0 = BuildVisTree(m, n.m_Child0, order);
	int32 s1 = BuildVisTree(m, n.m_Child1, order);
	order[nSelf].m_Slot0 = (s0 < 0) ? -1 : s0;
	order[nSelf].m_Slot1 = (s1 < 0) ? -1 : s1;
	return (int32)nSelf;
}

// LT2's vis tree: the VisBSP's own BSP, every real node, preorder, slot 0 before slot 1. No prune and no collapse
static int32 BuildVisTreeLT25(const WorldModel &m, std::vector<VisNodeOut> &order)
{
	const int32 nNodes = (int32)m.m_Nodes.size();
	std::vector<int32> byBsp(m.m_Nodes.size(), -1);
	std::vector<int32> stack;
	if (m.m_nRootNode >= 0 && m.m_nRootNode < nNodes)
		stack.push_back(m.m_nRootNode);
	while (!stack.empty())
	{
		int32 nIdx = stack.back();
		stack.pop_back();
		if (byBsp[nIdx] >= 0)
			continue;
		byBsp[nIdx] = (int32)order.size();
		VisNodeOut v;
		v.m_nBspNode = (uint32)nIdx;
		v.m_Slot0 = -1;
		v.m_Slot1 = -1;
		order.push_back(v);
		const Node &n = m.m_Nodes[nIdx];
		if (n.m_Child1 >= 0 && n.m_Child1 < nNodes)
			stack.push_back(n.m_Child1); // Popped after the whole of slot 0
		if (n.m_Child0 >= 0 && n.m_Child0 < nNodes)
			stack.push_back(n.m_Child0);
	}
	for (size_t i = 0; i < order.size(); ++i)
	{
		const Node &n = m.m_Nodes[order[i].m_nBspNode];
		if (n.m_Child0 >= 0 && n.m_Child0 < nNodes)
			order[i].m_Slot0 = byBsp[n.m_Child0];
		if (n.m_Child1 >= 0 && n.m_Child1 < nNodes)
			order[i].m_Slot1 = byBsp[n.m_Child1];
	}
	return order.empty() ? -1 : 0;
}

// Root index, node count, then 16 bytes per node in emission order
static void WriteVisTree(Writer &w, const WorldModel &m)
{
	std::vector<VisNodeOut> order;
	int32 nRoot = m.m_bLT25Vis ? BuildVisTreeLT25(m, order) : BuildVisTree(m, m.m_nRootNode, order);
	// The header is written even when the walk emitted nothing.
	// The loader already expects a tree to follow. Skipping it would misread the planes.
	w.I32(nRoot < 0 ? -1 : nRoot);
	w.U32((uint32)order.size());
	for (size_t i = 0; i < order.size(); ++i)
	{
		const VisNodeOut &v = order[i];
		w.U32(v.m_nBspNode);
		w.U16(v.m_nBspNode < m.m_Nodes.size() ? m.m_Nodes[v.m_nBspNode].m_nLeaf : (uint16)0xFFFF);
		w.U16(0);
		w.I32(v.m_Slot0);
		w.I32(v.m_Slot1);
	}
}

// Returns the node count and fills layout with the subdivide bits
static uint32 WorldTreeLayout(const float bmin[3], const float bmax[3], std::vector<uint8> &layout)
{
	std::vector<uint8> bits;
	WorldTreeWalk(0, WorldTreeDepth(bmin, bmax), bits);
	layout.assign((bits.size() + 7) / 8, 0);
	for (size_t i = 0; i < bits.size(); ++i)
	{
		if (bits[i])
			layout[i >> 3] |= (uint8)(1u << (i & 7));
	}
	return (uint32)bits.size();
}


// One polygon, as the spatial partition sees it
struct BlockPoly
{
	uint32 m_nSection;
	uint32 m_nPoly;
	uint32 m_nCost;
	double m_Centroid[3];
};


// Expand packed RGB565 texels to 3 bytes per pixel
void RGB565To888(const std::vector<uint8> &texels, std::vector<uint8> &out)
{
	out.clear();
	out.reserve((texels.size() / 2) * 3);
	for (size_t i = 0; i + 1 < texels.size(); i += 2)
	{
		uint32 v = (uint32)texels[i] | ((uint32)texels[i + 1] << 8);
		uint32 r = (v >> 11) & 0x1F;
		uint32 g = (v >> 5) & 0x3F;
		uint32 b = v & 0x1F;
		out.push_back((uint8)((r << 3) | (r >> 2)));
		out.push_back((uint8)((g << 2) | (g >> 4)));
		out.push_back((uint8)((b << 3) | (b >> 2)));
	}
}


// TGA-style RLE over 24-bit pixels, as DecompressLMData reads it.
// A tag byte's high bit means a run and its low 7 bits are the span length - 1 (capped at 128)
void CompressLM(const std::vector<uint8> &px, std::vector<uint8> &out)
{
	out.clear();
	size_t n = px.size() / 3;
	size_t i = 0;
	while (i < n)
	{
		const uint8 *p = &px[i * 3];
		if (i + 1 < n && memcmp(&px[(i + 1) * 3], p, 3) == 0)
		{
			size_t j = i;
			while (j < n && memcmp(&px[j * 3], p, 3) == 0 && j - i < 128)
				j++;
			out.push_back((uint8)(0x80 | (j - i - 1)));
			out.insert(out.end(), p, p + 3);
			i = j;
		}
		else
		{
			size_t j = i;
			while (j < n && j - i < 128 && !(j + 1 < n && memcmp(&px[j * 3], &px[(j + 1) * 3], 3) == 0))
				j++;
			out.push_back((uint8)(j - i - 1));
			out.insert(out.end(), &px[i * 3], &px[j * 3]);
			i = j;
		}
	}
}


uint32 NextPow2(uint32 v)
{
	uint32 n = 1;
	while (n < v) n *= 2;
	return n;
}


// Appends a block's base pass sections: 
// one lightmap section per atlased page, and one Skypan section if needed
void BuildBlockBasePassSections(Block &b)
{
	// Either kind of base pass is reason enough to run
	if (b.m_LMPolys.empty() && b.m_SkypanPolys.empty())
		return;

	struct Placement { size_t nPoly; uint32 nX, nY; };
	struct Page
	{
		std::vector<uint8> m_Canvas; // kLMPageW * kLMPageMaxH * 3
		uint32 m_nUsedH;
		std::vector<Placement> m_Placed;
	};

	std::vector<Page> pages;
	Page cur;
	bool bOpen = false;
	uint32 x = 0, y = 0, shelfH = 0;

	for (size_t i = 0; i < b.m_LMPolys.size(); ++i)
	{
		const PolyLM &lm = b.m_LMPolys[i].m_LM;
		uint32 w = lm.m_nW, h = lm.m_nH;
		if (!bOpen)
		{
			cur = Page();
			cur.m_Canvas.assign((size_t)kLMPageW * kLMPageMaxH * 3, 0);
			x = y = shelfH = 0;
			bOpen = true;
		}
		if (x + w > kLMPageW)
		{
			y += shelfH;
			x = 0;
			shelfH = 0;
		}
		if (y + h > kLMPageMaxH)
		{
			cur.m_nUsedH = y + shelfH;
			pages.push_back(cur);
			cur = Page();
			cur.m_Canvas.assign((size_t)kLMPageW * kLMPageMaxH * 3, 0);
			x = y = shelfH = 0;
		}
		// A v66 page arrives as RGB888 (w*h*3 bytes), and a v56 page as RGB565 (w*h*2)
		std::vector<uint8> rgb;
		if (lm.m_Texels.size() == (size_t)w * h * 3)
			rgb = lm.m_Texels;
		else
			RGB565To888(lm.m_Texels, rgb);
		for (uint32 row = 0; row < h; ++row)
		{
			size_t src = (size_t)row * w * 3;
			size_t dst = ((size_t)(y + row) * kLMPageW + x) * 3;
			if (src + w * 3 <= rgb.size())
				memcpy(&cur.m_Canvas[dst], &rgb[src], (size_t)w * 3);
		}
		Placement pl;
		pl.nPoly = i; pl.nX = x; pl.nY = y;
		cur.m_Placed.push_back(pl);
		x += w;
		if (h > shelfH) shelfH = h;
	}
	if (bOpen && !cur.m_Placed.empty())
	{
		cur.m_nUsedH = y + shelfH;
		pages.push_back(cur);
	}

	// The shader never samples the texture name, but the loader's missing-texture warning reads it
	std::string sName;
	for (size_t k = 0; k < b.m_SecShaders.size(); ++k)
	{
		if (b.m_SecShaders[k] == kShaderLightmapTexture)
		{
			sName = b.m_SecNames[k];
			break;
		}
	}

	for (size_t pg = 0; pg < pages.size(); ++pg)
	{
		Page &page = pages[pg];
		uint32 nPageH = NextPow2(page.m_nUsedH ? page.m_nUsedH : 1);
		if (nPageH > kLMPageMaxH) nPageH = kLMPageMaxH;

		std::vector<uint32> tris, triIds;
		for (size_t k = 0; k < page.m_Placed.size(); ++k)
		{
			const Placement &pl = page.m_Placed[k];
			const BlockLMPoly &lp = b.m_LMPolys[pl.nPoly];
			const PolyLM &lm = lp.m_LM;

			uint32 nBase = (uint32)b.m_Verts.size();
			for (size_t vi = 0; vi < lp.m_Verts.size(); ++vi)
			{
				RenderVert rv = lp.m_Verts[vi];
				// m_LU/m_LV are already in texels of the page. So only the placement is added.
				rv.m_U = (float)(((double)pl.nX + lm.m_LU[vi]) / (double)kLMPageW);
				rv.m_V = (float)(((double)pl.nY + lm.m_LV[vi]) / (double)nPageH);
				b.m_Verts.push_back(rv);
			}
			for (uint32 t = 1; t + 1 < (uint32)lp.m_Verts.size(); ++t)
			{
				triIds.push_back(lp.m_nPolyId);
				tris.push_back(nBase);
				tris.push_back(nBase + t);
				tris.push_back(nBase + t + 1);
			}
		}

		// The switchable lights on this page.
		// Each frame of each animation a placed polygon carries becomes three sub-lightmaps, one per channel,
		// on the rectangle its base texels occupy, for the section this page is about to become.
		const uint32 nSecIndex = (uint32)b.m_SecNames.size();
		for (size_t k = 0; k < page.m_Placed.size(); ++k)
		{
			const Placement &pl = page.m_Placed[k];
			const PolyLM &lm = b.m_LMPolys[pl.nPoly].m_LM;
			for (size_t fi = 0; fi < lm.m_Anims.size(); ++fi)
			{
				const WorldModel::LMAnimFrame &fr = lm.m_Anims[fi];
				const size_t nTexels = (size_t)lm.m_nW * lm.m_nH;
				if (fr.m_RGB.size() != nTexels * 3)
					continue;
				for (uint32 ch = 0; ch < 3; ++ch)
				{
					std::vector<uint8> px(nTexels);
					for (size_t t = 0; t < nTexels; ++t)
						px[t] = fr.m_RGB[t * 3 + ch];
					BlockSubLM sub;
					sub.m_nLeft = pl.nX;
					sub.m_nTop = pl.nY;
					sub.m_nW = lm.m_nW;
					sub.m_nH = lm.m_nH;
					EncodeSubLM(px, sub.m_Data);
					b.m_LightGroups[LightGroupKey(fr.m_nAnim, fr.m_nFrame, ch)].m_Secs[nSecIndex].push_back(sub);
				}
			}
		}

		std::vector<uint8> canvas(page.m_Canvas.begin(), page.m_Canvas.begin() + (size_t)nPageH * kLMPageW * 3);
		SecLM out;
		out.m_nW = kLMPageW;
		out.m_nH = nPageH;
		CompressLM(canvas, out.m_Data);

		b.m_SecNames.push_back(sName);
		b.m_SecShaders.push_back(kShaderLightmap);
		b.m_SecEffects.push_back(std::string()); // Lightmap pass never pans
		b.m_SecSkypan.push_back(0);
		b.m_SecTris.push_back(tris);
		b.m_SecTriIds.push_back(triIds);
		b.m_SecLMs.push_back(out);
	}

	// The sky shadow pan's base pass: one section per block with copies of every SkyPan polygon.
	// The base UV carries the world X and Z unscaled, and the renderer applies LT1's divide and scroll as a texture transform.
	if (!b.m_SkypanPolys.empty())
	{
		std::vector<uint32> tris, triIds;
		for (size_t k = 0; k < b.m_SkypanPolys.size(); ++k)
		{
			const std::vector<RenderVert> &pv = b.m_SkypanPolys[k];
			uint32 nBase = (uint32)b.m_Verts.size();
			for (size_t vi = 0; vi < pv.size(); ++vi)
			{
				RenderVert rv = pv[vi];
				rv.m_U = rv.m_Pos[0];
				rv.m_V = rv.m_Pos[2];
				b.m_Verts.push_back(rv);
			}
			for (uint32 t = 1; t + 1 < (uint32)pv.size(); ++t)
			{
				triIds.push_back(b.m_SkypanIds[k]);
				tris.push_back(nBase);
				tris.push_back(nBase + t);
				tris.push_back(nBase + t + 1);
			}
		}

		std::string sPanName;
		for (size_t k = 0; k < b.m_SecShaders.size(); ++k)
		{
			if (b.m_SecShaders[k] == kShaderLightmapTexture)
			{
				sPanName = b.m_SecNames[k];
				break;
			}
		}

		b.m_SecNames.push_back(sPanName);
		b.m_SecShaders.push_back(kShaderSkypan);
		b.m_SecEffects.push_back(std::string());	// The pan is the effect
		b.m_SecSkypan.push_back(0);					// Identity only (not reread)
		b.m_SecTris.push_back(tris);
		b.m_SecTriIds.push_back(triIds);
		b.m_SecLMs.push_back(SecLM());
	}
}


// Children of a block, in the heap layout the tree uses
void BlockChildren(size_t nIndex, size_t nCount, size_t *pKids, size_t *pNumKids)
{
	*pNumKids = 0;
	size_t a = nIndex * 2 + 1;
	size_t b = nIndex * 2 + 2;
	if (a < nCount) pKids[(*pNumKids)++] = a;
	if (b < nCount) pKids[(*pNumKids)++] = b;
}


// Bounds covering a block and everything beneath it.
// A block is drawn only if every ancestor's bounds pass the frustum test.
bool SubtreeBounds(size_t nIndex, const std::vector<Block> &blocks, float *pMin, float *pMax)
{
	bool bAny = blocks[nIndex].m_bHasBounds;
	if (bAny)
	{
		for (int k = 0; k < 3; ++k)
		{
			pMin[k] = blocks[nIndex].m_Min[k];
			pMax[k] = blocks[nIndex].m_Max[k];
		}
	}

	size_t kids[2], nKids;
	BlockChildren(nIndex, blocks.size(), kids, &nKids);
	for (size_t i = 0; i < nKids; ++i)
	{
		float cmin[3], cmax[3];
		if (!SubtreeBounds(kids[i], blocks, cmin, cmax))
			continue;

		if (!bAny)
		{
			for (int k = 0; k < 3; ++k) { pMin[k] = cmin[k]; pMax[k] = cmax[k]; }
			bAny = true;
			continue;
		}

		for (int k = 0; k < 3; ++k)
		{
			if (cmin[k] < pMin[k]) pMin[k] = cmin[k];
			if (cmax[k] > pMax[k]) pMax[k] = cmax[k];
		}
	}

	return bAny;
}


// Order polygon indices by centroid along one axis (ties broken by the index so the order is total)
struct CentroidLess
{
	const std::vector<BlockPoly> *m_pItems;
	int m_nAxis;

	bool operator()(uint32 a, uint32 b) const
	{
		const double ca = (*m_pItems)[a].m_Centroid[m_nAxis];
		const double cb = (*m_pItems)[b].m_Centroid[m_nAxis];
		if (ca < cb) return true;
		if (cb < ca) return false;
		return a < b;
	}
};

void SortByCentroid(std::vector<uint32> &order, const std::vector<BlockPoly> &items, int nAxis)
{
	CentroidLess cmp;
	cmp.m_pItems = &items;
	cmp.m_nAxis = nAxis;
	std::sort(order.begin(), order.end(), cmp);
}


// Orders occluder candidates by descending area (ties broken by encounter order)
struct OccAreaGreater
{
	const std::vector<double> *m_pArea;

	bool operator()(size_t a, size_t b) const
	{
		const double aa = (*m_pArea)[a];
		const double ab = (*m_pArea)[b];
		if (aa > ab) return true;
		if (ab > aa) return false;
		return a < b;
	}
};


// Split one group of polygon indices in two where half the vertex cost along the longest axis has been passed
void SplitGroup(const std::vector<BlockPoly> &items, const std::vector<uint32> &idxs, std::vector<uint32> &outA, std::vector<uint32> &outB)
{
	outA.clear();
	outB.clear();

	if (idxs.size() < 2)
	{
		outA = idxs;
		return;
	}

	double lo[3], hi[3];
	for (int k = 0; k < 3; ++k) { lo[k] = 1e30; hi[k] = -1e30; }
	for (size_t i = 0; i < idxs.size(); ++i)
	{
		const double *c = items[idxs[i]].m_Centroid;
		for (int k = 0; k < 3; ++k)
		{
			if (c[k] < lo[k]) lo[k] = c[k];
			if (c[k] > hi[k]) hi[k] = c[k];
		}
	}

	int axis = 0;
	double best = hi[0] - lo[0];
	for (int k = 1; k < 3; ++k)
	{
		if ((hi[k] - lo[k]) > best) { best = hi[k] - lo[k]; axis = k; }
	}

	std::vector<uint32> order(idxs);
	SortByCentroid(order, items, axis);

	uint32 nTotal = 0;
	for (size_t i = 0; i < order.size(); ++i)
		nTotal += items[order[i]].m_nCost;

	uint32 nHalf = nTotal / 2;
	uint32 nAcc = 0;
	size_t nCut = 0;
	for (size_t i = 0; i < order.size(); ++i)
	{
		nAcc += items[order[i]].m_nCost;
		if (nAcc > nHalf) { nCut = i + 1; break; }
	}

	// Recursion avoidence
	if (nCut < 1) nCut = 1;
	if (nCut >= order.size()) nCut = order.size() - 1;

	outA.assign(order.begin(), order.begin() + nCut);
	outB.assign(order.begin() + nCut, order.end());
}


// How many leaves to aim for, as a power of two
uint32 TreeLeaves(uint32 nTotalCost, uint32 nMaxBlockVerts)
{
	uint32 nLeaves = 1;
	while (nLeaves < kMaxTreeLeaves && (nTotalCost / nLeaves) > kBlockTargetVerts)
		nLeaves *= 2;
	// The vertex budget always wins over the target
	while ((nTotalCost / nLeaves) > nMaxBlockVerts && nLeaves < kHardTreeLeaves)
		nLeaves *= 2;
	return nLeaves;
}


// Serialise one CD3D_RenderWorld:
// Its blocks, then its nested world models
// pTriIds and pOccIds take each written triangle's and occluder's LocalPolyId, in the order CD3D_RenderWorld::Load reads them.
void EmitRenderWorld(Writer &w, const std::vector<const WorldModel *> &models, const std::vector<const WorldModel *> &nested, WorldV56TexDimsFn pTexDims, void *pUser, WorldV56WarnFn pWarn, void *pWarnUser, uint32 nMaxBlockVerts, const char *pszLabel, std::vector<uint32> *pTriIds = NULL, std::vector<uint32> *pOccIds = NULL)
{
	std::vector<Section> sections;
	std::vector<SkyPortal> skyPortals;
	float worldMin[3], worldMax[3];
	BuildSections(models, pTexDims, pUser, sections, worldMin, worldMax, &skyPortals);

	// Partition the polygons into a tree of render blocks laid out as a binary heap with children at 2i+1 and 2i+2.
	// The split is spatial so each block's bounds can reject its subtree, and only the leaves carry geometry.
	std::vector<Block> blocks;
	{
		std::vector<BlockPoly> items;
		for (size_t si = 0; si < sections.size(); ++si)
		{
			const Section &sec = sections[si];
			for (size_t pi = 0; pi + 1 < sec.m_PolyStarts.size(); ++pi)
			{
				uint32 nStart = sec.m_PolyStarts[pi];
				uint32 nEnd = sec.m_PolyStarts[pi + 1];
				uint32 nCount = nEnd - nStart;
				if (nCount < 3) continue;

				// A lightmapped polygon's vertices are emitted once per pass, so it costs double
				const PolyLM &lm = sec.m_PolyLMs[pi];

				BlockPoly bp;
				bp.m_nSection = (uint32)si;
				bp.m_nPoly = (uint32)pi;
				bp.m_nCost = nCount * (lm.m_bHas ? 2 : 1);

				double c[3] = { 0.0, 0.0, 0.0 };
				for (uint32 k = 0; k < nCount; ++k)
				{
					const RenderVert &rv = sec.m_Polys[nStart + k];
					for (int a = 0; a < 3; ++a)
						c[a] += (double)rv.m_Pos[a];
				}
				for (int a = 0; a < 3; ++a)
					bp.m_Centroid[a] = c[a] / (double)nCount;

				items.push_back(bp);
			}
		}

		uint32 nTotal = 0;
		for (size_t i = 0; i < items.size(); ++i)
			nTotal += items[i].m_nCost;

		uint32 nLeaves = items.empty() ? 1 : TreeLeaves(nTotal, nMaxBlockVerts);

		// A complete tree with nLeaves leaves has 2*nLeaves-1 nodes, and the leaves come last
		size_t nCount = (size_t)nLeaves * 2 - 1;
		std::vector<std::vector<uint32> > groups(nCount);

		groups[0].reserve(items.size());
		for (size_t i = 0; i < items.size(); ++i)
			groups[0].push_back((uint32)i);

		for (size_t i = 0; i + 1 < (size_t)nLeaves; ++i)
		{
			std::vector<uint32> a, b;
			SplitGroup(items, groups[i], a, b);
			groups[i * 2 + 1].swap(a);
			groups[i * 2 + 2].swap(b);
			groups[i].clear(); // Interior blocks carry no geometry
		}

		blocks.resize(nCount);
		for (size_t bi = 0; bi < nCount; ++bi)
		{
			Block &cur = blocks[bi];
			const std::vector<uint32> &g = groups[bi];

			// The vertex array is laid out section by section, so the first pass buckets polygons by section
			std::vector<std::vector<uint32> > secPolys;
			for (size_t gi = 0; gi < g.size(); ++gi)
			{
				const BlockPoly &bp = items[g[gi]];
				const Section &sec = sections[bp.m_nSection];

				// Texture, shader, and effect are the section's key, 
				// so that translucent and opaque sections stay apart
				bool bFound = false;
				size_t nSec = 0;
				for (size_t k = 0; k < cur.m_SecNames.size(); ++k)
				{
					if (cur.m_SecNames[k] == sec.m_sTexture && cur.m_SecShaders[k] == sec.m_nShader && cur.m_SecEffects[k] == sec.m_sEffectName && cur.m_SecSkypan[k] == (sec.m_bSkypan ? 1 : 0))
					{
						bFound = true;
						nSec = k;
						break;
					}
				}
				if (!bFound)
				{
					nSec = cur.m_SecNames.size();
					cur.m_SecNames.push_back(sec.m_sTexture);
					cur.m_SecEffects.push_back(sec.m_sEffectName);
					cur.m_SecShaders.push_back(sec.m_nShader);
					cur.m_SecSkypan.push_back(sec.m_bSkypan ? 1 : 0);
					cur.m_SecTris.resize(cur.m_SecTris.size() + 1);
					cur.m_SecTriIds.resize(cur.m_SecTriIds.size() + 1);
					secPolys.resize(secPolys.size() + 1);
				}
				secPolys[nSec].push_back(g[gi]);
			}

			// Second pass: emit each section's polygons together, 
			// collecting occluder candidates in the same order
			std::vector<size_t> occOrder; // index into items
			std::vector<double> occArea;
			for (size_t nSec = 0; nSec < secPolys.size(); ++nSec)
			{
				for (size_t k2 = 0; k2 < secPolys[nSec].size(); ++k2)
				{
					const BlockPoly &bp = items[secPolys[nSec][k2]];
					const Section &sec = sections[bp.m_nSection];

					uint32 nStart = sec.m_PolyStarts[bp.m_nPoly];
					uint32 nEnd = sec.m_PolyStarts[bp.m_nPoly + 1];
					uint32 nCount2 = nEnd - nStart;
					const PolyLM &lm = sec.m_PolyLMs[bp.m_nPoly];

					const PolyOcc &po = sec.m_PolyOcc[bp.m_nPoly];
					if (po.m_bEligible)
					{
						occOrder.push_back(secPolys[nSec][k2]);
						occArea.push_back(po.m_Area);
					}

					uint32 nBase = (uint32)cur.m_Verts.size();
					for (uint32 k = 0; k < nCount2; ++k)
						cur.m_Verts.push_back(sec.m_Polys[nStart + k]);

					for (uint32 k = 1; k + 1 < nCount2; ++k)
					{
						cur.m_SecTriIds[nSec].push_back(sec.m_PolyIds[bp.m_nPoly]);
						cur.m_SecTris[nSec].push_back(nBase);
						cur.m_SecTris[nSec].push_back(nBase + k);
						cur.m_SecTris[nSec].push_back(nBase + k + 1);
					}

					if (lm.m_bHas)
					{
						cur.m_LMPolys.resize(cur.m_LMPolys.size() + 1);
						BlockLMPoly &lp = cur.m_LMPolys.back();
						lp.m_Verts.assign(sec.m_Polys.begin() + nStart, sec.m_Polys.begin() + nEnd);
						lp.m_LM = lm;
						lp.m_nPolyId = sec.m_PolyIds[bp.m_nPoly];
					}

					if (sec.m_bSkypan)
					{
						cur.m_SkypanIds.push_back(sec.m_PolyIds[bp.m_nPoly]);
						cur.m_SkypanPolys.resize(cur.m_SkypanPolys.size() + 1);
						cur.m_SkypanPolys.back().assign( sec.m_Polys.begin() + nStart, sec.m_Polys.begin() + nEnd);
					}
				}
			}

			{
				std::vector<size_t> pick(occOrder.size());
				for (size_t i = 0; i < pick.size(); ++i) pick[i] = i;

				OccAreaGreater cmp;
				cmp.m_pArea = &occArea;
				std::sort(pick.begin(), pick.end(), cmp);

				size_t nTake = pick.size();
				if (nTake > kOccludersPerBlock) nTake = kOccludersPerBlock;

				for (size_t i = 0; i < nTake; ++i)
				{
					const BlockPoly &bp = items[occOrder[pick[i]]];
					const Section &sec = sections[bp.m_nSection];
					const PolyOcc &po = sec.m_PolyOcc[bp.m_nPoly];

					uint32 nStart = sec.m_PolyStarts[bp.m_nPoly];
					uint32 nEnd = sec.m_PolyStarts[bp.m_nPoly + 1];

					cur.m_Occluders.resize(cur.m_Occluders.size() + 1);
					BlockOccluder &bo = cur.m_Occluders.back();
					for (uint32 v = nStart; v < nEnd; ++v)
					{
						bo.m_Verts.push_back(sec.m_Polys[v].m_Pos[0]);
						bo.m_Verts.push_back(sec.m_Polys[v].m_Pos[1]);
						bo.m_Verts.push_back(sec.m_Polys[v].m_Pos[2]);
					}
					for (int k = 0; k < 3; ++k) bo.m_Normal[k] = po.m_Normal[k];
					bo.m_Dist = po.m_Dist;
					bo.m_nPolyId = sec.m_PolyIds[bp.m_nPoly];
				}
			}
		}
	}

	// Drop sections that produced no triangles, which would trip the engine's assert and compute each block's bounds.
	// Blocks with no sections are kept since dropping them would renumber the heap.
	{
		bool bAnySections = false;

		for (size_t i = 0; i < blocks.size(); ++i)
		{
			Block &b = blocks[i];

			std::vector<std::string> names;
			std::vector<std::string> effects;
			std::vector<uint8> shaders;
			std::vector<uint8> skypan;
			std::vector<std::vector<uint32> > tris, triIds;
			for (size_t k = 0; k < b.m_SecNames.size(); ++k)
			{
				if (b.m_SecTris[k].empty()) continue;
				names.push_back(b.m_SecNames[k]);
				effects.push_back(b.m_SecEffects[k]);
				shaders.push_back(b.m_SecShaders[k]);
				skypan.push_back(b.m_SecSkypan[k]);
				tris.push_back(b.m_SecTris[k]);
				triIds.push_back(b.m_SecTriIds[k]);
			}

			b.m_SecNames = names;
			b.m_SecEffects = effects;
			b.m_SecShaders = shaders;
			b.m_SecSkypan = skypan; // Stays parallel - nothing reads it past here
			b.m_SecTris = tris;
			b.m_SecTriIds = triIds;

			if (!names.empty())
				bAnySections = true;

			// Texture sections carry no page. The atlas step appends the lightmap sections.
			b.m_SecLMs.assign(b.m_SecNames.size(), SecLM());
			BuildBlockBasePassSections(b);

			b.m_bHasBounds = !b.m_Verts.empty();
			for (int k = 0; k < 3; ++k) { b.m_Min[k] = 1e30f; b.m_Max[k] = -1e30f; }
			for (size_t v = 0; v < b.m_Verts.size(); ++v)
			{
				for (int k = 0; k < 3; ++k)
				{
					if (b.m_Verts[v].m_Pos[k] < b.m_Min[k]) b.m_Min[k] = b.m_Verts[v].m_Pos[k];
					if (b.m_Verts[v].m_Pos[k] > b.m_Max[k]) b.m_Max[k] = b.m_Verts[v].m_Pos[k];
				}
			}
		}

		// A render world with no drawn geometry emits no blocks
		if (!bAnySections)
			blocks.clear();
	}

	if (pWarn)
	{
		for (size_t i = 0; i < blocks.size(); ++i)
		{
			if (blocks[i].m_Verts.size() <= nMaxBlockVerts) continue;
			std::string sMsg = "world_v56: ";
			sMsg += (pszLabel && pszLabel[0]) ? pszLabel : "root";
			sMsg += " block still holds ";
			AppendUInt(sMsg, (uint32)blocks[i].m_Verts.size());
			sMsg += " verts after splitting - a single polygon cannot be divided";
			pWarn(sMsg.c_str(), pWarnUser);
		}
	}

	// uint32 count, then per portal: uint8 vert count, the verts, and the plane
	struct PortalWriter
	{
		static void Write(Writer &w, const std::vector<SkyPortal> &portals)
		{
			w.U32((uint32)portals.size());
			for (size_t i = 0; i < portals.size(); ++i)
			{
				const SkyPortal &sp = portals[i];
				uint32 nVerts = (uint32)(sp.m_Verts.size() / 3);
				w.U8((uint8)nVerts);
				for (uint32 v = 0; v < nVerts; ++v)
					w.V3(&sp.m_Verts[(size_t)v * 3]);
				w.V3(sp.m_Normal);
				w.F32(sp.m_Dist);
			}
		}
	};

	// A world with only sky portals gets one geometry-less block to carry them
	if (blocks.empty() && !skyPortals.empty())
	{
		float pmin[3] = { 1e30f, 1e30f, 1e30f };
		float pmax[3] = { -1e30f, -1e30f, -1e30f };
		for (size_t i = 0; i < skyPortals.size(); ++i)
			for (size_t v = 0; v + 2 < skyPortals[i].m_Verts.size(); v += 3)
				for (int k = 0; k < 3; ++k)
				{
					float f = skyPortals[i].m_Verts[v + k];
					if (f < pmin[k]) pmin[k] = f;
					if (f > pmax[k]) pmax[k] = f;
				}
		w.U32(1);
		float centre[3], half[3];
		for (int k = 0; k < 3; ++k)
		{
			centre[k] = (pmin[k] + pmax[k]) * 0.5f;
			half[k] = (pmax[k] - pmin[k]) * 0.5f;
			if (half[k] < 1.0f) half[k] = 1.0f;
		}
		w.V3(centre); w.V3(half);
		w.U32(0);	// Sections
		w.U32(0);	// Verts
		w.U32(0);	// Tris
		PortalWriter::Write(w, skyPortals);
		w.U32(0);	// Occluders
		w.U32(0);	// Light groups
		w.U8(0);
		w.U32(0xFFFFFFFFu); w.U32(0xFFFFFFFFu);
		// The nested model list is written by the shared code below
	}
	else
	w.U32((uint32)blocks.size());

	for (size_t bi = 0; bi < blocks.size(); ++bi)
	{
		const Block &b = blocks[bi];

		float bmin[3], bmax[3];
		bool bBounds = SubtreeBounds(bi, blocks, bmin, bmax);

		// The root block holds the sky portals so its bounds cover them too
		// or the sky is culled when no wall is in view
		if (bi == 0)
		{
			for (size_t i = 0; i < skyPortals.size(); ++i)
				for (size_t v = 0; v + 2 < skyPortals[i].m_Verts.size(); v += 3)
				{
					const float *pVert = &skyPortals[i].m_Verts[v];
					for (int k = 0; k < 3; ++k)
					{
						if (!bBounds || pVert[k] < bmin[k]) bmin[k] = pVert[k];
						if (!bBounds || pVert[k] > bmax[k]) bmax[k] = pVert[k];
					}
					bBounds = true;
				}
		}

		if (!bBounds)
		{
			// A subtree with no geometry beneath it
			for (int k = 0; k < 3; ++k) { bmin[k] = -1.0f; bmax[k] = 1.0f; }
		}

		float centre[3], half[3];
		for (int k = 0; k < 3; ++k)
		{
			centre[k] = (bmin[k] + bmax[k]) * 0.5f;
			half[k] = (bmax[k] - bmin[k]) * 0.5f;
			if (half[k] < 1.0f) half[k] = 1.0f;
		}

		w.V3(centre);
		w.V3(half);
		w.U32((uint32)b.m_SecNames.size());
		for (size_t i = 0; i < b.m_SecNames.size(); ++i)
		{
			w.LTString(b.m_SecNames[i]);
			w.LTString(std::string());
			w.U8(b.m_SecShaders[i]); // ePCShader_* code
			w.U32((uint32)(b.m_SecTris[i].size() / 3));

			// The section's texture effect name, which CTextureScriptMgr resolves to a texture matrix
			w.LTString(i < b.m_SecEffects.size() ? b.m_SecEffects[i] : std::string());
			const SecLM &lmOut = b.m_SecLMs[i];
			if (!lmOut.m_Data.empty())
			{
				w.U32(lmOut.m_nW);
				w.U32(lmOut.m_nH);
				w.U32((uint32)lmOut.m_Data.size());
				w.Raw(&lmOut.m_Data[0], lmOut.m_Data.size());
			}
			else
			{
				w.U32(0); w.U32(0); w.U32(0); // Lightmap w, h, size
			}
		}

		w.U32((uint32)b.m_Verts.size());
		for (size_t i = 0; i < b.m_Verts.size(); ++i)
		{
			w.V3(b.m_Verts[i].m_Pos);
			w.F32(b.m_Verts[i].m_U);
			w.F32(b.m_Verts[i].m_V);
			w.F32(0.0f); w.F32(0.0f);
			w.U32(b.m_Verts[i].m_Color);
			w.V3(0.0f, 1.0f, 0.0f); // Placeholder normal
		}

		size_t nTotalTris = 0;
		for (size_t i = 0; i < b.m_SecTris.size(); ++i) nTotalTris += b.m_SecTris[i].size() / 3;

		w.U32((uint32)nTotalTris);
		for (size_t i = 0; i < b.m_SecTris.size(); ++i)
		{
			const std::vector<uint32> &t = b.m_SecTris[i];
			if (pTriIds)
				pTriIds->insert(pTriIds->end(), b.m_SecTriIds[i].begin(), b.m_SecTriIds[i].end());
			for (size_t k = 0; k + 2 < t.size(); k += 3)
			{
				w.U32(t[k]); w.U32(t[k + 1]); w.U32(t[k + 2]);
				w.U32(0);
			}
		}

		// Sky portals go in the root block whose bounds cover the whole tree
		if (bi == 0)
			PortalWriter::Write(w, skyPortals);
		else
			w.U32(0);

		// Occluders: a geometry poly then a uint32 id which is the index
		w.U32((uint32)b.m_Occluders.size());
		for (size_t oi = 0; oi < b.m_Occluders.size(); ++oi)
		{
			const BlockOccluder &bo = b.m_Occluders[oi];
			uint32 nVerts = (uint32)(bo.m_Verts.size() / 3);
			w.U8((uint8)nVerts);
			for (uint32 v = 0; v < nVerts; ++v)
				w.V3(&bo.m_Verts[v * 3]);
			w.V3(bo.m_Normal);
			w.F32(bo.m_Dist);
			w.U32((uint32)oi);
			if (pOccIds)
				pOccIds->push_back(bo.m_nPolyId);
		}

		// Per block light groups, in the shape operator>>(ILTStream &, SRBLightGroup &) reads:
		// the name, a black starting color because an LT2 animation after the base starts at blend 0,
		// the per vertex intensities, and a sub-lightmap list for each section of the block
		w.U32((uint32)b.m_LightGroups.size());
		for (std::map<uint32, BlockLightGroup>::const_iterator itLG = b.m_LightGroups.begin(); itLG != b.m_LightGroups.end(); ++itLG)
		{
			const uint32 key = itLG->first;
			w.LTString(world_v66_LightGroupName(key >> 16, (key >> 2) & 0x3FFF, key & 3));
			w.V3(0.0f, 0.0f, 0.0f);
			std::vector<uint8> vi;
			EncodeVertexSkips(b.m_Verts.size(), vi);
			w.U32((uint32)vi.size());
			if (!vi.empty())
				w.Raw(&vi[0], vi.size());
			w.U32((uint32)b.m_SecNames.size());
			for (uint32 si = 0; si < (uint32)b.m_SecNames.size(); ++si)
			{
				std::map<uint32, std::vector<BlockSubLM> >::const_iterator itS = itLG->second.m_Secs.find(si);
				if (itS == itLG->second.m_Secs.end())
				{
					w.U32(0);
					continue;
				}
				w.U32((uint32)itS->second.size());
				for (size_t k = 0; k < itS->second.size(); ++k)
				{
					const BlockSubLM &sub = itS->second[k];
					w.U32(sub.m_nLeft); w.U32(sub.m_nTop);
					w.U32(sub.m_nW); w.U32(sub.m_nH);
					w.U32((uint32)sub.m_Data.size());
					if (!sub.m_Data.empty())
						w.Raw(&sub.m_Data[0], sub.m_Data.size());
				}
			}
		}

		// Children, in heap order. 
		// The flags say which slots are real
		// 0xFFFFFFFF means none
		size_t kids[2], nKids;
		BlockChildren(bi, blocks.size(), kids, &nKids);

		uint8 nFlags = 0;
		for (size_t i = 0; i < nKids; ++i) nFlags |= (uint8)(1 << i);
		w.U8(nFlags);
		for (size_t i = 0; i < 2; ++i)
			w.U32(i < nKids ? (uint32)kids[i] : 0xFFFFFFFFu);
	}

	// Nested world models: a name plus a render world each so the non-Root brushes stay out of the main block
	w.U32((uint32)nested.size());
	for (size_t i = 0; i < nested.size(); ++i)
	{
		w.LTString(nested[i]->m_sName);
		std::vector<const WorldModel *> one(1, nested[i]);
		std::vector<const WorldModel *> none;
		EmitRenderWorld(w, one, none, pTexDims, pUser, pWarn, pWarnUser, nMaxBlockVerts, nested[i]->m_sName.c_str());
	}
}


// Where a world info key starts, in any letter case, as the original engines look keys up
static size_t FindInfoKey(const std::string &sInfo, const char *pKey)
{
	const size_t nKey = strlen(pKey);
	for (size_t i = 0; i + nKey <= sInfo.size(); ++i)
	{
		size_t k = 0;
		while (k < nKey)
		{
			char a = sInfo[i + k], b = pKey[k];
			if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
			if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
			if (a != b) break;
			++k;
		}
		if (k == nKey) return i;
	}
	return std::string::npos;
}

// LightTableRes out of the world info string (or dDefault when the world does not carry one)
static double ParseLT1LightTableRes(const std::string &sInfo, double dDefault)
{
	static const char szKey[] = "LightTableRes";
	size_t i = FindInfoKey(sInfo, szKey);
	if (i == std::string::npos) return dDefault;

	std::string rest = sInfo.substr(i + sizeof(szKey) - 1);
	for (size_t k = 0; k < rest.size(); ++k)
		if (rest[k] == ';') rest[k] = ' ';

	size_t pos = 0;
	while (pos < rest.size() && (rest[pos] == ' ' || rest[pos] == '\t' || rest[pos] == '\r' || rest[pos] == '\n')) ++pos;
	size_t end = pos;
	while (end < rest.size() && !(rest[end] == ' ' || rest[end] == '\t' || rest[end] == '\r' || rest[end] == '\n')) ++end;
	if (end <= pos) return dDefault;

	char *pEnd = NULL;
	std::string tok = rest.substr(pos, end - pos);
	double v = strtod(tok.c_str(), &pEnd);
	if (pEnd == tok.c_str() || *pEnd != '\0') return dDefault;
	if (v <= 0.0) return dDefault;
	return v;
}


// The world info's AmbientLight
// Clamped to 0-255 and black when absent as in LT1
static void ParseLT1AmbientLight(const std::string &sInfo, uint8 *pOut)
{
	pOut[0] = pOut[1] = pOut[2] = 0;
	static const char szKey[] = "AmbientLight";
	size_t i = FindInfoKey(sInfo, szKey);
	if (i == std::string::npos) return;

	std::string rest = sInfo.substr(i + sizeof(szKey) - 1);
	for (size_t k = 0; k < rest.size(); ++k)
		if (rest[k] == ';') rest[k] = ' ';

	size_t pos = 0;
	for (int k = 0; k < 3; ++k)
	{
		while (pos < rest.size() && (rest[pos] == ' ' || rest[pos] == '\t' || rest[pos] == '\r' || rest[pos] == '\n')) ++pos;
		size_t end = pos;
		while (end < rest.size() && !(rest[end] == ' ' || rest[end] == '\t' || rest[end] == '\r' || rest[end] == '\n')) ++end;
		double v = 0.0;
		if (end > pos)
		{
			char *pEnd = NULL;
			std::string tok = rest.substr(pos, end - pos);
			v = strtod(tok.c_str(), &pEnd);
			if (pEnd == tok.c_str() || *pEnd != '\0') v = 0.0;
		}
		if (v < 0.0) v = 0.0;
		if (v > 255.0) v = 255.0;
		pOut[k] = (uint8)(int)v;
		pos = end;
	}
}

struct LT1Light
{
	float m_Pos[3];
	float m_Color[3];
	float m_fRadius;
};

// Every light the grid builder accepts in file order: Light, DirLight or ObjectLight with a position, color and radius.
// LT1 takes each one whose LightObjects is not false.
// LT2 (bLT2) takes only the fast ones. FastLightObjects is function scoped, so a light that omits it inherits the last light's,
// and a light that is not fast is already a StaticLight in Jupiter's loader.
// LT 2.5 (bLT25) also multiplies the color by BrightScale - function scoped as well - and drops a light a LightGroup names,
// skipping every property after its Name.
static void ParseLT1Lights(const std::vector<uint8> &block, std::vector<LT1Light> &out, bool bLT2 = false, bool bLT25 = false)
{
	out.clear();
	if (block.size() < 4) return;

	// LT 2.5's first pass: every non-empty Object* string of every LightGroup, compared with case
	std::set<std::string> grouped;
	if (bLT25)
	{
		Reader g(&block[0], (uint32)block.size());
		uint32 nCount = g.U32();
		for (uint32 i = 0; i < nCount && !g.Bad(); ++i)
		{
			uint32 nStart = g.Pos();
			uint16 nDataLen = g.U16();
			uint32 nBodyEnd = nStart + 2 + nDataLen;
			std::string sType = g.S16();
			if (sType == "LightGroup")
			{
				uint32 nProps = g.U32();
				for (uint32 k = 0; k < nProps && !g.Bad(); ++k)
				{
					std::string sName = g.S16();
					uint8 nCode = g.U8();
					g.U32();
					uint16 nLen = g.U16();
					const uint8 *pData = g.Raw(nLen);
					if (!pData) break;
					if (nCode == 0 && nLen >= 2 && sName.compare(0, 6, "Object") == 0)
					{
						uint16 nStr = (uint16)(pData[0] | (pData[1] << 8));
						if (nStr > nLen - 2) nStr = (uint16)(nLen - 2);
						if (nStr)
							grouped.insert(std::string((const char *)pData + 2, nStr));
					}
				}
			}
			g.SeekTo(nBodyEnd);
		}
	}

	bool bFast = true;
	float fBright = 1.0f;

	Reader r(&block[0], (uint32)block.size());
	uint32 nCount = r.U32();
	for (uint32 i = 0; i < nCount && !r.Bad(); ++i)
	{
		uint32 nStart = r.Pos();
		uint16 nDataLen = r.U16();
		uint32 nBodyEnd = nStart + 2 + nDataLen;
		std::string sType = r.S16();
		const bool bLightClass = (sType == "Light" || sType == "DirLight" || sType == "ObjectLight");
		if (!bLightClass)
		{
			r.SeekTo(nBodyEnd);
			continue;
		}
		uint32 nProps = r.U32();

		bool bHavePos = false, bHaveColor = false, bHaveRadius = false;
		bool bLightObjects = true;
		bool bAdd = true;
		LT1Light l;
		for (uint32 k = 0; k < nProps && !r.Bad(); ++k)
		{
			std::string sName = r.S16();
			uint8 nCode = r.U8();
			r.U32(); // property flags
			uint16 nLen = r.U16();
			const uint8 *pData = r.Raw(nLen);
			if (!pData) break;
			if (bLT25 && nCode == 0 && nLen >= 2 && sName == "Name")
			{
				uint16 nStr = (uint16)(pData[0] | (pData[1] << 8));
				if (nStr > nLen - 2) nStr = (uint16)(nLen - 2);
				if (grouped.count(std::string((const char *)pData + 2, nStr)))
				{
					bAdd = false;
					continue;
				}
			}
			if (!bAdd)
				continue;
			if (nCode == 1 && nLen == 12 && sName == "Pos")
			{
				memcpy(l.m_Pos, pData, 12); bHavePos = true;
			}
			else if (nCode == 2 && nLen == 12 && (sName == "LightColor" || sName == "InnerColor"))
			{
				memcpy(l.m_Color, pData, 12); bHaveColor = true;
			}
			else if (nCode == 3 && nLen == 4 && sName == "LightRadius")
			{
				memcpy(&l.m_fRadius, pData, 4); bHaveRadius = true;
			}
			else if (nCode == 5 && nLen >= 1 && sName == "LightObjects")
			{
				bLightObjects = pData[0] != 0;
			}
			else if (bLT2 && nCode == 5 && nLen >= 1 && sName == "FastLightObjects")
			{
				bFast = pData[0] != 0;
			}
			else if (bLT25 && nCode == 3 && nLen == 4 && sName == "BrightScale")
			{
				memcpy(&fBright, pData, 4);
			}
		}
		r.SeekTo(nBodyEnd);
		if (bAdd && bLightObjects && bHavePos && bHaveColor && bHaveRadius && (!bLT2 || bFast))
		{
			// A float product, as LT 2.5 computes it
			if (bLT25)
			{
				for (int c = 0; c < 3; ++c)
					l.m_Color[c] = l.m_Color[c] * fBright;
			}
			out.push_back(l);
		}
	}
}

// bQuadratic is LT2's falloff, color * (1 - d / r)^2, applied as (color * f) * f. LT1's is linear.
static void BuildLT1LightGrid(double kLightGridCell, double kLightGridMargin, bool bQuadratic, const float *pMin, const float *pMax, const uint8 *pAmbient, const std::vector<LT1Light> &lights, float *pOrigin, int32 *pDims, std::vector<uint8> &cells)
{
	double origin[3], far[3];
	for (int k = 0; k < 3; ++k)
	{
		origin[k] = (double)pMin[k] - kLightGridMargin;
		far[k] = (double)pMax[k] + kLightGridMargin;
		int32 n = (int32)((far[k] - origin[k]) / kLightGridCell) + 1;
		pDims[k] = n < 1 ? 1 : n;
		pOrigin[k] = (float)origin[k];
	}
	const int32 nx = pDims[0], ny = pDims[1], nz = pDims[2];
	cells.resize((size_t)nx * ny * nz * 3);
	for (size_t c = 0; c < cells.size(); c += 3)
	{
		cells[c] = pAmbient[0]; cells[c + 1] = pAmbient[1]; cells[c + 2] = pAmbient[2];
	}

	for (size_t li = 0; li < lights.size(); ++li)
	{
		const double lx = lights[li].m_Pos[0], ly = lights[li].m_Pos[1], lz = lights[li].m_Pos[2];
		const double radius = lights[li].m_fRadius;
		// A light with no finite position or radius is skipped
		if (radius <= 0.0 || !(lx == lx && ly == ly && lz == lz && radius == radius) || fabs(lx) > 1e30 || fabs(ly) > 1e30 || fabs(lz) > 1e30 || fabs(radius) > 1e30)
			continue;
		const double r2 = radius * radius;
		const double col[3] = { lights[li].m_Color[0], lights[li].m_Color[1], lights[li].m_Color[2] };

		int32 x0 = (int32)((lx - radius - origin[0]) / kLightGridCell); if (x0 < 0) x0 = 0;
		int32 y0 = (int32)((ly - radius - origin[1]) / kLightGridCell); if (y0 < 0) y0 = 0;
		int32 z0 = (int32)((lz - radius - origin[2]) / kLightGridCell); if (z0 < 0) z0 = 0;
		int32 x1 = (int32)((lx + radius - origin[0]) / kLightGridCell) + 1; if (x1 > nx - 1) x1 = nx - 1;
		int32 y1 = (int32)((ly + radius - origin[1]) / kLightGridCell) + 1; if (y1 > ny - 1) y1 = ny - 1;
		int32 z1 = (int32)((lz + radius - origin[2]) / kLightGridCell) + 1; if (z1 > nz - 1) z1 = nz - 1;

		for (int32 z = z0; z <= z1; ++z)
		{
			const double dz = origin[2] + z * kLightGridCell - lz;
			for (int32 y = y0; y <= y1; ++y)
			{
				const double dy = origin[1] + y * kLightGridCell - ly;
				const size_t row = ((size_t)z * ny + y) * nx;
				for (int32 x = x0; x <= x1; ++x)
				{
					const double dx = origin[0] + x * kLightGridCell - lx;
					const double d2 = dx * dx + dy * dy + dz * dz;
					if (d2 >= r2) continue;
					const double f = 1.0 - sqrt(d2) / radius;
					uint8 *pCell = &cells[(row + x) * 3];
					for (int k = 0; k < 3; ++k)
					{
						double v = (double)pCell[k] + (bQuadratic ? col[k] * f * f : col[k] * f);
						if (v < 0.0) v = 0.0;
						if (v > 255.0) v = 255.0;
						pCell[k] = (uint8)(int)v;
					}
				}
			}
		}
	}
}


// The last conversion's PBlockTables, for world_v66_TakePBlocks
static std::vector<WorldV66ModelPBlocks> g_PBlocks;

// The last conversion's surface group words, for world_v56_TakeSurfaceGroups
static std::vector<WorldV56ModelGroups> g_SurfaceGroups;

// A mirror surface's flags. KISS marks one with surface bit 19 and an effect named "mirror", whose parameters are the options.
// Jupiter has its own mirror flag, bit 23, and the options go in the free top byte.
static uint32 MirrorOptionBits(const Surface &s)
{
	if (!(s.m_nFlags & (1u << 19)) || (s.m_nFlags & kSurfInvisible)) return 0;
	if (stricmp(s.m_sEffect.c_str(), "mirror") != 0) return 0;

	static const char *const kNames[8] = { "OVERLAY", "ROTATE", "ENVMAP", "WARBLE", "FOVWARBLE", "RAINBOW", "UPSIDEDOWN", "TRANSLUCENT" };
	uint32 nOptions = 0;
	const std::string &sParams = s.m_sEffectParams;
	size_t i = 0;
	while (i < sParams.size())
	{
		while (i < sParams.size() && (sParams[i] == ' ' || sParams[i] == '\t')) ++i;
		size_t j = i;
		while (j < sParams.size() && sParams[j] != ' ' && sParams[j] != '\t') ++j;
		if (j > i)
		{
			const std::string sToken = sParams.substr(i, j - i);
			for (uint32 k = 0; k < 8; ++k)
				if (stricmp(sToken.c_str(), kNames[k]) == 0)
					nOptions |= 1u << k;
		}
		i = j;
	}
	return (nOptions << 24) | (1u << 23);
}

// Serialize one world model in the v85 WorldBSP layout.
// A v66 source passes its own flags and recenter decisionm, v56 derives both from bRoot.
void WriteWorldModel(Writer &w, const WorldModel &m, const std::string &sName, bool bRoot,
	bool bUseOverrides = false, uint32 nFlags = 0, bool bRecentre = false)
{
	w.U32(bUseOverrides ? nFlags : V85WorldInfoFlags(bRoot));
	w.LTString(sName);

	// Texture name block: null terminated names and their total length
	std::string names;
	for (size_t i = 0; i < m.m_Textures.size(); ++i)
	{
		names += m.m_Textures[i];
		names += '\0';
	}

	// v56 polygons carry no plane index.
	// As such plane is computed per polygon and nPlanes equals nPolies
	std::vector<float> planes; // 4 floats each
	planes.resize(m.m_Polies.size() * 4);
	for (size_t i = 0; i < m.m_Polies.size(); ++i)
	{
		std::vector<const float *> pts;
		const Poly &p = m.m_Polies[i];
		// LT1FilePlanes, LT2FilePlanes: the file's own plane, when the surface names a valid one
		if (!m.m_FilePlanes.empty() && p.m_nSurface < m.m_Surfaces.size())
		{
			const size_t nPlane = m.m_Surfaces[p.m_nSurface].m_nPlane;
			if (nPlane * 4 + 4 <= m.m_FilePlanes.size())
			{
				memcpy(&planes[i * 4], &m.m_FilePlanes[nPlane * 4], 4 * sizeof(float));
				continue;
			}
		}
		for (size_t k = 0; k < p.m_Verts.size(); ++k)
		{
			uint32 nPoint = p.m_Verts[k].m_nVert;
			if (nPoint < m.m_nPoints) pts.push_back(&m.m_Points[(size_t)nPoint * 3]);
		}
		PlaneFromPoints(pts, &planes[i * 4], &planes[i * 4 + 3]);
	}

	uint32 nTotalVerts = 0;
	for (size_t i = 0; i < m.m_PolyVertCounts.size(); ++i) nTotalVerts += m.m_PolyVertCounts[i];

	w.U32(m.m_nPoints);
	w.U32((uint32)m.m_Polies.size()); // nPlanes == nPolies
	w.U32(m.m_nSurfaces);
	// The loader has to consume the user portal records below or it desynchronises at the texture list
	w.U32((uint32)m.m_UserPortals.size()); // nUserPortals
	w.U32(m.m_nPolies);
	w.U32(m.m_nLeaves);
	w.U32(nTotalVerts);
	// A non zero totalVisListSize is the loader's flag that a vis tree follows the leaf lists
	uint32 nVisBytes = 0, nVisLists = 0;
	if (m.m_bHasVisPrune || m.m_bLT25Vis)
	{
		for (size_t i = 0; i < m.m_Leaves.size(); ++i)
		{
			const Leaf &lf = m.m_Leaves[i];
			if (lf.m_nCount == 0xFFFF) continue;
			nVisLists += (uint32)lf.m_Lists.size();
			for (size_t k = 0; k < lf.m_Lists.size(); ++k)
				nVisBytes += (uint32)lf.m_Lists[k].m_Payload.size();
		}
	}
	w.U32(nVisBytes);	// totalVisListSize
	w.U32(nVisLists);	// nLeafLists
	w.U32(m.m_nNodes);

	// The bounds of this model's own points, or a terrain section's world tree cell
	float boxMin[3], boxMax[3];
	if (m.m_CellBox.size() == 6)
	{
		memcpy(boxMin, &m.m_CellBox[0], 12);
		memcpy(boxMax, &m.m_CellBox[3], 12);
	}
	else if (m.m_nPoints)
	{
		for (int k = 0; k < 3; ++k) { boxMin[k] = 1e30f; boxMax[k] = -1e30f; }
		for (uint32 i = 0; i < m.m_nPoints; ++i)
		{
			const float *pt = &m.m_Points[(size_t)i * 3];
			for (int k = 0; k < 3; ++k)
			{
				if (pt[k] < boxMin[k]) boxMin[k] = pt[k];
				if (pt[k] > boxMax[k]) boxMax[k] = pt[k];
			}
		}
	}
	else
	{
		memcpy(boxMin, m.m_MinBox, 12);
		memcpy(boxMax, m.m_MaxBox, 12);
	}

	w.V3(boxMin);
	w.V3(boxMax);

	// The engine puts the collision box's centre at m_WorldTranslation, so the root is recentred on its box.
	if (bUseOverrides ? bRecentre : bRoot)
	{
		float centre[3];
		for (int k = 0; k < 3; ++k)
			centre[k] = (float)(((double)boxMin[k] + (double)boxMax[k]) * 0.5);
		w.V3(centre);
	}
	else
	{
		w.V3(m.m_Translation);
	}

	// The user portal records
	// Each the v56 one verbatim
	for (size_t i = 0; i < m.m_UserPortals.size(); ++i)
	{
		const WorldModel::UserPortal &up = m.m_UserPortals[i];
		w.LTString(up.m_sName);
		w.U32(up.m_nUnknown32);
		w.U16(up.m_nUnknown16);
		w.V3(up.m_Centre);
		w.V3(up.m_Dims);
	}

	w.U32((uint32)names.size());
	w.U32((uint32)m.m_Textures.size());
	w.Raw(names.data(), names.size());

	// Per poly vertex counts
	// A single byte each since WorldBsp::Load reads a uint8
	for (size_t i = 0; i < m.m_PolyVertCounts.size(); ++i)
		w.U8((uint8)(m.m_PolyVertCounts[i] > 255 ? 255 : m.m_PolyVertCounts[i]));

	// Leaves
	// The v85 loader only skips over these, but the shape must match.
	for (size_t i = 0; i < m.m_Leaves.size(); ++i)
	{
		const Leaf &leaf = m.m_Leaves[i];
		if (leaf.m_nCount == 0xFFFF)
		{
			w.U16(0xFFFF);
			w.U16(leaf.m_nAlias);
		}
		else
		{
			w.U16((uint16)leaf.m_Lists.size());
			for (size_t k = 0; k < leaf.m_Lists.size(); ++k)
			{
				w.U16(leaf.m_Lists[k].m_nPortalId);
				w.U16((uint16)leaf.m_Lists[k].m_Payload.size());
				if (!leaf.m_Lists[k].m_Payload.empty())
					w.Raw(&leaf.m_Lists[k].m_Payload[0], leaf.m_Lists[k].m_Payload.size());
			}
		}
	}

	// The vis tree immediately after the lists it indexes
	if (nVisBytes)
		WriteVisTree(w, m);

	// Planes: LTPlane is normal + distance
	for (size_t i = 0; i < m.m_Polies.size(); ++i)
	{
		w.V3(&planes[i * 4]);
		w.F32(planes[i * 4 + 3]);
	}

	// The model's PBlockTable goes to the stream, keyed by where its surfaces start
	if (!m.m_PBlocks.m_Roots.empty())
	{
		g_PBlocks.push_back(WorldV66ModelPBlocks());
		g_PBlocks.back().m_nOffset = (uint32)w.Size();
		g_PBlocks.back().m_PBlocks = m.m_PBlocks;
	}

	// So do its surfaces' group words
	bool bGroups = false;
	for (size_t i = 0; i < m.m_Surfaces.size() && !bGroups; ++i)
		bGroups = m.m_Surfaces[i].m_nGroup != 0xFFFF;
	if (bGroups)
	{
		g_SurfaceGroups.push_back(WorldV56ModelGroups());
		WorldV56ModelGroups &groups = g_SurfaceGroups.back();
		groups.m_nOffset = (uint32)w.Size();
		groups.m_Groups.reserve(m.m_Surfaces.size());
		for (size_t i = 0; i < m.m_Surfaces.size(); ++i)
			groups.m_Groups.push_back(m.m_Surfaces[i].m_nGroup);
	}

	// Surfaces: SDiskSurface is flags, texture, textureFlags
	for (size_t i = 0; i < m.m_Surfaces.size(); ++i)
	{
		w.U32(m.m_Surfaces[i].m_nFlags | MirrorOptionBits(m.m_Surfaces[i]));
		w.U16(m.m_Surfaces[i].m_nTexture);
		w.U16(m.m_Surfaces[i].m_nTexFlags);
	}

	// Polygons: SDiskPoly is surface, plane, then one uint32 per vertex
	for (size_t i = 0; i < m.m_Polies.size(); ++i)
	{
		uint32 nSurf = m.m_Polies[i].m_nSurface;
		if (nSurf >= m.m_nSurfaces) nSurf = 0;
		w.U32(nSurf);
		w.U32((uint32)i);
		for (size_t k = 0; k < m.m_Polies[i].m_Verts.size(); ++k)
		{
			uint32 nPoint = m.m_Polies[i].m_Verts[k].m_nVert;
			w.U32(nPoint < m.m_nPoints ? nPoint : 0);
		}
	}

	// Nodes
	for (size_t i = 0; i < m.m_Nodes.size(); ++i)
	{
		w.U32(m.m_Nodes[i].m_nPoly < m.m_nPolies ? m.m_Nodes[i].m_nPoly : 0);
		w.U16(m.m_Nodes[i].m_nLeaf);
		w.I32(m.m_Nodes[i].m_Child0);
		w.I32(m.m_Nodes[i].m_Child1);
	}

	// Points
	for (uint32 i = 0; i < m.m_nPoints; ++i)
		w.V3(&m.m_Points[(size_t)i * 3]);

	w.I32(m.m_nRootNode);
	w.U32(0); // nSections
}

}


// Which model is the level: model 0 by convention in v56, and the one flagged MAINWORLD in v66.
// A v66 world's model 0 is an ordinary brush, as a native Jupiter world's is.
size_t worldconv::MainModelIndex(const SourceWorld &src)
{
	if (src.m_bSourceWorldInfoFlags)
	{
		for (size_t i = 0; i < src.m_Models.size(); ++i)
		{
			if (src.m_Models[i].m_nSrcWorldInfoFlags & kWifMainWorld)
				return i;
		}
	}
	return 0;
}


// The whole model translucency verdict for each model.
// The main world is never blended, and any other model is blended if its polygon 0 carries SURF_TRANSPARENT.
void worldconv::StampWholeModelTranslucency(SourceWorld &src)
{
	const size_t nMainIdx = MainModelIndex(src);
	for (size_t i = 0; i < src.m_Models.size(); ++i)
	{
		WorldModel &m = src.m_Models[i];
		if (i == nMainIdx || m.m_Polies.empty() || m.m_Polies[0].m_nSurface >= m.m_Surfaces.size())
		{
			m.m_nLT1Translucent = 0;
		}
		else
		{
			const Surface &s0 = m.m_Surfaces[m.m_Polies[0].m_nSurface];
			m.m_nLT1Translucent = (s0.m_nFlags & kSurfTransparent) ? 1 : 0;
		}
	}
}


// The last v66 conversion's leaf polygons, for world_v66_TakeLeafPolies
static WorldV66LeafPolies s_LeafPolies;

// Fill s_LeafPolies from the VisBSP's lists. root is the models the main render world draws, and each gets a run of numbers.
// A list entry naming any other model is left out, because the port draws that model as an object.
static void BuildLeafPolies(const SourceWorld &src, const std::vector<const WorldModel *> &root,
							std::vector<uint32> &triIds, std::vector<uint32> &occIds)
{
	s_LeafPolies = WorldV66LeafPolies();
	const WorldModel *pVis = NULL;
	for (size_t i = 0; i < src.m_Models.size() && !pVis; ++i)
		if (src.m_Models[i].m_bLT25Vis)
			pVis = &src.m_Models[i];
	if (!pVis)
		return;

	WorldV66LeafPolies &g = s_LeafPolies;
	std::vector<uint32> rootBase(root.size(), kLeafPolyNone);
	std::vector<uint32> fileBase(src.m_Models.size(), kLeafPolyNone);
	for (size_t r = 0; r < root.size(); ++r)
	{
		rootBase[r] = g.m_nPolies;
		fileBase[(size_t)(root[r] - &src.m_Models[0])] = g.m_nPolies;
		g.m_nPolies += (uint32)root[r]->m_Polies.size();
	}

	g.m_LeafFirst.reserve(pVis->m_Leaves.size() + 1);
	for (size_t i = 0; i < pVis->m_Leaves.size(); ++i)
	{
		g.m_LeafFirst.push_back((uint32)g.m_LeafPolies.size());
		const std::vector<uint16> &refs = pVis->m_Leaves[i].m_PolyRefs;
		for (size_t k = 0; k + 1 < refs.size(); k += 2)
		{
			if (refs[k] < fileBase.size() && fileBase[refs[k]] != kLeafPolyNone &&
				refs[k + 1] < src.m_Models[refs[k]].m_Polies.size())
				g.m_LeafPolies.push_back(fileBase[refs[k]] + refs[k + 1]);
		}
	}
	g.m_LeafFirst.push_back((uint32)g.m_LeafPolies.size());

	std::vector<uint32> *lists[2] = { &triIds, &occIds };
	for (int l = 0; l < 2; ++l)
		for (size_t i = 0; i < lists[l]->size(); ++i)
		{
			uint32 &id = (*lists[l])[i];
			if (id != kLeafPolyNone)
				id = rootBase[id >> 20] + (id & 0xFFFFF);
		}
	g.m_TriPoly.swap(triIds);
	g.m_OccluderPoly.swap(occIds);
}

// The v56 and v66 readers meet here, and everything after is shared
LTRESULT worldconv::BuildV85ImageFromSource(const SourceWorld &src, uint8 **ppImage, uint32 *pImageSize, WorldV56TexDimsFn pTexDims, void *pUser, WorldV56WarnFn pWarn, void *pWarnUser, uint32 nMaxBlockVerts)
{
	*ppImage = NULL;
	*pImageSize = 0;
	g_PBlocks.clear();
	g_SurfaceGroups.clear();

	if (src.m_Models.empty()) return LT_INVALIDFILE;

	const size_t nMainIdx = MainModelIndex(src);

	// Extents come from every model, so the world box and world tree cover the whole level
	std::vector<const WorldModel *> all;
	for (size_t i = 0; i < src.m_Models.size(); ++i) all.push_back(&src.m_Models[i]);

	float bmin[3], bmax[3];
	{
		std::vector<Section> scratch;
		BuildSections(all, pTexDims, pUser, scratch, bmin, bmax, NULL);
	}

	Writer w;
	w.U32(85);

	size_t nOffField = w.Size();
	for (int i = 0; i < 6; ++i) w.U32(0);
	for (int i = 0; i < 8; ++i) w.U32(0);

	// The info string goes through as LT1 wrote it, and its AmbientLight seeds the light grid below
	std::string sInfo = src.m_sWorldInfo;

	w.U32((uint32)sInfo.size());
	w.Raw(sInfo.data(), sInfo.size());
	w.V3(bmin);
	w.V3(bmax);
	w.V3(0.0f, 0.0f, 0.0f); // World offset

	// World tree: the source's own where it has one (v66 and v70), because its terrain sections are cut to that tree's cells
	if (!src.m_TreeLayout.empty() && src.m_TreeBox.size() == 6)
	{
		w.V3(&src.m_TreeBox[0]);
		w.V3(&src.m_TreeBox[3]);
		w.U32(src.m_nTreeNodes);	// Node count
		w.U32(0);					// Dummy terrain depth
		w.Raw(&src.m_TreeLayout[0], src.m_TreeLayout.size());
	}
	// Otherwise a uniform quadtree over the level box
	else
	{
		std::vector<uint8> layout;
		uint32 nWTNodes = WorldTreeLayout(bmin, bmax, layout);
		w.V3(bmin);
		w.V3(bmax);
		w.U32(nWTNodes);	// Node count
		w.U32(0);			// Dummy terrain depth
		if (!layout.empty()) w.Raw(&layout[0], layout.size());
	}

	// World models
	// Objects bind to these by name, meaning an empty placeholder fails with LT_MISSINGWORLDMODEL.
	w.U32((uint32)src.m_Models.size());
	for (size_t i = 0; i < src.m_Models.size(); ++i)
	{
		w.U32(0); // per-model dummy uint32
		if (src.m_bSourceWorldInfoFlags)
		{
			// v66 keeps every model's own name, since renaming one breaks the objects bound to it.
			// Recenter a model translated to the origin whose box isn't centered there, which is v56's reason,
			// and a terrain section, whose object LT2 puts at its cell's center.
			const WorldModel &sm = src.m_Models[i];
			bool bAtOrigin = true, bCentreOffOrigin = false;
			for (int k = 0; k < 3; ++k)
			{
				const float fCentre = (sm.m_MinBox[k] + sm.m_MaxBox[k]) * 0.5f;
				if (fabsf(sm.m_Translation[k]) >= 0.01f) bAtOrigin = false;
				if (fabsf(fCentre) >= 0.01f) bCentreOffOrigin = true;
			}
			WriteWorldModel(w, sm, sm.m_sName, false, true, sm.m_nSrcWorldInfoFlags, (bAtOrigin && bCentreOffOrigin) || sm.m_CellBox.size() == 6);
		}
		else
		{
			WriteWorldModel(w, src.m_Models[i], i == 0 ? std::string("Root") : src.m_Models[i].m_sName, i == 0);
		}
	}

	uint32 nObjectPos = (uint32)w.Size();
	// The object block goes through untouched. FastLightObjects false would add lights on top of the grid otherwise
	if (!src.m_ObjectBlock.empty())
		w.Raw(&src.m_ObjectBlock[0], src.m_ObjectBlock.size());

	uint32 nBlindPos = (uint32)w.Size();
	w.U32(0);

	uint32 nLightGridPos = (uint32)w.Size();
	// LT1's object light grid
	// Rebuilt from the objects over the main world's box
	{
		uint8 ambient[3];
		ParseLT1AmbientLight(sInfo, ambient);
		std::vector<LT1Light> lights;
		ParseLT1Lights(src.m_ObjectBlock, lights, src.m_bSourceWorldInfoFlags, src.m_bLT25Lights);
		if (src.m_bNoGridLights)
			lights.clear();

		// The cell size is the world's own LightTableRes, or its era's default.
		// LT2 also pads the box by nothing where LT1 pads it by 300, and its falloff is quadratic.
		const bool bLT2 = src.m_bSourceWorldInfoFlags;
		const double dCell = ParseLT1LightTableRes(sInfo, bLT2 ? kLightGridCellLT2 : kLightGridCell);
		const double dMargin = bLT2 ? kLightGridMarginLT2 : kLightGridMargin;

		float origin[3]; int32 dims[3];
		std::vector<uint8> cells, grid;
		BuildLT1LightGrid(dCell, dMargin, bLT2, src.m_Models[nMainIdx].m_MinBox, src.m_Models[nMainIdx].m_MaxBox, ambient, lights, origin, dims, cells);
		w.V3(origin); // m_vWorldBasePos
		w.V3((float)dCell, (float)dCell, (float)dCell);
		w.I32(dims[0]); w.I32(dims[1]); w.I32(dims[2]);
		CompressLM(cells, grid); // Same RLE as CLightTable::Load
		w.U32((uint32)grid.size());
		if (!grid.empty())
			w.Raw(&grid[0], grid.size());
	}

	uint32 nCollisionPos = (uint32)w.Size();
	w.U32(0); w.U32(0);

	uint32 nParticlePos = (uint32)w.Size();
	w.U32(0); w.U32(0);

	uint32 nRenderPos = (uint32)w.Size();
	{
		// The main world supplies the main render world, and every other world model becomes a nested one keyed by name.
		// An LT2 terrain model joins the main render world instead, because LT2 reaches its polygons through the VisBSP's
		// leaf lists and never through an object. Its sections are collision only and get no render world.
		std::vector<const WorldModel *> root(1, &src.m_Models[nMainIdx]);
		std::vector<const WorldModel *> nested;
		for (size_t i = 0; i < all.size(); ++i)
		{
			if (i == nMainIdx) continue;
			const bool bTerrain = src.m_bSourceWorldInfoFlags && (all[i]->m_nSrcWorldInfoFlags & kWifTerrain) != 0;
			if (!bTerrain)
				nested.push_back(all[i]);
			else if (all[i]->m_sName.compare(0, 3, "#$#") != 0)
				root.push_back(all[i]);
		}
		std::vector<uint32> triIds, occIds;
		EmitRenderWorld(w, root, nested, pTexDims, pUser, pWarn, pWarnUser, nMaxBlockVerts, "", &triIds, &occIds);
		BuildLeafPolies(src, root, triIds, occIds);
	}

	// The world level light groups the loader pairs with the per block ones: a name and color each, then a light grid fix-up.
	// LT2's animations change only lightmaps, never the object light grid, so the fix-up is empty.
	// ILTClient::SetLightGroupColor refuses a group with no entry here.
	// One entry per animation, frame and channel of every non-shadow animation after the base, whether a block carries it or not.
	{
		std::vector<uint32> keys;
		for (uint32 a = 1; a < (uint32)src.m_LightAnims.size(); ++a)
		{
			const WorldV66LightAnim &an = src.m_LightAnims[a];
			if (an.m_bShadowMap)
				continue;
			for (uint32 f = 0; f < an.m_nFrames; ++f)
				for (uint32 ch = 0; ch < 3; ++ch)
					keys.push_back(LightGroupKey(a, f, ch));
		}
		w.U32((uint32)keys.size());
		for (size_t k = 0; k < keys.size(); ++k)
		{
			w.LTString(world_v66_LightGroupName(keys[k] >> 16, (keys[k] >> 2) & 0x3FFF, keys[k] & 3));
			w.V3(0.0f, 0.0f, 0.0f);
			for (int i = 0; i < 6; ++i)
				w.U32(0); // Min and extents, no samples
		}
	}

	const uint32 offsets[6] = { nObjectPos, nBlindPos, nLightGridPos, nCollisionPos, nParticlePos, nRenderPos };
	for (int i = 0; i < 6; ++i)
		w.PatchU32(nOffField + (size_t)i * 4, offsets[i]);

	uint32 nSize = (uint32)w.Size();
	uint8 *pImage = new uint8[nSize];
	if (!pImage) return LT_OUTOFMEMORY;
	memcpy(pImage, w.Data(), nSize);

	*ppImage = pImage;
	*pImageSize = nSize;
	return LT_OK;
}

void world_v56_FreeImage(uint8 *pImage)
{
	delete[] pImage;
}

void world_v66_TakePBlocks(std::vector<WorldV66ModelPBlocks> &out)
{
	out.swap(worldconv::g_PBlocks);
	worldconv::g_PBlocks.clear();
}

void world_v56_TakeSurfaceGroups(std::vector<WorldV56ModelGroups> &out)
{
	out.swap(worldconv::g_SurfaceGroups);
	worldconv::g_SurfaceGroups.clear();
}

void world_v66_TakeLeafPolies(WorldV66LeafPolies &out)
{
	std::swap(out, s_LeafPolies);
	s_LeafPolies = WorldV66LeafPolies();
}
