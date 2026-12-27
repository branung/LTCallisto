// The one message added to Die Hard's protocol. Jupiter's server cannot ask whether a client holds a command,
// so the client reports the commands it holds every frame, ahead of its player update. The server host consumes
// it before Die Hard's OnMessage, and dh_commands.cpp answers IsCommandOn from it. Die Hard uses no id 0xe0.

#ifndef __DH_PORTMSG_H__
#define __DH_PORTMSG_H__

// uint8 id, then two uint32: bit n of (lo | hi << 32) is command n held.
#define DHPORT_MSG_COMMANDS		0xe0

// Die Hard's own messages the client takes part in
#define DH_MSG_PLAYER_UPDATE	0x64	// client -> server, every frame
#define DH_MSG_FORCEPOS			0xd6	// server -> client: move code, position

#endif // __DH_PORTMSG_H__
