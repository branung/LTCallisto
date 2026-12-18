/*!
    lt2_lt2defaults.cpp: the LT2 set, declared once with each row's sides, and a walker per side.
    Compiled into both LT2Compat targets. It holds no interface, only the pointer the game hands it.
*/

#include <stdio.h>
#include <string.h>

#include "iltclient.h"
#include "iltserver.h"
#include "lt2_lt2defaults.h"


// The LT2 set. The client walker gives each row a '-' prefix and the server walker gives none.
static const LT2Knob s_aLT2Set[] =
{
    //! The engine era, selecting the LT2 era's implementations on both sides
    { "EngineEra",               "3", LT2_BOTH },

    //! The light grid gives the y+1 row the weight t
    { "LT1LightTableY",          "1", LT2_CLIENT },

    //! A WorldModel is translucent from polygon 0's SURF_TRANSPARENT, and translucent faces aren't culled
    { "LT1WorldSort",            "1", LT2_CLIENT },
    { "LT1WorldCull",            "1", LT2_CLIENT },

    //! A polygrid's xScale is world units per texel and its pan is in texels; no polygrid is culled
    { "LT1PolyGridTexCoords",    "1", LT2_CLIENT },
    { "LT1PolyGridCull",         "1", LT2_CLIENT },

    //! LT2's object resize: three probes per axis, Y-X-Z order, partial resizes kept
    { "LT2ObjectDims",           "1", LT2_CLIENT },

    //! A translucent WorldModel whose polygon 0 is SURF_ADDITIVE draws ONE/ONE with fog color 0
    { "LT2WorldModelAdditive",   "1", LT2_CLIENT },

    //! Dynamic lights reach the world unless they carry FLAG_ONLYLIGHTOBJECTS
    { "DynamicLightWorld",       "1", LT2_CLIENT },

    //! Doubles a model's color under Saturate, which is off by default
    { "ModelSaturation",         "2", LT2_CLIENT },

    //! LT2's model light law: sun lerp from grid ambient, point lights as one directional light each
    { "LT2ModelLights",          "1", LT2_CLIENT },
};


// Prints the walker's line naming every row it applied. CPrint formats into 512 bytes, and on Linux
// without a bound, so a set prints as lines of at most kKnobLineMax characters.
static const int kKnobLineMax = 400;

template <class T>
static void PrintKnobLines(T *p, const char *pszSet, const char *pszSide, const LT2Knob *pa, unsigned n, unsigned nSide)
{
    unsigned nApplied = 0;
    for (unsigned i = 0; i < n; ++i)
        if (pa[i].nSides & nSide)
            ++nApplied;
    char szLine[kKnobLineMax + 64];
    int nLen = snprintf(szLine, sizeof(szLine), "LT2Compat: %s %s set applied (%u) --", pszSet, pszSide, nApplied);
    for (unsigned i = 0; i < n; ++i)
    {
        if (!(pa[i].nSides & nSide))
            continue;
        char szItem[160];
        int nItem = snprintf(szItem, sizeof(szItem), " %s=%s", pa[i].pszName, pa[i].pszValue);
        if (nItem >= (int)sizeof(szItem))
            nItem = (int)sizeof(szItem) - 1;
        if (nLen + nItem > kKnobLineMax)
        {
            p->CPrint("%s", szLine);
            nLen = snprintf(szLine, sizeof(szLine), "LT2Compat: %s %s set, continued --", pszSet, pszSide);
        }
        memcpy(szLine + nLen, szItem, nItem + 1);
        nLen += nItem;
    }
    p->CPrint("%s", szLine);
}


void LT2Compat_ApplyLT2ClientKnobs(ILTClient *pClientDE, const char *pszSet, const LT2Knob *pa, unsigned n)
{
    if (!pClientDE || !pa)
        return;

    /*
        The '-' prefix sets each variable without VARFLAG_SAVE, so none is written into autoexec.cfg.
        They are properties of the engine build, not user settings.
    */
    char sz[160];
    for (unsigned i = 0; i < n; ++i)
    {
        if (!(pa[i].nSides & LT2_CLIENT))
            continue;
        snprintf(sz, sizeof(sz), "-%s %s", pa[i].pszName, pa[i].pszValue);
        pClientDE->RunConsoleString(sz);
    }

    PrintKnobLines(pClientDE, pszSet, "client", pa, n, LT2_CLIENT);
}


void LT2Compat_ApplyLT2ServerKnobs(ILTServer *pServerDE, const char *pszSet, const LT2Knob *pa, unsigned n)
{
    if (!pServerDE || !pa)
        return;

    // No prefix, because RunGameConString takes the bare name
    char sz[160];
    for (unsigned i = 0; i < n; ++i)
    {
        if (!(pa[i].nSides & LT2_SERVER))
            continue;
        snprintf(sz, sizeof(sz), "%s %s", pa[i].pszName, pa[i].pszValue);
        pServerDE->RunGameConString(sz);
    }

    PrintKnobLines(pServerDE, pszSet, "server", pa, n, LT2_SERVER);
}


void LT2Compat_ApplyLT2ClientDefaults(ILTClient *pClientDE)
{
    LT2Compat_ApplyLT2ClientKnobs(pClientDE, "LT2", s_aLT2Set, sizeof(s_aLT2Set) / sizeof(s_aLT2Set[0]));
}


void LT2Compat_ApplyLT2ServerDefaults(ILTServer *pServerDE)
{
    // No row but EngineEra carries LT2_SERVER
    LT2Compat_ApplyLT2ServerKnobs(pServerDE, "LT2", s_aLT2Set, sizeof(s_aLT2Set) / sizeof(s_aLT2Set[0]));
}
