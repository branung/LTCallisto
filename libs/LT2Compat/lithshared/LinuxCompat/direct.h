// Linux replacement for MSVC's <direct.h>: the two calls AVP2 makes, _getcwd and _rmdir.
// On the include path only on Linux
#ifndef AVP2_LINUXCOMPAT_DIRECT_H
#define AVP2_LINUXCOMPAT_DIRECT_H
#include <unistd.h>
#include <string>
inline char *_getcwd(char *b, int n) { return getcwd(b, (size_t)n); }
inline int _rmdir(const char *p)
{
	std::string s(p ? p : "");
	for (size_t i = 0; i < s.size(); ++i) if (s[i] == '\\') s[i] = '/';
	return rmdir(s.c_str());
}
#endif
