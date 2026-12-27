// LT2's model light law in a vertex shader (LT2ModelLights): the contract between the renderer and the generated shaders.
// What one model's lighting is, in model space, and how it is packed into the vertex shader constants.
// Plain floats and no engine headers, so tests/LT2ModelLightVS drives the same shaders with the same packing.

#ifndef __LT2MODELLIGHT_H__
#define __LT2MODELLIGHT_H__

#include <math.h>
#include "lt2modellight_vs.h"

// One model's lighting as LT2's SetupModelLight leaves it, in the model's own space, where LT2 lights the bind-pose vertex.
// Colors 0..255.
struct SLT2ModelLightMS
{
	float			m_Ambient[3];			// the light-grid sample
	float			m_Sun[3];				// the sun color (zero when the sun gate fails)
	float			m_SunDir[3];			// toward the sun, model space, times the sun amount
	unsigned		m_nLights;				// at most LT2MODELLIGHT_NUM_LIGHTS
	float			m_LightPos[LT2MODELLIGHT_NUM_LIGHTS][3];	// model space
	float			m_LightRadius[LT2MODELLIGHT_NUM_LIGHTS];
	float			m_LightColor[LT2MODELLIGHT_NUM_LIGHTS][3];	// after the cone blend
	float			m_ObjectColor[3];		// 0..1
	float			m_LightAdd[3];			// the model hook's light add
	float			m_fAlpha;				// the vertex alpha, 0..1
};

// Constant registers the packing below fills: c7 .. c57
#define LT2MODELLIGHT_C_FIRST	7
#define LT2MODELLIGHT_C_COUNT	(LT2MODELLIGHT_C_LIGHT0 + 3 * LT2MODELLIGHT_NUM_LIGHTS - LT2MODELLIGHT_C_FIRST)

// Packs SLT2ModelLightMS into c7 .. c57 (pOut holds LT2MODELLIGHT_C_COUNT * 4 floats). The shader computes, per vertex,
//   base + sun * max(0, N.S) + sum color_i * max(0, 1 - |v - P_i|^2 / r_i^2) * max(0, N.L_i)
// so the object color, the light add and the 1/255 go in here:
//   base  = (ambient * objcol + add) / 255      LT2's vBase
//   sun   = (sun - ambient) * objcol / 255      vLit - vBase
//   color = light * objcol / 255
// and L_i is the unit model-space direction from the origin to the light, one direction per model.
inline void LT2PackModelLight(const SLT2ModelLightMS &m, float *pOut)
{
	for (int i = 0; i < LT2MODELLIGHT_C_COUNT * 4; ++i)
		pOut[i] = 0.0f;

	float *c7 = pOut, *c8 = pOut + 4, *c9 = pOut + 8;
	for (int k = 0; k < 3; ++k)
	{
		c7[k] = (m.m_Ambient[k] * m.m_ObjectColor[k] + m.m_LightAdd[k]) * (1.0f / 255.0f);
		c8[k] = (m.m_Sun[k] - m.m_Ambient[k]) * m.m_ObjectColor[k] * (1.0f / 255.0f);
		c9[k] = m.m_SunDir[k];
	}
	c7[3] = m.m_fAlpha;

	unsigned n = m.m_nLights < LT2MODELLIGHT_NUM_LIGHTS ? m.m_nLights : LT2MODELLIGHT_NUM_LIGHTS;
	for (unsigned i = 0; i < n; ++i)
	{
		float *p = pOut + 4 * (LT2MODELLIGHT_C_LIGHT0 - LT2MODELLIGHT_C_FIRST + 3 * i);
		float *d = p + 4, *c = p + 8;
		const float *P = m.m_LightPos[i];
		float r = m.m_LightRadius[i];
		p[0] = P[0]; p[1] = P[1]; p[2] = P[2];
		p[3] = (r > 0.0f) ? 1.0f / (r * r) : 0.0f;

		float fMag = P[0] * P[0] + P[1] * P[1] + P[2] * P[2];
		if (fMag > 0.0f && r > 0.0f)
		{
			// LT2's normalize, x * (1 / |x|)
			float fInv = 1.0f / sqrtf(fMag);
			d[0] = P[0] * fInv; d[1] = P[1] * fInv; d[2] = P[2] * fInv;
			for (int k = 0; k < 3; ++k)
				c[k] = m.m_LightColor[i][k] * m.m_ObjectColor[k] * (1.0f / 255.0f);
		}
		// A light at the model's origin has no direction. LT2's L.N is 0 and it adds nothing, which zero color reproduces.
	}
}

// One 4x4 row-vector matrix (D3DMATRIX layout, m[row][col]) as the shader reads it: register j holds column j,
// so dp4(v, c_j) is (v * M)_j
inline void LT2PackColumns(const float m[4][4], int nCols, float *pOut)
{
	for (int j = 0; j < nCols; ++j)
		for (int i = 0; i < 4; ++i)
			pOut[4 * j + i] = m[i][j];
}

#endif
