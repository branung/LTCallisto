//////////////////////////////////////////////////////////////////////////////
// Game implementation of the standard allocator.
//
// stdlith declares DefStdlithAlloc and DefStdlithFree and leaves each module to define them

#include "Stdafx.h"
#include <stdlib.h>

void* DefStdlithAlloc(uint32 size)
{
	if(size == 0)
		return NULL;

	return malloc((size_t)size);
}

void DefStdlithFree(void *ptr)
{
	if(ptr)
	{
		free(ptr);
	}
}
