#include "launcher_core.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace ltlaunch {

const char *kCustomFolder = "Custom";
const char *kGamesFolder = "Games";

std::string JoinPath(const std::string &dir, const std::string &leaf)
{
    if (dir.empty()) return leaf;
    char last = dir[dir.size() - 1];
    if (last == '/' || last == '\\') return dir + leaf;
#ifdef _WIN32
    return dir + "\\" + leaf;
#else
    return dir + "/" + leaf;
#endif
}

bool FileExists(const std::string &sPath)
{
    std::ifstream f(sPath.c_str());
    return f.good();
}

GameProfile ShogoProfile(const std::string &sExeDir)
{
    GameProfile game;
    game.m_sCaption = game.m_sTitle = "Shogo: Mobile Armor Division";
    game.m_sName = game.m_sKey = "Shogo";
    game.m_sLaunch = "Launch Shogo";
    game.m_sSplashRez = "SHOGO.REZ";
    game.m_sSplashPath = "INTERFACE\\SPLASH.PCX";
    game.m_Spec.m_sEngineDir = game.m_Spec.m_sGameDir = sExeDir;
    game.m_Spec.m_Rez = { "SHOGO.REZ", "SOUND.REZ" };
    return game;
}

std::vector<GameProfile> CombinedProfiles(const std::string &sExeDir)
{
    return CombinedProfiles(sExeDir, JoinPath(sExeDir, kGamesFolder));
}

std::vector<GameProfile> CombinedProfiles(const std::string &sExeDir, const std::string &sGames)
{
    const std::vector<GameProfile> all = { ShogoProfile(sExeDir), Blood2Profile(sExeDir), NOLFProfile(sExeDir),
                                           DieHardProfile(sExeDir), NOLF2Profile(sExeDir) };
    std::vector<GameProfile> out;
    for (GameProfile game : all)
    {
        game.m_Spec.m_sGameDir = JoinPath(sGames, game.m_sKey);

        // The build puts an addon's modules beside the games, not inside its game's folder
        if (!game.m_AddOn.m_sDir.empty()) game.m_AddOn.m_sDir = JoinPath(sGames, game.m_AddOn.m_sDir);

        if (DirExists(game.m_Spec.m_sGameDir)) out.push_back(game);
    }
    if (out.empty())
    {
        out.push_back(all[0]);
        out[0].m_Spec.m_sGameDir = JoinPath(sGames, out[0].m_sKey);
    }
    return out;
}

GameProfile Blood2Profile(const std::string &sExeDir)
{
    GameProfile game;
    game.m_sCaption = game.m_sTitle = "Blood II: The Chosen";
    game.m_sName = "Blood 2";
    game.m_sLaunch = "Launch Blood 2";
    game.m_sKey = "Blood2";
    game.m_sSplashRez = "BLOOD2.REZ";
    game.m_sSplashPath = "INTERFACE\\MAINMENUS\\SPLASH.PCX";
    game.m_Spec.m_sEngineDir = game.m_Spec.m_sGameDir = sExeDir;
    game.m_Spec.m_Rez = { "BLOOD2.REZ", "SOUND.REZ" };
    game.m_Spec.m_OptionalRez = { "BLOOD2P.REZ", "BLOOD2P2.REZ" }; // The patches

    // The retail launcher adds BLOOD2NM2.REZ too, which no install here has
    game.m_AddOn.m_sLabel = "The Nightmare Levels";
    game.m_AddOn.m_sButton = "Launch Nightmares";
    game.m_AddOn.m_sDir = "Blood2NM";
    game.m_AddOn.m_sSplashRez = "BLOOD2NM.REZ";
    game.m_AddOn.m_sSplashPath = "SCREENS_AO\\TITLE.PCX";
    game.m_AddOn.m_Rez = { "BLOOD2NM.REZ" };
    game.m_AddOn.m_OptionalRez = { "BLOOD2NM2.REZ" };
    return game;
}

GameProfile NOLF2Profile(const std::string &sExeDir)
{
    GameProfile game;
    game.m_sCaption = game.m_sTitle = game.m_sName = "No One Lives Forever 2";
    game.m_sLaunch = "Launch NOLF 2";
    game.m_sKey = "NOLF2";
    game.m_sSplashRez = "GAME.REZ";
    game.m_sSplashPath = "INTERFACE\\MENU\\ART\\SPLASH.PCX";
    game.m_Spec.m_sEngineDir = game.m_Spec.m_sGameDir = sExeDir;
    game.m_Spec.m_EngineRez = { "Engine.REZ", "GAME.REZ", "GAME2.REZ", "SOUND.REZ" };
    game.m_Spec.m_OptionalRez = { "Update_v1x3.rez" }; // The 1.3 patch
    game.m_Spec.m_SeedDirs = { "Profiles" }; // CProfileMgr parses Profiles\Default.prf from the working directory to make a profile, and the game won't start without one
    game.m_bSeedConfig = true;
    return game;
}

