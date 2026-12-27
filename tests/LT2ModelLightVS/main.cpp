// testLT2ModelLightVS draws LT2's model-light vertex shaders (lt2modellight_vs.h) on a real D3D9 device and checks
// what they compute against the law evaluated here, independently, in double precision.
//
//   testLT2ModelLightVS            (Linux: needs a display, run it under Xvfb;
//                                   Windows: native D3D9, in a window never shown)
//
// Run it on Windows as well as on dxvk, because the D3D9 runtime validates the bytecode and dxvk does not
//
// Two checks per shader (2, 3 and 4 bones per vertex):
//
//   lighting  Each vertex is a one-pixel POINT on its own pixel, every fourth pixel, with an identity palette and
//             view x projection, so its position is both where it lands and the model-space point LT2 lights.
//             Random normals, sun, ambient, object color, light add and sixteen random lights. The pixel read
//             back must be the law's color, clamped at 255, to within one step per channel.
//   skinning  A random palette of eight 4x3 matrices and random weights and indices. Each vertex is solved
//             backwards so that, if the shader blends the palette as the fixed pipeline's indexed vertex
//             blending does, it lands on a chosen pixel. The pixel must be lit.
//
// With a wrong shader (the light term's sign flipped, or the last bone's weight taken as the first's) it fails.
// --calibrate runs both.

#ifdef _WIN32
#include <windows.h>
#else
#include <SDL.h>
#endif
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include <d3d9.h>

#include "lt2modellight.h"

