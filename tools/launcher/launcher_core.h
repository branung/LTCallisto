#ifndef LTLAUNCH_CORE_H
#define LTLAUNCH_CORE_H

#include <string>
#include <vector>

namespace ltlaunch {

// Everything one launch needs
struct LaunchSpec
{
    std::string m_sGameDir; // The working directory, holding the game's modules and configs
    std::string m_sDataDir; // The folder holding the game's archives, when not m_sGameDir (a standard install)
    std::string m_sEngineDir; // The folder holding Lithtech.exe
    std::vector<std::string> m_Rez; // The necessary .rez files, passed with -rez (aka SHOGO.REZ)
    std::vector<std::string> m_EngineRez; // Necessary too, but the engine opens them itself (NOLF2's)
    std::vector<std::string> m_SeedDirs; // Folders the game reads loose from its working directory (NOLF2's Profiles), seeded from the data folder
    std::vector<std::string> m_SeedFiles; // Single files it reads the same way (NOLF's defctrls.cfg)
    std::vector<std::string> m_OptionalRez; // Passed with -rez when present
};

// An addon built as its own copy of the game's modules, in a folder inside the game folder.
// It runs from that folder and loads the game's archives from the one above
struct AddOn
{
    std::string m_sLabel; // The checkbox
    std::string m_sButton; // The Launch button while it's ticked
    std::string m_sDir; // The modules' folder, inside the game folder or a full path (empty for a game without one)
    std::string m_sSplashRez; // The archive holding its banner
    std::string m_sSplashPath;
    std::vector<std::string> m_Rez; // Loaded after the game's own
    std::vector<std::string> m_OptionalRez; // Loaded after those when present
};

// A PCX from the game's archives drawn over its banner, in the banner's own pixels before it is scaled
struct SplashOverlay
{
    std::string m_sRez; // The archive holding the picture, empty for the banner's own
    std::string m_sPath; // The picture's path inside it
    int m_nSrcX, m_nSrcY, m_nSrcW, m_nSrcH; // The part of it drawn, 0 x 0 for all of it
    int m_nX, m_nY; // Where that part's top left corner goes on the banner
    int m_nKey = -1; // A color, 0xRRGGBB, left out as transparent; -1 for none
};

// What sets one game's launcher apart
struct GameProfile
{
    std::string m_sCaption; // The window's caption
    std::string m_sTitle;
    std::string m_sName; // Its button in the combined launcher's game list
    std::string m_sLaunch; // The Launch button, naming the game
    std::string m_sKey; // Its folder beside the combined launcher, and its name in that launcher's launcher.ini
    std::string m_sSplashRez; // The archive holding the banner
    std::string m_sSplashPath; // The banner's path inside it
    LaunchSpec m_Spec;
    AddOn m_AddOn;
    std::vector<SplashOverlay> m_SplashOverlays; // Drawn over the game's own banner in order
    bool m_bSeedConfig = false; // Copies the data folder's autoexec.cfg into a game folder that has none
};

struct WindowSize
{
    int m_nWidth, m_nHeight;
};

struct ConfigValue
{
    std::string m_sName, m_sValue;
};

std::string JoinPath(const std::string &dir, const std::string &leaf);

bool FileExists(const std::string &sPath);

bool DirExists(const std::string &sPath);

bool IsAbsolutePath(const std::string &sPath);

// Whether two paths name the same folder
bool SameDir(const std::string &a, const std::string &b);

std::vector<std::string> ListFiles(const std::string &sDir, const std::string &sExt);

// Whether a list holds a name (compared without case)
bool ContainsNoCase(const std::vector<std::string> &list, const std::string &sName);

// A whole file, or an empty string when it can't be read
std::string ReadTextFile(const std::string &sPath);

// Replaces a file (false when it can't be written)
bool WriteTextFile(const std::string &sPath, const std::string &sText);

// Distinct sizes only, largest first
std::vector<WindowSize> DistinctSizes(const std::vector<WindowSize> &sizes);

std::string SizeText(const WindowSize &m);

// A variable's value in a config file's text
// A line may be "Name" "Value" or Name Value with a + or - in front
bool GetConfigValue(const std::string &sCfg, const std::string &sName, std::string &sValue);

std::string SetConfigValues(const std::string &sCfg, const std::vector<ConfigValue> &values);

// The folder beside LTCallisto holding a folder for each game
extern const char *kGamesFolder;

// LTCallisto: Lithtech.exe beside it and each game in a folder of its own in kGamesFolder, as the build lays them out.
// Only the games whose folders are there, and Shogo when none are
std::vector<GameProfile> CombinedProfiles(const std::string &sExeDir);

// The same, with the engine in sExeDir and the game folders in sGamesDir, for a self-contained Mac app
std::vector<GameProfile> CombinedProfiles(const std::string &sExeDir, const std::string &sGamesDir);

// A self-contained Mac app holds each game's modules in sModulesRoot/<game>, which nothing writes to.
// Each game runs from sStateRoot/<game>, made here with a link to each module, remade on every start so it follows the app.
// It also gets a copy of each default .cfg or .ini it has none of, and its own Custom folder.
// False with sError when a folder can't be made
bool PrepareStateFolders(const std::string &sModulesRoot, const std::string &sStateRoot, std::string &sError);

// The per-game launchers: Lithtech.exe and the game both in the launcher's own folder
GameProfile ShogoProfile(const std::string &sExeDir);
GameProfile Blood2Profile(const std::string &sExeDir);
GameProfile NOLF2Profile(const std::string &sExeDir);
GameProfile NOLFProfile(const std::string &sExeDir);
GameProfile DieHardProfile(const std::string &sExeDir);

// Every archive the game can't start without
std::vector<std::string> RequiredRez(const LaunchSpec &spec);

// The folder the game's archives are read from
std::string DataDir(const LaunchSpec &spec);

// An archive's -rez argument: its name in the game folder, or its full path in another data folder
std::string RezArg(const LaunchSpec &spec, const std::string &sRez);

// The first file that isn't in sDir, or an empty string when all are there
std::string FirstMissing(const std::string &sDir, const std::vector<std::string> &names);

// The addon's folder, which it runs from
std::string AddOnDir(const GameProfile &game);

// Whether the game has an addon and its modules are built
bool HasAddOn(const GameProfile &game);

// Where players put their own archives and levels inside the game folder
extern const char *kCustomFolder;

// The .rez files added in the Custom folder
std::vector<std::string> AvailableRez(const LaunchSpec &spec);

// The launcher's own settings, kept in launcher.ini beside it
struct LauncherSettings
{
    bool m_bAlwaysRez = false;
    std::vector<std::string> m_AlwaysRez;
    bool m_bAddOn = false; // The addon's checkbox
    std::string m_sDataDir; // The chosen data folder, "." for the game folder itself, empty when none is chosen
};

// False when the file can't be read, leaving the defaults
bool LoadSettings(const std::string &sPath, LauncherSettings &settings);

// False when the file can't be written
bool SaveSettings(const std::string &sPath, const LauncherSettings &settings);

// One key=value line of an ini file, empty when it isn't there
std::string GetIniValue(const std::string &sPath, const std::string &sKey);

// Sets one key=value line, keeping the file's other lines
bool SetIniValue(const std::string &sPath, const std::string &sKey, const std::string &sValue);

// The combined launcher's selected game, by its m_sKey, kept in its own launcher.ini (each game's settings are in its folder)
std::string LoadSelectedGame(const std::string &sPath);
bool SaveSelectedGame(const std::string &sPath, const std::string &sKey);

// The engine's argument list. The caller sets the working directory to m_sGameDir
// The engine opens m_EngineRez itself from there, so another data folder passes them too, and itself as GameDataDir
std::vector<std::string> BuildCommandLine(const LaunchSpec &spec);

// Copies each m_SeedDirs folder's files and each m_SeedFiles file from the data folder into the game folder, leaving any file already there alone.
// The game reads them by a path relative to its working directory, so a data folder alone doesn't reach them.
// Does nothing without a data folder. False when a file couldn't be copied, with its path in sError
bool SeedFromDataDir(const LaunchSpec &spec, std::string &sError);

// Joins the arguments into one command line, quoting any with spaces
std::string QuoteArgs(const std::vector<std::string> &args);

} // namespace ltlaunch

#endif
