// Which commands each client holds, for Die Hard's server side IsCommandOn. Jupiter's server
// cannot ask the engine whether a client holds a key, so command state reaches it in the
// client's messages.

#include "dh_port.h"
#include "iltlt1server.h"

#include <map>
#include <set>

namespace
{
	std::map<HCLIENT, std::set<int> > &Held()
	{
		static std::map<HCLIENT, std::set<int> > s_Held;
		return s_Held;
	}

	// The engine's copy of the commands, sent at the frame's start, because the
	// client's report reaches the server a tick later
	ILTLT1Server* s_pDHLT1Server = NULL;
	define_holder(ILTLT1Server, s_pDHLT1Server);
}

// Called by the shell host's message handling when a client reports a
// command going on or off
void DHPort_SetCommand(HCLIENT hClient, int nCommand, bool bOn)
{
	if (bOn)
		Held()[hClient].insert(nCommand);
	else
		Held()[hClient].erase(nCommand);
}

void DHPort_ClearCommands(HCLIENT hClient)
{
	Held().erase(hClient);
}

LTBOOL DHPort_IsCommandOn(HCLIENT hClient, int nCommand)
{
	bool bOn = false;
	if (s_pDHLT1Server && s_pDHLT1Server->IsCommandOn(hClient, nCommand, &bOn))
		return bOn ? LTTRUE : LTFALSE;
	std::map<HCLIENT, std::set<int> >::iterator it = Held().find(hClient);
	return (it != Held().end() && it->second.count(nCommand)) ? LTTRUE : LTFALSE;
}
