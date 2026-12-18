// client_ltlt2_5.cpp: the engine's side of ILTLT2_5Client

#include "bdefs.h"
#include "ltmodule.h"
#include "iltlt2_5client.h"

// The file layer's hook, this module's copy. Server.dll compiles its own and never sets it
extern ILTLT2_5Client::FileOpenFn g_pfnLT2_5FileOpen;
// Set while a game draws a load-screen frame
extern int32 g_bLT2_5LoadScreenFrame;

class CLTLT2_5Client : public ILTLT2_5Client
{
public:
    declare_interface(CLTLT2_5Client);

    virtual void SetFileOpenNotify(FileOpenFn pfn)
    {
        g_pfnLT2_5FileOpen = pfn;
    }

    virtual void SetLoadScreenFrame(bool bOn)
    {
        g_bLT2_5LoadScreenFrame = bOn ? 1 : 0;
    }
};

define_interface(CLTLT2_5Client, ILTLT2_5Client);
