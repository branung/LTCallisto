// testLT2CustomDraw --selftest
//
// CLT2CustomDraw's state translations, checked against two tables written
// apart from it: what LT2's canvas SetState programs for each LTRSTATE_
// value, and what ILTDrawPrim's SetBlendMode and SetColorOp program.
//
// Blends are compared by evaluating both on sample colors, so two factor
// pairs that make the same blend agree. The calibration at the end feeds the
// comparison a wrong answer and requires it to notice.

#include "lt2_customdraw.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

namespace
{
    int g_nOk = 0, g_nFail = 0;

    void Check(bool b, const char *pWhat)
    {
        if (b) { g_nOk++; printf("  ok  %s\n", pWhat); }
        else   { g_nFail++; printf("  FAIL  %s\n", pWhat); }
    }

    // D3D blend factors, as numbers we can evaluate.
    enum EFactor { F_ZERO, F_ONE, F_SRCCOLOR, F_INVSRCCOLOR, F_SRCALPHA, F_INVSRCALPHA,
                   F_DESTCOLOR, F_INVDESTCOLOR };

    struct SBlend { bool bEnable; EFactor src, dst; };

    // LT2's table
    EFactor LT2Factor(uint32 v)
    {
        switch (v)
        {
        case LTBLEND_SRCALPHA:      return F_SRCALPHA;
        case LTBLEND_INVSRCALPHA:   return F_INVSRCALPHA;
        case LTBLEND_SRCCOLOR:      return F_SRCCOLOR;
        case LTBLEND_INVSRCCOLOR:   return F_INVSRCCOLOR;
        case LTBLEND_ZERO:          return F_ZERO;
        }
        return F_ONE;
    }

    // Jupiter's table, from SetBlendMode
    SBlend JupiterBlend(ELTBlendMode m)
    {
        SBlend b = { true, F_ONE, F_ZERO };
        switch (m)
        {
        case DRAWPRIM_NOBLEND:                 b.bEnable = false; break;
        case DRAWPRIM_BLEND_ADD:               b.src = F_ONE;          b.dst = F_ONE; break;
        case DRAWPRIM_BLEND_SATURATE:          b.src = F_INVDESTCOLOR; b.dst = F_ONE; break;
        case DRAWPRIM_BLEND_MOD_SRCALPHA:      b.src = F_SRCALPHA;     b.dst = F_INVSRCALPHA; break;
        case DRAWPRIM_BLEND_MOD_SRCCOLOR:      b.src = F_SRCCOLOR;     b.dst = F_INVSRCCOLOR; break;
        case DRAWPRIM_BLEND_MOD_DSTCOLOR:      b.src = F_DESTCOLOR;    b.dst = F_INVDESTCOLOR; break;
        case DRAWPRIM_BLEND_MUL_SRCCOL_DSTCOL: b.src = F_SRCCOLOR;     b.dst = F_DESTCOLOR; break;
        case DRAWPRIM_BLEND_MUL_SRCALPHA_ONE:  b.src = F_SRCALPHA;     b.dst = F_ONE; break;
        case DRAWPRIM_BLEND_MUL_SRCALPHA:      b.src = F_SRCALPHA;     b.dst = F_ZERO; break;
        case DRAWPRIM_BLEND_MUL_SRCCOL_ONE:    b.src = F_SRCCOLOR;     b.dst = F_ONE; break;
        case DRAWPRIM_BLEND_MUL_DSTCOL_ZERO:   b.src = F_DESTCOLOR;    b.dst = F_ZERO; break;
        }
        return b;
    }

    float Factor(EFactor f, float cs, float as, float cd)
    {
        switch (f)
        {
        case F_ZERO:         return 0.0f;
        case F_ONE:          return 1.0f;
        case F_SRCCOLOR:     return cs;
        case F_INVSRCCOLOR:  return 1.0f - cs;
        case F_SRCALPHA:     return as;
        case F_INVSRCALPHA:  return 1.0f - as;
        case F_DESTCOLOR:    return cd;
        case F_INVDESTCOLOR: return 1.0f - cd;
        }
        return 0.0f;
    }

    float Eval(const SBlend &b, float cs, float as, float cd)
    {
        if (!b.bEnable) return cs;
        return cs * Factor(b.src, cs, as, cd) + cd * Factor(b.dst, cs, as, cd);
    }

