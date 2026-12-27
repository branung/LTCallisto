// Runs the engine's ABC -> LTB conversion over a LithTech 1.0 or 2.x model and writes
// the image out for replay through Model::Load and a vertex-by-vertex diff

#include "bdefs.h"
#include "model_abc.h"
#include "iltstream.h"
#include "genltstream.h"

#ifdef main
#undef main
#endif

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


void* dalloc(size_t size)   { return malloc(size); }
void* dalloc_z(size_t size) { void *p = malloc(size); if (p) memset(p, 0, size); return p; }
void  dfree(void *ptr)      { free(ptr); }

void dsi_OnReturnError(int err) {}

int32 g_bPaletteReport = 0;
// LT2AnimTransition is off, so every model converts to the bytes it always has
int32 g_bLT2AnimTransition = 0;

void dsi_PrintToConsole(const char *pMsg, ...)
{
	va_list args;
	va_start(args, pMsg);
	vprintf(pMsg, args);
	va_end(args);
	printf("\n");
}


class CFileStream : public CGenLTStream
{
public:

	CFileStream(FILE *fp, uint32 len) : m_fp(fp), m_Len(len), m_Status(LT_OK) {}

	virtual void Release() {}

	virtual LTRESULT Read(void *pData, uint32 size)
	{
		if (fread(pData, 1, size, m_fp) != size)
		{
			memset(pData, 0, size);
			m_Status = LT_ERROR;
			return LT_ERROR;
		}
		return LT_OK;
	}

	virtual LTRESULT Write(const void *, uint32) { return LT_ERROR; }
	virtual LTRESULT ErrorStatus() { return m_Status; }

	virtual LTRESULT SeekTo(uint32 offset)
	{
		return fseek(m_fp, (long)offset, SEEK_SET) == 0 ? LT_OK : LT_ERROR;
	}

	virtual LTRESULT GetPos(uint32 *pOff) { *pOff = (uint32)ftell(m_fp); return LT_OK; }
	virtual LTRESULT GetLen(uint32 *pLen) { *pLen = m_Len; return LT_OK; }

private:

	FILE     *m_fp;
	uint32    m_Len;
	LTRESULT  m_Status;
};


// --check-v12: how many of each model's vertices its own weights reconstruct, totaled over every file
static int check_v12(int argc, char **argv)
{
	ABCV12Stats total;
	memset(&total, 0, sizeof(total));
	uint32 nModels = 0, nRejected = 0;
	uint32 aVersions[16];
	memset(aVersions, 0, sizeof(aVersions));

	for (int i = 2; i < argc; i++)
	{
		FILE *fp = fopen(argv[i], "rb");
		if (!fp)
		{
			printf("cannot open %s\n", argv[i]);
			nRejected++;
			continue;
		}

		fseek(fp, 0, SEEK_END);
		uint32 len = (uint32)ftell(fp);
		fseek(fp, 0, SEEK_SET);

		CFileStream stream(fp, len);

		ABCV12Stats st;
		LTRESULT dResult = abc_CheckV12(&stream, &st);
		fclose(fp);

		if (dResult != LT_OK)
		{
			printf("REJECT %s\n", argv[i]);
			nRejected++;
			continue;
		}

		nModels++;
		if (st.nVersion < 16)
			aVersions[st.nVersion]++;

		total.nVerts      += st.nVerts;
		total.nOK         += st.nOK;
		total.nOff        += st.nOff;
		total.nOutOfRange += st.nOutOfRange;
		total.nDegenerate += st.nDegenerate;
		total.nOverCap    += st.nOverCap;
		total.nZeroWeight += st.nZeroWeight;
		total.nPieces     += st.nPieces;
		if (st.nMaxWeights > total.nMaxWeights)
			total.nMaxWeights = st.nMaxWeights;
	}

	printf("\nmodels parsed: %u   rejected: %u\n", nModels, nRejected);
	printf("versions:");
	for (uint32 v = 0; v < 16; v++)
	{
		if (aVersions[v])
			printf(" %u x%u", v, aVersions[v]);
	}
	printf("\npieces: %u   most weights on one vertex: %u\n",
	       total.nPieces, total.nMaxWeights);
	printf("vertices: %u   over Jupiter's 4-bone cap: %u (%.3f%%)\n",
	       total.nVerts, total.nOverCap,
	       total.nVerts ? 100.0 * total.nOverCap / total.nVerts : 0.0);
	if (total.nZeroWeight)
		printf("  v13 morph vertices with no weight, bound to node 0: %u\n",
		       total.nZeroWeight);

	const double fPct = total.nVerts
	                  ? 100.0 * total.nOK / total.nVerts : 0.0;
	printf("\nskinning identity: pos == sum(M[node] . (loc, bias)) / sum(w)\n");
	printf("  reconstructed: %u of %u (%.2f%%)   off: %u   "
	       "out of range: %u   degenerate: %u\n",
	       total.nOK, total.nVerts, fPct,
	       total.nOff, total.nOutOfRange, total.nDegenerate);

	// A floor that catches a broken weight or node matrix read, not float noise
	if (!nModels || fPct < 99.0)
	{
		printf("\nFAIL: the reader does not reproduce the identity\n");
		return 1;
	}
	if (nRejected)
	{
		printf("\nFAIL: %u model(s) rejected\n", nRejected);
		return 1;
	}

	printf("\nOK: every section parsed and the skinning identity holds\n");
	return 0;
}


int main(int argc, char **argv)
{
	if (argc >= 3 && strcmp(argv[1], "--check-v12") == 0)
		return check_v12(argc, argv);

	if (argc < 3)
	{
		printf("Usage: testModelABC <input.abc> <output.ltb>\n"
		       "       testModelABC --check-v12 <model.abc> [model.abc ...]\n");
		return 2;
	}

	FILE *fp = fopen(argv[1], "rb");
	if (!fp)
	{
		printf("FAIL: cannot open %s\n", argv[1]);
		return 1;
	}

	fseek(fp, 0, SEEK_END);
	uint32 len = (uint32)ftell(fp);
	fseek(fp, 0, SEEK_SET);

	CFileStream stream(fp, len);

	uint8 *pImage = NULL;
	uint32 nImageSize = 0;

	LTRESULT dResult = abc_BuildLTBImage(&stream, &pImage, &nImageSize);
	fclose(fp);

	if (dResult != LT_OK || !pImage)
	{
		printf("FAIL: abc_BuildLTBImage returned %d\n", (int)dResult);
		return 1;
	}

	FILE *out = fopen(argv[2], "wb");
	if (!out)
	{
		printf("FAIL: cannot write %s\n", argv[2]);
		delete[] pImage;
		return 1;
	}

	fwrite(pImage, 1, nImageSize, out);
	fclose(out);
	delete[] pImage;

	printf("OK %u bytes\n", nImageSize);
	return 0;
}
