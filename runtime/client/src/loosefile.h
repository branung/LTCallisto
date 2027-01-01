// Finds a file the games keep loose beside their archives (a movie, an MP3 song),
// which the engine opens by name and not through its file manager

#ifndef __LOOSEFILE_H__
#define __LOOSEFILE_H__

#include <string>

//! Looks for pszName under the current folder, then under pszDataDir (GameDataDir, which may be NULL), then beside
//! pszDataDir when that is an install's own "data" folder. Backslashes are separators, and case is ignored.
//! Returns an empty string when there is none
std::string FindLooseFile(const char *pszName, const char *pszDataDir);

#endif // __LOOSEFILE_H__