    bool SameBlend(const SBlend &a, const SBlend &b)
    {
        static const float s[] = { 0.0f, 0.13f, 0.5f, 0.77f, 1.0f };
        for (int i = 0; i < 5; i++) for (int j = 0; j < 5; j++) for (int k = 0; k < 5; k++)
            if (fabsf(Eval(a, s[i], s[j], s[k]) - Eval(b, s[i], s[j], s[k])) > 1e-5f)
                return false;
        return true;
    }

    // Color stage: LT2's op conversion, then the D3D op
    float LT2Color(uint32 op, float t, float d)
    {
        switch (op)
        {
        case LTOP_SELECTTEXTURE: return t;
        case LTOP_SELECTDIFFUSE: return d;
        case LTOP_ADD:           return t + d;
        case LTOP_ADDSIGNED:     return t + d - 0.5f;
        case LTOP_MODULATE:
        default:                 return t * d;
        }
    }

    // Jupiter's SetColorOp (ARG1 texture, ARG2 current = diffuse at stage 0).
    float JupiterColor(ELTColorOp op, float t, float d)
    {
        switch (op)
        {
        case DRAWPRIM_NOCOLOROP: return d;
        case DRAWPRIM_MODULATE:  return t * d;
        case DRAWPRIM_ADD:       return t + d;
        case DRAWPRIM_DECAL:     return t;
        }
        return -1.0f;
    }

    bool SameColor(uint32 lt2Op, ELTColorOp jOp)
    {
        static const float s[] = { 0.0f, 0.3f, 0.6f, 1.0f };
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
            if (fabsf(LT2Color(lt2Op, s[i], s[j]) - JupiterColor(jOp, s[i], s[j])) > 1e-5f)
                return false;
        return true;
    }

    const ELTBlendMode kAllModes[] = {
        DRAWPRIM_NOBLEND, DRAWPRIM_BLEND_ADD, DRAWPRIM_BLEND_SATURATE, DRAWPRIM_BLEND_MOD_SRCALPHA,
        DRAWPRIM_BLEND_MOD_SRCCOLOR, DRAWPRIM_BLEND_MOD_DSTCOLOR, DRAWPRIM_BLEND_MUL_SRCCOL_DSTCOL,
        DRAWPRIM_BLEND_MUL_SRCALPHA_ONE, DRAWPRIM_BLEND_MUL_SRCALPHA, DRAWPRIM_BLEND_MUL_SRCCOL_ONE,
        DRAWPRIM_BLEND_MUL_DSTCOL_ZERO };
}


