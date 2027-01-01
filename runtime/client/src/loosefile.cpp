#include "loosefile.h"

#include <ctype.h>
#include <string.h>

#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace
{

bool SameName(const std::string &a, const char *b)
{
    size_t i = 0;
    for (; i < a.size() && b[i]; ++i)
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return false;
    return i == a.size() && !b[i];
}

std::string FindUnder(const fs::path &root, const std::string &sName)
{
    std::error_code err;
    fs::path at = root / sName;
    if (fs::is_regular_file(at, err))
        return at.make_preferred().string();

#ifndef _WIN32
    at = root.empty() ? fs::path(".") : root;
    for (const fs::path &part : fs::path(sName))
    {
        fs::path next;
        for (fs::directory_iterator it(at, err), end; !err && it != end; it.increment(err))
            if (SameName(it->path().filename().string(), part.string().c_str()))
            {
                next = it->path();
                break;
            }
        if (next.empty())
            return std::string();
        at = next;
    }
    if (fs::is_regular_file(at, err))
        return at.string();
#endif
    return std::string();
}

} // namespace

std::string FindLooseFile(const char *pszName, const char *pszDataDir)
{
    if (!pszName || !pszName[0])
        return std::string();

    std::string sName(pszName);
    for (char &c : sName)
        if (c == '\\')
            c = '/';

    std::string sFound = FindUnder(fs::path(), sName);
    if (!sFound.empty() || !pszDataDir || !pszDataDir[0] || fs::path(sName).is_absolute())
        return sFound;

    std::string sData(pszDataDir);
    while (sData.size() > 1 && (sData.back() == '/' || sData.back() == '\\'))
        sData.pop_back();
    const fs::path data(sData);
    sFound = FindUnder(data, sName);
    if (sFound.empty() && SameName(data.filename().string(), "data"))
        sFound = FindUnder(data.parent_path(), sName);
    return sFound;
}
