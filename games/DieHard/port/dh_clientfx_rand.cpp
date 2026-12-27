// The effect module's own LIBCMT generator (dh_clientfx_rand.h)

#include "dh_clientfx_rand.h"
#include <stdint.h>

#ifndef __APPLE__
static thread_local uint32_t s_nFxHoldRand = 1;
static inline uint32_t FxGetHold() { return s_nFxHoldRand; }
static inline void FxSetHold(uint32_t n) { s_nFxHoldRand = n; }
#else
// macOS keeps the state in a pthread key, because dyld never unloads an image with thread locals.
// The key's pointer is tagged so that a thread's first read, NULL, starts from LIBCMT's 1.
#include <pthread.h>
static pthread_key_t s_FxKey;
static pthread_once_t s_FxOnce = PTHREAD_ONCE_INIT;
static bool s_bFxKey = false;
static void FxMakeKey() { s_bFxKey = pthread_key_create(&s_FxKey, NULL) == 0; }
static uint32_t FxGetHold()
{
	pthread_once(&s_FxOnce, FxMakeKey);
	if (!s_bFxKey) return 1;
	uintptr_t v = (uintptr_t)pthread_getspecific(s_FxKey);
	return (v >> 32) ? (uint32_t)v : 1u;
}
static void FxSetHold(uint32_t n)
{
	pthread_once(&s_FxOnce, FxMakeKey);
	if (s_bFxKey) pthread_setspecific(s_FxKey, (void *)(((uintptr_t)1 << 32) | n));
}
static struct FxDeleteKey
{
	~FxDeleteKey() { if (s_bFxKey) pthread_key_delete(s_FxKey); }
} s_FxDeleteKey;
#endif

int dhfx_rand()
{
	const uint32_t nHold = FxGetHold() * 214013u + 2531011u;
	FxSetHold(nHold);
	return (int)((nHold >> 16) & 0x7fff);
}

void dhfx_srand(unsigned int nSeed)
{
	FxSetHold(nSeed);
}
