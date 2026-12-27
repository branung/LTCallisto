// macOS has no <malloc.h>: glibc's declarations are in <stdlib.h> and <malloc/malloc.h>.
// Apple targets search this folder after every other, so it never shadows a real header.
#pragma once
#include <stdlib.h>
#include <malloc/malloc.h>
