// Linux replacement for MSVC's <mbstring.h>, for AVP2's game code. On the include path only on Linux.
// AVP2 ran in a code page of one byte per character, so each _mbs* function is its str* counterpart and no lead byte is handled.
// sdk/inc/ltbasedefs.h defines the others on Linux, so this has only the six it lacks and either can come first.
#ifndef AVP2_LINUXCOMPAT_MBSTRING_H
#define AVP2_LINUXCOMPAT_MBSTRING_H
#include <string.h>
#include <ctype.h>
#include <stddef.h>

inline unsigned char *_mbscat(unsigned char *d, const unsigned char *s) { return (unsigned char *)strcat((char *)d, (const char *)s); }
inline unsigned char *_mbsncat(unsigned char *d, const unsigned char *s, size_t n) { return (unsigned char *)strncat((char *)d, (const char *)s, n); }
inline int _mbsncmp(const unsigned char *a, const unsigned char *b, size_t n) { return strncmp((const char *)a, (const char *)b, n); }
inline unsigned char *_mbsstr(const unsigned char *h, const unsigned char *n) { return (unsigned char *)strstr((const char *)h, (const char *)n); }
inline unsigned char *_mbschr(const unsigned char *s, unsigned int c) { return (unsigned char *)strchr((const char *)s, (int)c); }
inline unsigned char *_mbslwr(unsigned char *s) { for (unsigned char *p = s; *p; ++p) *p = (unsigned char)tolower(*p); return s; }
#endif
