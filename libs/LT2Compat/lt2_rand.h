/*!
    lt2_rand.h: an LT2 game module's rand(), the same on every platform.

    Each retail module links the MSVC C runtime statically, so each carries its own copy of LIBCMT's generator, with
    a state per thread that only that module moves. The game server's draws come from a stream the engine seeds at
    every world start through IServerShell::SRand and nothing else touches.
    The platform rand() differs: glibc's is another generator with a larger RAND_MAX, and the DLL runtime shares one
    state across modules, so the same seed chose differently.

    This maps the game code's rand(), srand() and RAND_MAX onto LIBCMT's generator, with a state per thread and per
    module: lt2_rand.cpp is in the static libraries each module links, and its symbols are hidden on ELF so two
    modules can't bind to one copy. Included first by the game's Stdafx.h; std::rand reaches the same functions.
*/

#ifndef __LT2_RAND_H__
#define __LT2_RAND_H__

#include <stdlib.h>
#include <cstdlib>

#if defined(__GNUC__) && !defined(_WIN32)
#define LT2_RAND_LOCAL __attribute__((visibility("hidden")))
#else
#define LT2_RAND_LOCAL
#endif

LT2_RAND_LOCAL int  lt2_rand();
LT2_RAND_LOCAL void lt2_srand(unsigned int nSeed);

namespace std
{
    using ::lt2_rand;
    using ::lt2_srand;
}

#define rand()      lt2_rand()
#define srand(s)    lt2_srand(s)
#undef  RAND_MAX
#define RAND_MAX    0x7fff

#endif