static int SelfTest()
{
    char buf[256];

    // 1. Every (enable, src, dest) LT2 can be given, 0..7 each.
    int nExact = 0, nFallback = 0, nWrong = 0;
    for (uint32 en = 0; en < 2; en++)
    for (uint32 src = 0; src < 8; src++)
    for (uint32 dst = 0; dst < 8; dst++)
    {
        SBlend lt2 = { en != 0, LT2Factor(src), LT2Factor(dst) };
        ELTBlendMode chosen = CLT2CustomDraw::BlendFor(en, src, dst);

        bool bRepresentable = false;
        for (unsigned m = 0; m < sizeof(kAllModes) / sizeof(kAllModes[0]); m++)
            if (SameBlend(lt2, JupiterBlend(kAllModes[m]))) bRepresentable = true;

        if (bRepresentable)
        {
            if (SameBlend(lt2, JupiterBlend(chosen))) nExact++;
            else { nWrong++; printf("    wrong: en %u src %u dst %u -> mode %d\n", en, src, dst, (int)chosen); }
        }
        else
        {
            if (chosen == DRAWPRIM_BLEND_MOD_SRCALPHA) nFallback++;
            else { nWrong++; printf("    no fallback: en %u src %u dst %u -> mode %d\n", en, src, dst, (int)chosen); }
        }
    }
    sprintf(buf, "blend: %d of 128 LT2 states exact, %d with no Jupiter pair fall back, %d wrong",
            nExact, nFallback, nWrong);
    Check(nWrong == 0, buf);

    // The two the effects actually use, named, because they are the point.
    Check(SameBlend(SBlend{ true, F_ONE, F_ONE },
                    JupiterBlend(CLT2CustomDraw::BlendFor(1, LTBLEND_ONE, LTBLEND_ONE))),
          "PolyLineFX additive (ONE/ONE) is Jupiter's ADD");
    Check(SameBlend(SBlend{ true, F_ZERO, F_SRCCOLOR },
                    JupiterBlend(CLT2CustomDraw::BlendFor(1, LTBLEND_ZERO, LTBLEND_SRCCOLOR))),
          "PolyLineFX multiply (ZERO/SRCCOLOR) is Cs*Cd");
    Check(!SameBlend(SBlend{ true, F_ZERO, F_SRCCOLOR }, JupiterBlend(DRAWPRIM_BLEND_MOD_SRCCOLOR)),
          "...and NOLF2's choice for it, MOD_SRCCOLOR, is a different blend");

    // 2. Z.
    Check(CLT2CustomDraw::ZFor(1, 1) == DRAWPRIM_ZRW, "Z read+write is ZRW");
    Check(CLT2CustomDraw::ZFor(1, 0) == DRAWPRIM_ZRO, "Z read only is ZRO (PolyLineFX bNoZ)");
    Check(CLT2CustomDraw::ZFor(0, 1) == DRAWPRIM_NOZ && CLT2CustomDraw::ZFor(0, 0) == DRAWPRIM_NOZ,
          "ZENABLE off is NOZ whatever the write state");

    // 3. Color ops: every value 0..7, with ADDSIGNED the one known exception
    int nColorOk = 0, nColorBad = 0;
    for (uint32 op = 0; op < 8; op++)
    {
        ELTColorOp j = CLT2CustomDraw::ColorOpFor(op);
        if (op == LTOP_ADDSIGNED)
            continue;
        if (SameColor(op, j)) nColorOk++;
        else { nColorBad++; printf("    colour op %u -> %d differs\n", op, (int)j); }
    }
    sprintf(buf, "colour op: %d of 7 LT2 values (ADDSIGNED aside) give Jupiter's colour exactly, %d differ",
            nColorOk, nColorBad);
    Check(nColorBad == 0, buf);
    Check(CLT2CustomDraw::ColorOpFor(LTOP_ADDSIGNED) == DRAWPRIM_ADD, "ADDSIGNED draws as ADD (documented)");

    // 4. The contract for recorded state: GetState answers what SetState was
    //    given, out of range is LT_ERROR, a short fan is LT_ERROR.
    CLT2CustomDraw draw;
    uint32 v = 0;
    Check(draw.SetState(LTRSTATE_SRCBLEND, 99) == LT_OK && draw.GetState(LTRSTATE_SRCBLEND, v) == LT_OK && v == 99,
          "GetState returns the value given, not the one applied (99 -> ONE on the device)");
    Check(draw.SetState((LTRState)NUM_LTRSTATES, 1) == LT_ERROR, "SetState out of range is LT_ERROR");
    Check(draw.GetState((LTRState)NUM_LTRSTATES, v) == LT_ERROR, "GetState out of range is LT_ERROR");
    LTVertex two[2];
    Check(draw.DrawPrimitive(two, 2, 0) == LT_ERROR, "a fan of two vertices is LT_ERROR");
    float u = 0, w = 0;
    Check(draw.GetTexelSize(u, w) == LT_OK && u == 1.0f && w == 1.0f, "no texture: one texel is the whole texture");

    // 5. Calibration: the comparison must catch a wrong mapping.
    Check(!SameBlend(SBlend{ true, F_ONE, F_ONE }, JupiterBlend(DRAWPRIM_BLEND_MOD_SRCALPHA)),
          "calibration: ONE/ONE against MOD_SRCALPHA is caught");
    Check(!SameColor(LTOP_SELECTTEXTURE, DRAWPRIM_MODULATE),
          "calibration: SELECTTEXTURE against MODULATE is caught");

    printf("%s: %d ok, %d failed\n", g_nFail ? "FAIL" : "PASS", g_nOk, g_nFail);
    return g_nFail ? 1 : 0;
}


int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0)
        return SelfTest();
    printf("usage: testLT2CustomDraw --selftest\n");
    return 2;
}