// No One Lives Forever: the Game of the Year archives in retail's order, then the install folder for the files it keeps loose
GameProfile NOLFProfile(const std::string &sExeDir)
{
    GameProfile game;
    game.m_sCaption = game.m_sTitle = "The Operative: No One Lives Forever";
    game.m_sName = "No One Lives Forever";
    game.m_sLaunch = "Launch NOLF";
    game.m_sKey = "NOLF";
    game.m_sSplashRez = "NOLF2.REZ";
    game.m_sSplashPath = "MENU\\ART\\SPLASH.PCX";
    game.m_Spec.m_sEngineDir = game.m_Spec.m_sGameDir = sExeDir;
    game.m_Spec.m_Rez = { "NOLF.REZ" };
    game.m_Spec.m_OptionalRez = { "NOLF2.REZ", "nolfc002.rez", "nolfu003.rez", "NOLFGOTY.REZ", "NOLFU004.REZ", "." };
    game.m_Spec.m_SeedFiles = { "defctrls.cfg" }; // The controls menu's defaults, read from the working directory
    // Without the install's autoexec.cfg nothing is bound
    game.m_bSeedConfig = true;
    return game;
}

// Die Hard: Nakatomi Plaza: its three archives, then the install folder for the files it keeps loose
GameProfile DieHardProfile(const std::string &sExeDir)
{
    GameProfile game;
    game.m_sCaption = game.m_sTitle = "Die Hard: Nakatomi Plaza";
    game.m_sName = "Die Hard";
    game.m_sLaunch = "Launch Die Hard";
    game.m_sKey = "DieHard";
    game.m_sSplashRez = "Nakatomi.rez";
    game.m_sSplashPath = "INTERFACE\\MENU\\TEXTURES\\LOADINGSCREEN\\LOADINGSCREEN_BASE.PCX"; // The loading screen
    game.m_Spec.m_sEngineDir = game.m_Spec.m_sGameDir = sExeDir;
    // The plain background just below the loading screen's "LOADING" covers the word
    game.m_SplashOverlays = { { "", game.m_sSplashPath, 345, 462, 82, 15, 345, 447 } };
    game.m_Spec.m_Rez = { "Nakatomi.rez", "Nakatomi2.rez", "Nakatomi3.rez" };
    game.m_Spec.m_OptionalRez = { "." };
    // Without its installer's autoexec.cfg every setting reads 0 and nothing is bound
    game.m_bSeedConfig = true;
    return game;
}

std::vector<std::string> RequiredRez(const LaunchSpec &spec)
{
    std::vector<std::string> out = spec.m_EngineRez;
    out.insert(out.end(), spec.m_Rez.begin(), spec.m_Rez.end());
    return out;
}

std::string DataDir(const LaunchSpec &spec)
{
    return spec.m_sDataDir.empty() ? spec.m_sGameDir : spec.m_sDataDir;
}

std::string RezArg(const LaunchSpec &spec, const std::string &sRez)
{
    return spec.m_sDataDir.empty() ? sRez : JoinPath(spec.m_sDataDir, sRez);
}

std::string FirstMissing(const std::string &sDir, const std::vector<std::string> &names)
{
    for (const std::string &sName : names)
        if (!FileExists(JoinPath(sDir, sName)))
            return sName;
    return std::string();
}

std::string AddOnDir(const GameProfile &game)
{
    if (IsAbsolutePath(game.m_AddOn.m_sDir)) return game.m_AddOn.m_sDir;
    return JoinPath(game.m_Spec.m_sGameDir, game.m_AddOn.m_sDir);
}

bool HasAddOn(const GameProfile &game)
{
#ifdef _WIN32
    const char *pShell = "CShell.dll";
#else
    const char *pShell = "libCShell.so";
#endif
    return !game.m_AddOn.m_sDir.empty() && FileExists(JoinPath(AddOnDir(game), pShell));
}

