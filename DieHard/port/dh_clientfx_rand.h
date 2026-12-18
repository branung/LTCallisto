// CLIENTFX.FXD's own rand(), for its units only. Die Hard's effect module had its own C runtime, so the
// clock seed in CFxRandomTables' constructor reached only the effects' stream, not the shell's.

#ifndef __DH_CLIENTFX_RAND_H__
#define __DH_CLIENTFX_RAND_H__

#include "lt2_rand.h"

LT2_RAND_LOCAL int  dhfx_rand();
LT2_RAND_LOCAL void dhfx_srand(unsigned int nSeed);

#undef rand
#undef srand
#define rand()      dhfx_rand()
#define srand(s)    dhfx_srand(s)

#endif
