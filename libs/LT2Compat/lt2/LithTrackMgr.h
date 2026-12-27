/*!
    LithTrackMgr.h: LT2's camera track editor, for AVP2's client shell. It declares only what AVP2 calls,
    because LT2's header pulls in the whole editor, whose library is 32-bit VC6 and can't be linked.
    LT2's manager plays nothing back: outside edit mode, which only "TrackEdit On" enters, Update changes
    nothing and Draw returns FALSE. So play is unchanged, and only the editor is refused (lt2_lithtrack.cpp).
*/

#ifndef __LT2_LITHTRACKMGR_H__
#define __LT2_LITHTRACKMGR_H__

#ifndef __ILTCLIENT_H__
#include "iltclient.h"
#endif

class LithTrackMgr
{
public:
    LithTrackMgr();
    ~LithTrackMgr();

    //! Registers the "TrackEdit" console program, as LT2's Init does.
    //! The camera, font, cursor and lines LT2 made serve the editor only, so none is created.
    LTBOOL      Init(ILTClient *pInterface = LTNULL);
    void        Term();

    //! LT2's answer outside edit mode: nothing to update, nothing drawn.
    LTBOOL      Update();
    LTBOOL      Draw();

    void        TrackCommands(int argc, const char **argv);
    void        Send_To_Console(const char *szStr, LTBOOL bInvalid = LTFALSE);

    ILTClient*  Interface()     { return m_pInterface; }
    LTBOOL      Editing()       { return m_bEditMode; }
    HLOCALOBJ   GetCamera()     { return m_hCamera; }

private:
    ILTClient   *m_pInterface;
    LTBOOL      m_bEditMode;    // never set: the editor is not available
    HLOCALOBJ   m_hCamera;      // LT2's editor camera; never created
};

//! Defined by the library in LT2, not by the game
extern LithTrackMgr *g_pTrackMgr;

#endif // __LT2_LITHTRACKMGR_H__