bool PrepareStateFolders(const std::string &sModulesRoot, const std::string &sStateRoot, std::string &sError)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    for (const fs::directory_entry &game : fs::directory_iterator(sModulesRoot, ec))
    {
        if (!game.is_directory(ec)) continue;
        const fs::path state = fs::path(sStateRoot) / game.path().filename();
        fs::create_directories(state, ec);
        if (!fs::is_directory(state, ec))
        {
            sError = "Could not make " + state.string();
            return false;
        }

        // Links whose module the app no longer has, or that name where the app used to be
        for (const fs::directory_entry &own : fs::directory_iterator(state, ec))
            if (own.is_symlink(ec) && !fs::exists(own.path(), ec)) fs::remove(own.path(), ec);

        for (const fs::directory_entry &item : fs::directory_iterator(game.path(), ec))
        {
            const fs::path name = item.path().filename();
            const fs::path dest = state / name;
            if (item.is_directory(ec) && name == kCustomFolder)
            {
                fs::create_directories(dest, ec);
                continue;
            }
            const std::string ext = name.extension().string();
            if (item.is_regular_file(ec) && (ext == ".cfg" || ext == ".ini"))
            {
                // A default, copied once, because the player's own copy is the one the game reads and saves
                if (!fs::exists(fs::symlink_status(dest, ec))) fs::copy_file(item.path(), dest, ec);
                continue;
            }
            const fs::file_status st = fs::symlink_status(dest, ec);
            if (fs::is_symlink(st)) fs::remove(dest, ec);
            else if (fs::exists(st)) continue; // A file the player put there is kept
            fs::create_symlink(item.path(), dest, ec);
        }
    }
    return true;
}

