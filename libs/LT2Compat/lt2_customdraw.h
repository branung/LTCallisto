/*!
    lt2_customdraw.h: CLT2CustomDraw, LT2's ILTCustomDraw rebuilt on Jupiter's ILTDrawPrim, for a canvas's
    draw callback. Client only. It follows LT 2.5's canvas code: LT2's canvas defaults at Begin, one world
    space triangle fan per DrawPrimitive, culling off, and GetState returning the value SetState was given.

    ILTDrawPrim cannot say three of LT2's states. A blend pair Jupiter lacks falls back to MOD_SRCALPHA,
    one value sets both the color and alpha ops so the color op decides, and texture addressing is not applied.
*/

#ifndef __LT2_CUSTOMDRAW_H__
#define __LT2_CUSTOMDRAW_H__

#ifndef __ILTCLIENT_H__
#include "iltclient.h"
#endif

#ifndef __ILTDRAWPRIM_H__
#include "iltdrawprim.h"
#endif

#include "iltcustomdraw.h"

class ILTTexInterface;

class CLT2CustomDraw : public ILTCustomDraw
{
public:

    CLT2CustomDraw();
    virtual ~CLT2CustomDraw();

    //! Opens one canvas callback with LT2's canvas defaults. False, with
    //! nothing to End, when there is no drawprim or no camera.
    bool Begin(ILTClient *pClient, HLOCALOBJ hCanvas, HOBJECT hCamera);

    //! Closes the block and restores the device and drawprim state.
    void End();

    // ILTCustomDraw
    virtual LTRESULT DrawPrimitive(LTVertex *pVerts, uint32 nVerts, uint32 flags);
    virtual LTRESULT SetState(LTRState state, uint32 val);
    virtual LTRESULT GetState(LTRState state, uint32 &val);
    virtual LTRESULT SetTexture(const char *pTexture);
    virtual LTRESULT GetTexelSize(float &fSizeU, float &fSizeV);

    // LT2's recorded states to Jupiter's, public so a test can run them
    // without a device
    static ELTBlendMode     BlendFor(uint32 bEnable, uint32 src, uint32 dest);
    static ELTZBufferMode   ZFor(uint32 bRead, uint32 bWrite);
    static ELTColorOp       ColorOpFor(uint32 colorOp);

private:

    void ApplyBlend();
    void ApplyZ();

    ILTClient       *m_pClient;
    ILTDrawPrim     *m_pDraw;
    HOBJECT          m_hCamera;
    bool             m_bInBlock;
    bool             m_bCanvasReallyClose;
    bool             m_bBlendDirty;     //!< blend pair set since the last draw
    bool             m_bZDirty;         //!< Z pair set since the last draw
    uint32           m_States[NUM_LTRSTATES];
    float            m_fTexelU, m_fTexelV;
};

#endif // __LT2_CUSTOMDRAW_H__
