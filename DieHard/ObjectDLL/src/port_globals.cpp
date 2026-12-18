// Die Hard globals the game code declares and no compiled unit defines. One global can carry
// two names in the game code, so each such pair is defined once here and the second name
// bound to it.

#include "dh_port.h"

// The server interface, which the bute managers read as CommonUtilities' g_pBaseLT. The pointer
// value is the same through both types, because ILTCSBase is CLTServer's first base.
CDHLTServer *g_pDHServerDE = LTNULL;
#ifdef _MSC_VER
#pragma comment(linker, "/ALTERNATENAME:?g_pBaseLT@@3PEAVILTCSBase@@EA=?g_pDHServerDE@@3PEAVCDHLTServer@@EA")
#elif defined(__APPLE__)
// Mach-O has no alias attribute, so an ld64 -alias option in CMakeLists.txt binds the second name
#else
// The second name is an alias of the first, because a global's name is not mangled in the Itanium ABI
extern ILTCSBase *g_pBaseLT __attribute__((alias("g_pDHServerDE")));
#endif


// Character.cpp's parse buffers, which HHWeaponModel.cpp parses the model's command string into
char	g_tokenSpace[PARSE_MAXTOKENS*PARSE_MAXTOKENSIZE];
char*	g_pTokens[PARSE_MAXTOKENS];
char*	g_pCommandPos;

// Globals the server shell's unit defines in retail, each defined with its referrers' own
// spelling so that MSVC mangles it as they do
uint32			g_dwDHLoadingGame;	// Nonzero while a game loads
ILTMath*		g_pDHServerMathLT;	// CreateServerShell's copies of
ILTModel*		g_pDHServerModelLT;	// the interfaces, written once
ILTTransform*	g_pDHServerTransLT;
ILTPhysics*		g_pDHServerPhysicsLT;
ILTCommon*		g_pDHServerCommonLT;
LTBOOL			g_bInfiniteAmmo;	// Read by CWeapon, never written in retail
uint32			g_dwDHLoadRequested;	// A load request, until the client enters
HOBJECT			g_hDHLookAtObject;
uint8			g_bDHBlockLoadGame;	// Read by OnMessage, never written in retail

// The SDK half of the shell's, which CreateServerShell initializes and nothing reads
#include "dh/CVarTrack_dh.h"
CVarTrack		g_ShowDimsTrack;

// The player's pain and tiredness sounds, each formatted with a sound path before it is read
char			g_szDHPainSound[0x10c];
char			g_szDHTiredSound[0x138];
LTBOOL			g_bDHPlayerTired;

// The "ltcon" script command's buffer. Retail shares it with a static elsewhere, which cannot be aliased.
char			g_szDHConBuffer[1024];