std::string ReadTextFile(const std::string &sPath)
{
    std::ifstream in(sPath.c_str(), std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

bool WriteTextFile(const std::string &sPath, const std::string &sText)
{
    std::ofstream out(sPath.c_str(), std::ios::binary);
    out << sText;
    return !out.fail();
}

namespace {

bool LargerFirst(const WindowSize &a, const WindowSize &b)
{
    if (a.m_nWidth != b.m_nWidth) return a.m_nWidth > b.m_nWidth;
    return a.m_nHeight > b.m_nHeight;
}

bool EqualNoCase(const std::string &a, const std::string &b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    return true;
}

bool EndsWithNoCase(const std::string &s, const std::string &sEnd)
{
    return s.size() >= sEnd.size() && EqualNoCase(s.substr(s.size() - sEnd.size()), sEnd);
}

bool ReadWord(const std::string &line, size_t &i, std::string &out)
{
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    if (i >= line.size()) return false;
    if (line[i] == '"')
    {
        const size_t end = line.find('"', i + 1);
        if (end == std::string::npos) return false;
        out = line.substr(i + 1, end - i - 1);
        i = end + 1;
    }
    else
    {
        size_t end = line.find_first_of(" \t\r", i);
        if (end == std::string::npos) end = line.size();
        out = line.substr(i, end - i);
        i = end;
    }
    return true;
}

bool ParseConfigLine(const std::string &line, std::string &sName, std::string &sValue)
{
    size_t i = line.find_first_not_of(" \t");
    if (i == std::string::npos) return false;
    if (line[i] == '+' || line[i] == '-') ++i;
    return ReadWord(line, i, sName) && ReadWord(line, i, sValue);
}

std::string LineEnding(const std::string &sCfg)
{
    const bool bHasLF   = sCfg.find('\n') != std::string::npos;
    const bool bHasCRLF = sCfg.find("\r\n") != std::string::npos;
    return (!bHasLF || bHasCRLF) ? "\r\n" : "\n";
}

size_t FindValue(const std::vector<ConfigValue> &values, const std::string &sName)
{
    for (size_t k = 0; k < values.size(); ++k)
        if (EqualNoCase(values[k].m_sName, sName)) return k;
    return values.size();
}

// "Name" "Value"
std::string QuotedLine(const ConfigValue &value)
{
    return "\"" + value.m_sName + "\" \"" + value.m_sValue + "\"";
}

}

bool DirExists(const std::string &sPath)
{
    std::error_code ec;
    return std::filesystem::is_directory(sPath, ec);
}

bool IsAbsolutePath(const std::string &sPath)
{
    return std::filesystem::path(sPath).is_absolute();
}

bool SameDir(const std::string &a, const std::string &b)
{
    std::error_code ec;
    if (std::filesystem::equivalent(a, b, ec)) return true;
    std::string sA = a, sB = b;
    while (!sA.empty() && (sA.back() == '\\' || sA.back() == '/')) sA.pop_back();
    while (!sB.empty() && (sB.back() == '\\' || sB.back() == '/')) sB.pop_back();
#ifdef _WIN32
    return EqualNoCase(sA, sB);
#else
    return sA == sB;
#endif
}

std::vector<std::string> ListFiles(const std::string &sDir, const std::string &sExt)
{
    std::vector<std::string> out;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(sDir, ec), end; !ec && it != end; it.increment(ec))
    {
        if (!it->is_regular_file(ec)) continue;
        const std::string sName = it->path().filename().string();
        if (EndsWithNoCase(sName, sExt)) out.push_back(sName);
    }
    std::sort(out.begin(), out.end());
    return out;
}

bool ContainsNoCase(const std::vector<std::string> &list, const std::string &sName)
{
    for (const std::string &s : list)
        if (EqualNoCase(s, sName)) return true;
    return false;
}

std::vector<std::string> AvailableRez(const LaunchSpec &spec)
{
    std::vector<std::string> out;
    for (const std::string &sName : ListFiles(JoinPath(spec.m_sGameDir, kCustomFolder), ".rez"))
        out.push_back(JoinPath(kCustomFolder, sName));
    return out;
}

std::vector<WindowSize> DistinctSizes(const std::vector<WindowSize> &sizes)
{
    std::vector<WindowSize> out;
    for (size_t i = 0; i < sizes.size(); ++i)
    {
        if (sizes[i].m_nWidth <= 0 || sizes[i].m_nHeight <= 0) continue;
        bool bDup = false;
        for (size_t j = 0; j < out.size() && !bDup; ++j)
            bDup = out[j].m_nWidth == sizes[i].m_nWidth && out[j].m_nHeight == sizes[i].m_nHeight;
        if (!bDup) out.push_back(sizes[i]);
    }
    std::sort(out.begin(), out.end(), LargerFirst);
    return out;
}

std::string SizeText(const WindowSize &m)
{
    std::ostringstream os;
    os << m.m_nWidth << " x " << m.m_nHeight;
    return os.str();
}

bool GetConfigValue(const std::string &sCfg, const std::string &sName, std::string &sValue)
{
    std::istringstream in(sCfg);
    std::string line, sLineName, sLineValue;
    bool bFound = false;
    while (std::getline(in, line))
    {
        if (ParseConfigLine(line, sLineName, sLineValue) && EqualNoCase(sLineName, sName))
        {
            sValue = sLineValue;
            bFound = true;
        }
    }
    return bFound;
}

std::string SetConfigValues(const std::string &sCfg, const std::vector<ConfigValue> &values)
{
    const std::string sEol = LineEnding(sCfg);
    std::vector<bool> written(values.size(), false);
    std::ostringstream os;
    std::istringstream in(sCfg);
    std::string line, sLineName, sLineValue;
    while (std::getline(in, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (ParseConfigLine(line, sLineName, sLineValue))
        {
            const size_t k = FindValue(values, sLineName);
            if (k < values.size())
            {
                line = QuotedLine(values[k]);
                written[k] = true;
            }
        }
        os << line << sEol;
    }

    for (size_t k = 0; k < values.size(); ++k)
        if (!written[k]) os << QuotedLine(values[k]) << sEol;
    return os.str();
}

// One 'key=value' line per setting, and one rez= line per remembered archive
bool LoadSettings(const std::string &sPath, LauncherSettings &settings)
{
    std::ifstream in(sPath.c_str(), std::ios::binary);
    if (!in.good()) return false;

    settings = LauncherSettings();
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        const size_t eq = line.find('=');
        if (line.empty() || line[0] == '#' || eq == std::string::npos) continue;

        const std::string sKey = line.substr(0, eq), sValue = line.substr(eq + 1);
        if (sKey == "alwaysrez") settings.m_bAlwaysRez = (sValue == "1");
        else if (sKey == "rez") settings.m_AlwaysRez.push_back(sValue);
        else if (sKey == "addon") settings.m_bAddOn = (sValue == "1");
        else if (sKey == "datadir") settings.m_sDataDir = sValue;
    }
    return true;
}

bool SaveSettings(const std::string &sPath, const LauncherSettings &settings)
{
    std::ostringstream os;
    os << "# Written by LTCallisto. Safe to delete\n";
    os << "addon=" << (settings.m_bAddOn ? 1 : 0) << "\n";
    if (!settings.m_sDataDir.empty()) os << "datadir=" << settings.m_sDataDir << "\n";
    os << "alwaysrez=" << (settings.m_bAlwaysRez ? 1 : 0) << "\n";
    if (settings.m_bAlwaysRez)
        for (const std::string &sRez : settings.m_AlwaysRez) os << "rez=" << sRez << "\n";
    return WriteTextFile(sPath, os.str());
}

std::string GetIniValue(const std::string &sPath, const std::string &sKey)
{
    std::istringstream in(ReadTextFile(sPath));
    std::string line;
    const std::string sPrefix = sKey + "=";
    while (std::getline(in, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.compare(0, sPrefix.size(), sPrefix) == 0) return line.substr(sPrefix.size());
    }
    return std::string();
}

bool SetIniValue(const std::string &sPath, const std::string &sKey, const std::string &sValue)
{
    std::istringstream in(ReadTextFile(sPath));
    std::ostringstream os;
    std::string line;
    const std::string sPrefix = sKey + "=";
    bool bFound = false;
    while (std::getline(in, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.compare(0, sPrefix.size(), sPrefix) == 0)
        {
            if (bFound) continue;
            line = sPrefix + sValue;
            bFound = true;
        }
        os << line << "\n";
    }
    if (os.str().empty()) os << "# Written by LTCallisto. Safe to delete\n";
    if (!bFound) os << sPrefix << sValue << "\n";
    return WriteTextFile(sPath, os.str());
}

std::string LoadSelectedGame(const std::string &sPath)
{
    return GetIniValue(sPath, "game");
}

bool SaveSelectedGame(const std::string &sPath, const std::string &sKey)
{
    return SetIniValue(sPath, "game", sKey);
}

std::vector<std::string> BuildCommandLine(const LaunchSpec &spec)
{
    std::vector<std::string> args;
#ifdef _WIN32
    args.push_back(JoinPath(spec.m_sEngineDir, "Lithtech.exe"));
#else
    args.push_back(JoinPath(spec.m_sEngineDir, "Lithtech"));
#endif
    if (!spec.m_sDataDir.empty())
    {
        for (const std::string &sRez : spec.m_EngineRez)
        {
            args.push_back("-rez");
            args.push_back(RezArg(spec, sRez));
        }

        // For the loose data the engine and game read beside the archives (music, movies, console.pcx).
        // A command line variable isn't saved to autoexec.cfg
        args.push_back("+GameDataDir");
        args.push_back(spec.m_sDataDir);
    }
    for (size_t i = 0; i < spec.m_Rez.size(); ++i)
    {
        args.push_back("-rez");
        args.push_back(spec.m_Rez[i]);
    }
    return args;
}

bool SeedFromDataDir(const LaunchSpec &spec, std::string &sError)
{
    if (spec.m_sDataDir.empty()) return true;

    for (const std::string &sFile : spec.m_SeedFiles)
    {
        const std::string sDest = JoinPath(spec.m_sGameDir, sFile);
        if (FileExists(sDest)) continue;

        // An install may spell the name in any case, and the game opens it as written
        for (const std::string &sName : ListFiles(spec.m_sDataDir, sFile))
        {
            if (!EqualNoCase(sName, sFile)) continue;
            if (!WriteTextFile(sDest, ReadTextFile(JoinPath(spec.m_sDataDir, sName))))
            {
                sError = "Couldn't copy " + sName + " into " + spec.m_sGameDir;
                return false;
            }
            break;
        }
    }

    for (const std::string &sFolder : spec.m_SeedDirs)
    {
        // An install may spell the folder in any case, and the game opens it as written
        std::string sFrom = JoinPath(spec.m_sDataDir, sFolder);
        std::error_code ec;
        for (std::filesystem::directory_iterator it(spec.m_sDataDir, ec), end; !ec && it != end; it.increment(ec))
        {
            const std::string sName = it->path().filename().string();
            if (it->is_directory(ec) && EqualNoCase(sName, sFolder)) { sFrom = JoinPath(spec.m_sDataDir, sName); break; }
        }
        if (!DirExists(sFrom)) continue;

        const std::string sTo = JoinPath(spec.m_sGameDir, sFolder);
        for (const std::string &sName : ListFiles(sFrom, ""))
        {
            const std::string sDest = JoinPath(sTo, sName);
            if (FileExists(sDest)) continue;
            std::filesystem::create_directories(sTo, ec);
            if (!WriteTextFile(sDest, ReadTextFile(JoinPath(sFrom, sName))))
            {
                sError = "Couldn't copy " + sName + " into " + sTo;
                return false;
            }
        }
    }
    return true;
}

std::string QuoteArgs(const std::vector<std::string> &args)
{
    std::ostringstream os;
    for (size_t i = 0; i < args.size(); ++i)
    {
        if (i) os << ' ';
        if (args[i].find(' ') != std::string::npos) os << '"' << args[i] << '"';
        else os << args[i];
    }
    return os.str();
}

} // namespace ltlaunch