namespace {

const int W = 128, H = 128, STEP = 4;

struct Vtx
{
	float pos[3];
	float w[3];          // only the first (bpv - 1) are in the stream
	unsigned char idx[4];
	float nrm[3];
	float uv[2];
};

unsigned g_seed = 12345;
// --calibrate: 1 expects the light term with its sign flipped, 2 solves the
// skin with the last bone's weight given to the first index. Both are wrong, and
// both must make their check fail.
int g_nCalibrate = 0;
float Rand01() { g_seed = g_seed * 1664525u + 1013904223u; return (g_seed >> 8) * (1.0f / 16777216.0f); }
float Rand(float a, float b) { return a + (b - a) * Rand01(); }

void RandUnit(float v[3])
{
	for (;;)
	{
		v[0] = Rand(-1, 1); v[1] = Rand(-1, 1); v[2] = Rand(-1, 1);
		float m = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
		if (m > 0.01f && m <= 1.0f) { m = 1.0f / sqrtf(m); v[0] *= m; v[1] *= m; v[2] *= m; return; }
	}
}

// The law, evaluated directly and not through LT2PackModelLight
void LawColour(const SLT2ModelLightMS &m, const float v[3], const float n[3], double out[3])
{
	double d = n[0] * m.m_SunDir[0] + n[1] * m.m_SunDir[1] + n[2] * m.m_SunDir[2];
	for (int k = 0; k < 3; ++k)
	{
		double base = (double)m.m_Ambient[k] * m.m_ObjectColor[k] + m.m_LightAdd[k];
		double lit = (double)m.m_Sun[k] * m.m_ObjectColor[k] + m.m_LightAdd[k];
		out[k] = d > 0.0 ? base + (lit - base) * d : base;
	}
	for (unsigned i = 0; i < m.m_nLights; ++i)
	{
		const float *P = m.m_LightPos[i];
		double len = sqrt((double)P[0] * P[0] + (double)P[1] * P[1] + (double)P[2] * P[2]);
		if (len == 0.0) continue;
		double r2 = (double)m.m_LightRadius[i] * m.m_LightRadius[i];
		double dot = (n[0] * P[0] + n[1] * P[1] + n[2] * P[2]) / len;
		if (dot <= 0.0) continue;
		double dx = v[0] - P[0], dy = v[1] - P[1], dz = v[2] - P[2];
		double d2 = dx * dx + dy * dy + dz * dz;
		if (d2 >= r2) continue;
		double f = (r2 - d2) / r2 * dot;
		for (int k = 0; k < 3; ++k)
			out[k] += (g_nCalibrate == 1 ? -1.0 : 1.0) * (double)m.m_LightColor[i][k] * m.m_ObjectColor[k] * f;
	}
	for (int k = 0; k < 3; ++k)
		out[k] = out[k] < 0.0 ? 0.0 : (out[k] > 255.0 ? 255.0 : out[k]);
}

IDirect3DVertexDeclaration9 *MakeDecl(IDirect3DDevice9 *dev, int bpv)
{
	// The engine's indexed-blend FVF, XYZB{bpv} | LASTBETA_UBYTE4 | NORMAL | TEX1, declared as the renderer declares it
	const BYTE wtype = (BYTE)(D3DDECLTYPE_FLOAT1 + (bpv - 2));
	const WORD wofs = 12, iofs = (WORD)(12 + 4 * (bpv - 1)), nofs = (WORD)(iofs + 4), tofs = (WORD)(nofs + 12);
	D3DVERTEXELEMENT9 el[] = {
		{ 0, 0,    D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
		{ 0, wofs, wtype,              D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
		{ 0, iofs, D3DDECLTYPE_UBYTE4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
		{ 0, nofs, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
		{ 0, tofs, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
		D3DDECL_END()
	};
	IDirect3DVertexDeclaration9 *d = nullptr;
	return SUCCEEDED(dev->CreateVertexDeclaration(el, &d)) ? d : nullptr;
}

// Serialize to the stream layout: position, (bpv - 1) weights, indices, normal, uv.
std::vector<unsigned char> Pack(const std::vector<Vtx> &v, int bpv, int *pStride)
{
	const int stride = 12 + 4 * (bpv - 1) + 4 + 12 + 8;
	std::vector<unsigned char> out(v.size() * stride);
	for (size_t i = 0; i < v.size(); ++i)
	{
		unsigned char *p = &out[i * stride];
		memcpy(p, v[i].pos, 12); p += 12;
		memcpy(p, v[i].w, 4 * (bpv - 1)); p += 4 * (bpv - 1);
		memcpy(p, v[i].idx, 4); p += 4;
		memcpy(p, v[i].nrm, 12); p += 12;
		memcpy(p, v[i].uv, 8);
	}
	*pStride = stride;
	return out;
}

bool ReadBack(IDirect3DDevice9 *dev, std::vector<unsigned> &px)
{
	IDirect3DSurface9 *bb = nullptr, *sys = nullptr;
	bool ok = false;
	if (SUCCEEDED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) &&
		SUCCEEDED(dev->CreateOffscreenPlainSurface(W, H, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &sys, nullptr)) &&
		SUCCEEDED(dev->GetRenderTargetData(bb, sys)))
	{
		D3DLOCKED_RECT lr;
		if (SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY)))
		{
			px.resize(W * H);
			for (int y = 0; y < H; ++y)
				memcpy(&px[y * W], (const unsigned char *)lr.pBits + y * lr.Pitch, W * 4);
			sys->UnlockRect();
			ok = true;
		}
	}
	if (sys) sys->Release();
	if (bb) bb->Release();
	return ok;
}

const unsigned kBackground = 0x00FF00FF;   // magenta: no law color here is exactly it

// The pixel a point at grid cell (gx, gy) landed on: its own, or a neighbor
// if the rasterizer rounded the center the other way.
bool FindPoint(const std::vector<unsigned> &px, int cx, int cy, unsigned *pOut)
{
	for (int dy = -1; dy <= 1; ++dy)
		for (int dx = -1; dx <= 1; ++dx)
		{
			int x = cx + dx, y = cy + dy;
			if (x < 0 || y < 0 || x >= W || y >= H) continue;
			unsigned c = px[y * W + x] & 0x00FFFFFF;
			if (c != kBackground) { *pOut = c; return true; }
		}
	return false;
}

void ClipOf(int px, int py, float out[3])
{
	// D3D9 puts pixel centers on integer window coordinates.
	out[0] = 2.0f * px / W - 1.0f;
	out[1] = 1.0f - 2.0f * py / H;
	out[2] = 0.5f;
}

void SetCommon(IDirect3DDevice9 *dev)
{
	// c1-c4 identity view x projection; c5 view z; c6 fog (unused here)
	float vp[4][4] = { {1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,1} }, cols[16];
	LT2PackColumns(vp, 4, cols);
	dev->SetVertexShaderConstantF(1, cols, 4);
	float c5[4] = { 0, 0, 1, 0 }, c6[4] = { 1, 1, 0, 0 };
	dev->SetVertexShaderConstantF(5, c5, 1);
	dev->SetVertexShaderConstantF(6, c6, 1);
	dev->SetRenderState(D3DRS_LIGHTING, FALSE);
	dev->SetRenderState(D3DRS_ZENABLE, FALSE);
	dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
	dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
	dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	dev->SetTexture(0, nullptr);
}

bool Draw(IDirect3DDevice9 *dev, const std::vector<Vtx> &v, int bpv, std::vector<unsigned> &px)
{
	int stride = 0;
	std::vector<unsigned char> data = Pack(v, bpv, &stride);
	dev->Clear(0, nullptr, D3DCLEAR_TARGET, kBackground, 1.0f, 0);
	dev->BeginScene();
	HRESULT hr = dev->DrawPrimitiveUP(D3DPT_POINTLIST, (UINT)v.size(), data.data(), stride);
	dev->EndScene();
	return SUCCEEDED(hr) && ReadBack(dev, px);
}

// Lighting: identity palette in slot 0, every index 0.
int CheckLighting(IDirect3DDevice9 *dev, int bpv, bool bQuiet)
{
	SLT2ModelLightMS m = {};
	for (int k = 0; k < 3; ++k)
	{
		m.m_Ambient[k] = Rand(0, 120);
		m.m_Sun[k] = Rand(0, 255);
		m.m_ObjectColor[k] = Rand(0.4f, 2.0f);
		m.m_LightAdd[k] = Rand(0, 30);
	}
	RandUnit(m.m_SunDir);
	float amount = Rand(0.3f, 1.0f);
	for (int k = 0; k < 3; ++k) m.m_SunDir[k] *= amount;
	m.m_nLights = LT2MODELLIGHT_NUM_LIGHTS;
	for (unsigned i = 0; i < m.m_nLights; ++i)
	{
		for (int k = 0; k < 3; ++k)
		{
			m.m_LightPos[i][k] = Rand(-1.3f, 1.3f);
			m.m_LightColor[i][k] = Rand(0, 255);
		}
		m.m_LightRadius[i] = Rand(0.3f, 2.0f);
	}
	m.m_fAlpha = 1.0f;

	float consts[LT2MODELLIGHT_C_COUNT * 4];
	LT2PackModelLight(m, consts);
	dev->SetVertexShaderConstantF(LT2MODELLIGHT_C_FIRST, consts, LT2MODELLIGHT_C_COUNT);
	float pal[12];
	float id[4][4] = { {1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,1} };
	LT2PackColumns(id, 3, pal);
	dev->SetVertexShaderConstantF(LT2MODELLIGHT_C_PALETTE, pal, 3);

	std::vector<Vtx> v;
	for (int gy = STEP / 2; gy < H; gy += STEP)
		for (int gx = STEP / 2; gx < W; gx += STEP)
		{
			Vtx t = {};
			ClipOf(gx, gy, t.pos);
			RandUnit(t.nrm);
			for (int k = 0; k < bpv - 1; ++k) t.w[k] = Rand(0.0f, 1.0f / bpv);
			v.push_back(t);
		}

	std::vector<unsigned> px;
	if (!Draw(dev, v, bpv, px)) { printf("  bpv %d lighting: draw failed\n", bpv); return 1; }

	int bad = 0, missing = 0, worst = 0;
	size_t i = 0;
	for (int gy = STEP / 2; gy < H; gy += STEP)
		for (int gx = STEP / 2; gx < W; gx += STEP, ++i)
		{
			unsigned got;
			if (!FindPoint(px, gx, gy, &got)) { ++missing; continue; }
			double want[3];
			LawColour(m, v[i].pos, v[i].nrm, want);
			int g[3] = { (int)((got >> 16) & 0xFF), (int)((got >> 8) & 0xFF), (int)(got & 0xFF) };
			int e = 0;
			for (int k = 0; k < 3; ++k)
			{
				int d = abs(g[k] - (int)lround(want[k]));
				if (d > e) e = d;
			}
			if (e > worst) worst = e;
			if (e > 1) ++bad;
		}
	if (!bQuiet)
		printf("  bpv %d lighting: %zu vertices, %d off by more than one step, %d not drawn, worst %d\n",
			   bpv, v.size(), bad, missing, worst);
	return (bad || missing) ? 1 : 0;
}

void MatMulRow(const double a[4][4], const double b[4][4], double o[4][4])
{
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j)
		{
			o[i][j] = 0;
			for (int k = 0; k < 4; ++k) o[i][j] += a[i][k] * b[k][j];
		}
}

// Skinning: a random palette; each vertex placed so the blend lands on its pixel.
int CheckSkinning(IDirect3DDevice9 *dev, int bpv, bool bQuiet)
{
	const int NSLOT = 8;
	double M[NSLOT][4][4];
	float pal[NSLOT * 12];
	for (int s = 0; s < NSLOT; ++s)
	{
		// rotation about a random axis, a scale near 1, a small translation
		float ax[3]; RandUnit(ax);
		double a = Rand(-1.5f, 1.5f), c = cos(a), sn = sin(a), sc = Rand(0.7f, 1.3f);
		double R[3][3] = {
			{ c + ax[0]*ax[0]*(1-c),       ax[0]*ax[1]*(1-c) - ax[2]*sn, ax[0]*ax[2]*(1-c) + ax[1]*sn },
			{ ax[1]*ax[0]*(1-c) + ax[2]*sn, c + ax[1]*ax[1]*(1-c),       ax[1]*ax[2]*(1-c) - ax[0]*sn },
			{ ax[2]*ax[0]*(1-c) - ax[1]*sn, ax[2]*ax[1]*(1-c) + ax[0]*sn, c + ax[2]*ax[2]*(1-c) } };
		for (int i = 0; i < 3; ++i)
		{
			for (int j = 0; j < 3; ++j) M[s][i][j] = R[i][j] * sc;
			M[s][i][3] = 0;
		}
		M[s][3][0] = Rand(-0.3f, 0.3f); M[s][3][1] = Rand(-0.3f, 0.3f); M[s][3][2] = Rand(-0.2f, 0.2f); M[s][3][3] = 1;
		float mf[4][4];
		for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) mf[i][j] = (float)M[s][i][j];
		LT2PackColumns(mf, 3, pal + 12 * s);
	}
	dev->SetVertexShaderConstantF(LT2MODELLIGHT_C_PALETTE, pal, 3 * NSLOT);

	SLT2ModelLightMS m = {};
	for (int k = 0; k < 3; ++k) { m.m_Ambient[k] = 255; m.m_ObjectColor[k] = 1; }
	m.m_fAlpha = 1;
	float consts[LT2MODELLIGHT_C_COUNT * 4];
	LT2PackModelLight(m, consts);
	dev->SetVertexShaderConstantF(LT2MODELLIGHT_C_FIRST, consts, LT2MODELLIGHT_C_COUNT);

	std::vector<Vtx> v;
	for (int gy = STEP / 2; gy < H; gy += STEP)
		for (int gx = STEP / 2; gx < W; gx += STEP)
		{
			Vtx t = {};
			double wsum = 0, w[4];
			for (int k = 0; k < bpv - 1; ++k) { w[k] = Rand(0.05f, 0.9f / bpv); t.w[k] = (float)w[k]; wsum += t.w[k]; }
			w[bpv - 1] = 1.0 - wsum;
			for (int k = 0; k < 4; ++k) t.idx[k] = (unsigned char)(Rand01() * NSLOT) % NSLOT;
			// the blended matrix the fixed pipeline would use
			double B[4][4] = {};
			for (int k = 0; k < bpv; ++k)
			{
				const int iSlot = (g_nCalibrate == 2 && k == bpv - 1) ? t.idx[0] : t.idx[k];
				for (int i = 0; i < 4; ++i)
					for (int j = 0; j < 4; ++j)
						B[i][j] += w[k] * M[iSlot][i][j];
			}
			// solve p * B = T for p (row vector, affine: p3 * B3 + t = T)
			float T[3]; ClipOf(gx, gy, T);
			double b[3] = { T[0] - B[3][0], T[1] - B[3][1], T[2] - B[3][2] };
			double A[3][3];
			for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) A[i][j] = B[i][j];
			// p * A = b  ->  A^T p^T = b^T
			double det = A[0][0]*(A[1][1]*A[2][2]-A[2][1]*A[1][2]) - A[1][0]*(A[0][1]*A[2][2]-A[2][1]*A[0][2]) + A[2][0]*(A[0][1]*A[1][2]-A[1][1]*A[0][2]);
			if (fabs(det) < 1e-6) { continue; }
			for (int c = 0; c < 3; ++c)
			{
				// Cramer: p_c = det(A with row c replaced by b) / det(A). The
				// rows of A are the coefficients of p_0..p_2.
				double R[3][3];
				for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) R[i][j] = (i == c) ? b[j] : A[i][j];
				double dc = R[0][0]*(R[1][1]*R[2][2]-R[2][1]*R[1][2]) - R[1][0]*(R[0][1]*R[2][2]-R[2][1]*R[0][2]) + R[2][0]*(R[0][1]*R[1][2]-R[1][1]*R[0][2]);
				t.pos[c] = (float)(dc / det);
			}
			t.nrm[2] = 1;
			v.push_back(t);
		}

	std::vector<unsigned> px;
	if (!Draw(dev, v, bpv, px)) { printf("  bpv %d skinning: draw failed\n", bpv); return 1; }
	int missing = 0;
	for (int gy = STEP / 2; gy < H; gy += STEP)
		for (int gx = STEP / 2; gx < W; gx += STEP)
		{
			unsigned got;
			if (!FindPoint(px, gx, gy, &got)) ++missing;
		}
	if (!bQuiet)
		printf("  bpv %d skinning: %zu vertices, %d not where the blend puts them\n", bpv, v.size(), missing);
	return missing ? 1 : 0;
}

}  // namespace

