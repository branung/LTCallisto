// A stub GameSpyMgr.h, reconstructed from NOLF's call sites, because NOLF's own header was not released.
// Init always fails, which NOLF already handles by setting m_bDontUseGameSpy. LAN and direct connect do not use it.

#ifndef _GAMESPYMGR_H_
#define _GAMESPYMGR_H_

#ifndef __WINDOWS_H__
#ifdef _WIN32
#include <windows.h>
#endif
#endif


//! GameServerShell passes this to Init, which ignores it
#ifndef GSMF_USEGAMEPORTFORHEARTBEAT
#define GSMF_USEGAMEPORTFORHEARTBEAT    (1<<0)
#endif


//! The send callback NOLF's CGameServSendHandler derives from, never called while Init fails
class CGameSpySender
{
public:
    virtual ~CGameSpySender() {}
    virtual void SendTo(const void* pData, unsigned long len,
                        const char* sAddr, unsigned long port) = 0;
};


//! The query hooks are pure, so a signature change in CMyGameSpyMgr's overrides fails to compile
class CGameSpyMgr
{
public:
    CGameSpyMgr() : m_pSender(0) {}
    virtual ~CGameSpyMgr() {}

    //! Always fails, which NOLF handles
    virtual BOOL Init(const char* /*sGameName*/, const char* /*sGameVer*/,
                      const char* /*sGameKey*/, int /*nGameLoc*/,
                      WORD /*wGamePort*/, WORD /*wSpyPort*/,
                      DWORD /*dwFlags*/ = 0)
    {
        return FALSE;
    }

    virtual void Term()   {}
    virtual void Update() {}

    //! Unreachable while Init fails, because ProcessPacket checks m_bDontUseGameSpy first
    BOOL OnQuery(char* /*sAddr*/, DWORD /*dwPort*/, char* /*sData*/, int /*nLen*/)
    {
        return FALSE;
    }

    void SetSendHandler(CGameSpySender* pHandler) { m_pSender = pHandler; }

    //! Overridden by CMyGameSpyMgr and never called while Init fails
    virtual BOOL OnInfoQuery()    = 0;
    virtual BOOL OnRulesQuery()   = 0;
    virtual BOOL OnPlayersQuery() = 0;

    //! Called from CMyGameSpyMgr's overrides
    void SendResponseInfo(const char* /*sKey*/, const char* /*sValue*/) {}
    void SendResponseInfo(const char* /*sKey*/, int /*nValue*/)         {}

    int  GetGamePort() const { return 0; }

protected:
    CGameSpySender* m_pSender;
};

#endif // _GAMESPYMGR_H_
