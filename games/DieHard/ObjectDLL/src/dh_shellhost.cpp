// The server shell Jupiter sees. Jupiter constructs a module's shell as a static object, before the engine sets
// g_pLTServer, so this host makes Die Hard's shell through its own CreateServerShell once the server is up.
// It forwards every call to that shell and deletes it through DeleteServerShell, as retail's engine did.

#include "dh_port.h"
#include "dh_portmsg.h"

// Die Hard's two shell functions, as the prefix spells them
IServerShell *CreateServerShell(ILTServer *pServerDE);
void DeleteServerShell(IServerShell *pInputShell);

typedef DHPortServerShell CDHShell;

// The engine's interface, not the prefix's mapping of the name.
#undef IServerShell

class CDHShellHost : public IServerShell
{
public:
	declare_interface(CDHShellHost);

	CDHShellHost() : m_pShell(LTNULL) {}

	virtual LTRESULT OnServerInitialized()
	{
		m_pShell = CreateServerShell(g_pLTServer);
		if (!m_pShell)
		{
			g_pLTServer->CPrint("DIEHARD PORT: CreateServerShell made no shell");
			return LT_ERROR;
		}
		return Iface()->OnServerInitialized();
	}

	virtual void OnServerTerm()
	{
		if (!m_pShell)
			return;
		Iface()->OnServerTerm();
		DeleteServerShell(m_pShell);
		m_pShell = LTNULL;
	}

	virtual LTRESULT ServerAppMessageFn(ILTMessage_Read &msg)
		{ return m_pShell ? Iface()->ServerAppMessageFn(msg) : LT_OK; }
	virtual void OnAddClient(HCLIENT hClient)
		{ if (m_pShell) Iface()->OnAddClient(hClient); }
	virtual void OnRemoveClient(HCLIENT hClient)
		{ DHPort_ClearCommands(hClient); if (m_pShell) Iface()->OnRemoveClient(hClient); }
	virtual void PreStartWorld(bool bSwitchingWorlds)
		{ if (m_pShell) Iface()->PreStartWorld(bSwitchingWorlds); }
	virtual void PostStartWorld()
		{ if (m_pShell) Iface()->PostStartWorld(); }
	virtual LPBASECLASS OnClientEnterWorld(HCLIENT hClient)
		{ return m_pShell ? Iface()->OnClientEnterWorld(hClient) : LTNULL; }
	virtual void OnClientExitWorld(HCLIENT hClient)
		{ if (m_pShell) Iface()->OnClientExitWorld(hClient); }
	virtual void Update(LTFLOAT timeElapsed)
		{ if (m_pShell) Iface()->Update(timeElapsed); }
	virtual void OnMessage(HCLIENT hSender, ILTMessage_Read *pMessage)
	{
		// The port's command report is consumed here, and every
		// other message goes to Die Hard's shell from its first byte.
		if (pMessage)
		{
			uint32 nStart = pMessage->Tell();
			if (pMessage->Readuint8() == DHPORT_MSG_COMMANDS)
			{
				uint32 dwLo = pMessage->Readuint32();
				uint32 dwHi = pMessage->Readuint32();
				for (int n = 0; n < 64; n++)
				{
					uint32 dwWord = n < 32 ? dwLo : dwHi;
					DHPort_SetCommand(hSender, n, ((dwWord >> (n & 31)) & 1) != 0);
				}
				return;
			}
			pMessage->SeekTo(nStart);
		}
		if (m_pShell) Iface()->OnMessage(hSender, pMessage);
	}
	virtual void OnObjectMessage(LPBASECLASS pSender, ILTMessage_Read *pMessage)
		{ if (m_pShell) Iface()->OnObjectMessage(pSender, pMessage); }
	virtual void OnPlaybackFinish()
		{ if (m_pShell) Iface()->OnPlaybackFinish(); }
	virtual void CacheFiles()
		{ if (m_pShell) Iface()->CacheFiles(); }
	// The world seed can arrive before the shell exists, and it seeds this module's stream either way
	virtual void SRand(unsigned int uiRand)
	{
		if (m_pShell) Iface()->SRand(uiRand); else lt2_srand(uiRand);
	}
	virtual LTRESULT FileLoadNotify(const char *pFilename, LTRESULT status)
		{ return m_pShell ? Iface()->FileLoadNotify(pFilename, status) : LT_OK; }
	virtual LTRESULT ProcessPacket(ILTMessage_Read *pMsg, uint8 senderAddr[4], uint16 senderPort)
		{ return m_pShell ? Iface()->ProcessPacket(pMsg, senderAddr, senderPort) : LT_OK; }

private:
	// IServerShellStub declares its defaults private, so calls go through
	// the engine's interface.
	IServerShell *Iface() { return m_pShell; }

	CDHShell *m_pShell;
};

define_interface(CDHShellHost, IServerShell);