int main(int argc, char **argv)
{
#ifdef _WIN32
	// A windowed device renders into its back buffer whether or not the window is visible, so it is never shown
	WNDCLASSA wc = {};
	wc.lpfnWndProc = DefWindowProcA;
	wc.hInstance = GetModuleHandleA(nullptr);
	wc.lpszClassName = "testLT2ModelLightVS";
	RegisterClassA(&wc);
	HWND hWnd = CreateWindowA(wc.lpszClassName, wc.lpszClassName, WS_OVERLAPPEDWINDOW, 0, 0, W, H,
							  nullptr, nullptr, wc.hInstance, nullptr);
	if (!hWnd) { printf("SKIP no window\n"); return 77; }
#else
	setenv("DXVK_WSI_DRIVER", "SDL2", 0);
	setenv("DXVK_LOG_LEVEL", "none", 0);
	if (SDL_Init(SDL_INIT_VIDEO) != 0) { printf("SKIP no display: %s\n", SDL_GetError()); return 77; }
	SDL_Window *win = SDL_CreateWindow("testLT2ModelLightVS", 0, 0, W, H, SDL_WINDOW_VULKAN);
	if (!win) { printf("SKIP no window: %s\n", SDL_GetError()); return 77; }
	HWND hWnd = (HWND)win;
#endif

	IDirect3D9 *d3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (!d3d) { printf("FAIL Direct3DCreate9\n"); return 1; }
	D3DPRESENT_PARAMETERS pp = {};
	pp.BackBufferWidth = W; pp.BackBufferHeight = H;
	pp.BackBufferFormat = D3DFMT_X8R8G8B8; pp.BackBufferCount = 1;
	pp.SwapEffect = D3DSWAPEFFECT_DISCARD; pp.hDeviceWindow = hWnd; pp.Windowed = TRUE;
	IDirect3DDevice9 *dev = nullptr;
	// MIXED, as the engine creates it (d3d_device.cpp), so the shaders run on
	// the hardware path the game will use.
	if (FAILED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, hWnd, D3DCREATE_MIXED_VERTEXPROCESSING, &pp, &dev)))
	{ printf("FAIL CreateDevice\n"); return 1; }

	const unsigned *code[3] = { g_LT2ModelLightVS_B2, g_LT2ModelLightVS_B3, g_LT2ModelLightVS_B4 };
	const bool bCalibrate = argc > 1 && strcmp(argv[1], "--calibrate") == 0;
	int fails = 0;
	for (int pass = bCalibrate ? 1 : 0; pass <= (bCalibrate ? 2 : 0); ++pass)
	for (int bpv = 2; bpv <= 4; ++bpv)
	{
		g_nCalibrate = pass;
		g_seed = 12345 + bpv;
		IDirect3DVertexShader9 *vs = nullptr;
		if (FAILED(dev->CreateVertexShader((const DWORD *)code[bpv - 2], &vs)) || !vs)
		{
			printf("FAIL bpv %d: CreateVertexShader refused the bytecode\n", bpv);
			++fails;
			continue;
		}
		IDirect3DVertexDeclaration9 *decl = MakeDecl(dev, bpv);
		if (!decl) { printf("FAIL bpv %d: CreateVertexDeclaration\n", bpv); ++fails; continue; }
		dev->SetVertexShader(vs);
		dev->SetVertexDeclaration(decl);
		SetCommon(dev);
		const int a = (!bCalibrate || pass == 1) ? CheckLighting(dev, bpv, bCalibrate) : 0;
		const int b = (!bCalibrate || pass == 2) ? CheckSkinning(dev, bpv, bCalibrate) : 0;
		if (bCalibrate)
			printf("  calibration %s, bpv %d: the check %s\n", pass == 1 ? "light sign" : "last bone", bpv,
				   (a + b) ? "FAILED, as it must" : "PASSED A WRONG SHADER");
		fails += bCalibrate ? !(a + b) : a + b;
		dev->SetVertexShader(nullptr);
		decl->Release();
		vs->Release();
	}
	if (bCalibrate)
		printf(fails ? "CALIBRATION FAILED: %d check(s) passed a wrong expectation\n" : "calibrated: 6 wrong expectations, 6 failures\n", fails);
	else
		printf(fails ? "FAILED: %d check(s)\n" : "passed: 6 checks\n", fails);
	dev->Release();
	d3d->Release();
#ifdef _WIN32
	DestroyWindow(hWnd);
#else
	SDL_DestroyWindow(win);
	SDL_Quit();
#endif
	return fails ? 1 : 0;
}
