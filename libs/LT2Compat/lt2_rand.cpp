// lt2_rand.cpp: LIBCMT's rand() and srand() for an LT2 game module (lt2_rand.h)

#include "lt2_rand.h"
#include <stdint.h>

// LIBCMT keeps _holdrand in the thread's data block, initialized to 1
#ifndef __APPLE__

static thread_local uint32_t s_nHoldRand = 1;

int lt2_rand()
{
    s_nHoldRand = s_nHoldRand * 214013u + 2531011u;
    return (int)((s_nHoldRand >> 16) & 0x7fff);
}

void lt2_srand(unsigned int nSeed)
{
    s_nHoldRand = nSeed;
}

#else

// macOS: the same state per thread and per module, in a pthread key. dyld never unloads an image that has
// thread_local variables, which would run the module's static destructors at exit, after the engine.
// The value lives in the key's pointer, tagged so that a thread's first call, which reads NULL, starts from 1.
#include <pthread.h>

static pthread_key_t  s_Key;
static pthread_once_t s_Once = PTHREAD_ONCE_INIT;
static bool           s_bKey = false;

static void MakeKey() { s_bKey = pthread_key_create(&s_Key, NULL) == 0; }

static uint32_t GetHoldRand()
{
    pthread_once(&s_Once, MakeKey);
    if (!s_bKey) return 1;
    uintptr_t v = (uintptr_t)pthread_getspecific(s_Key);
    return (v >> 32) ? (uint32_t)v : 1u;
}

static void SetHoldRand(uint32_t n)
{
    if (s_bKey) pthread_setspecific(s_Key, (void *)(((uintptr_t)1 << 32) | n));
}

int lt2_rand()
{
    uint32_t n = GetHoldRand() * 214013u + 2531011u;
    SetHoldRand(n);
    return (int)((n >> 16) & 0x7fff);
}

void lt2_srand(unsigned int nSeed)
{
    GetHoldRand();          // makes the key on a thread's first call
    SetHoldRand(nSeed);
}

// The key goes with the module
static struct DeleteKey
{
    ~DeleteKey() { if (s_bKey) pthread_key_delete(s_Key); }
} s_DeleteKey;

#endif
