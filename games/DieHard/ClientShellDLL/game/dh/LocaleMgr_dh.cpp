// Die Hard's locale table, a bute manager over the localized text and layout in Attributes\locale.txt.
// The language is "english" unless custom.cfg names another, and every string falls back to "undefined".

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ltbasedefs.h"
#include "DHButeMgr.h"

char* DH_GetCustomCfgValue(const char* szKey);

#define LOCALE_DEFAULT_LANGUAGE		"english"
#define LOCALE_LANGUAGE_KEY			"language"

#include "LocaleMgr_dh.h"

CDHLocaleMgr g_DieHardLocaleMgr;

CDHLocaleMgr* g_pLocaleMgr = LTNULL;

CDHLocaleMgr::~CDHLocaleMgr()
{
}

// The language from custom.cfg, else English
LTBOOL CDHLocaleMgr::Init(const char* szAttributeFile)
{
	char szLanguage[50];
	strcpy(szLanguage, LOCALE_DEFAULT_LANGUAGE);

	char* pLanguage = DH_GetCustomCfgValue(LOCALE_LANGUAGE_KEY);
	if (pLanguage)
	{
		strcpy(szLanguage, pLanguage);
	}

	return Init(szLanguage, szAttributeFile);
}

LTBOOL CDHLocaleMgr::Init(const char* szLanguage, const char* szAttributeFile)
{
	if (g_pLocaleMgr || !szAttributeFile) return LTFALSE;

	g_pLocaleMgr = this;

	if (!Parse(szAttributeFile)) return LTFALSE;

	char szStrings[100];
	char szCoords[100];
	char szFonts[100];

	strcpy(szStrings, szLanguage);
	strcat(szStrings, "_strings");
	strcpy(szFonts, szLanguage);
	strcat(szFonts, "_fonts");
	strcpy(szCoords, szLanguage);
	strcat(szCoords, "_coords");

	m_szGameTitle = m_buteMgr.GetStringDef(szStrings, "game_title");
	m_szD3dError1 = m_buteMgr.GetStringDef(szStrings, "d3d_error1");
	m_szMainMenu = m_buteMgr.GetStringDef(szStrings, "main_menu");
	m_szOptions = m_buteMgr.GetStringDef(szStrings, "options");
	m_szYouSure = m_buteMgr.GetStringDef(szStrings, "you_sure");
	m_szYes = m_buteMgr.GetStringDef(szStrings, "yes");
	m_szNo = m_buteMgr.GetStringDef(szStrings, "no");
	m_szNewGame = m_buteMgr.GetStringDef(szStrings, "new_game");
	m_szVideo = m_buteMgr.GetStringDef(szStrings, "video");
	m_szResolution = m_buteMgr.GetStringDef(szStrings, "resolution");
	m_szTextureDepth = m_buteMgr.GetStringDef(szStrings, "texture_depth");
	m_szSubtitles = m_buteMgr.GetStringDef(szStrings, "subtitles");
	m_szAdvancedGfx = m_buteMgr.GetStringDef(szStrings, "advanced_gfx");
	m_szGameplay = m_buteMgr.GetStringDef(szStrings, "gameplay");
	m_szAutoPickup = m_buteMgr.GetStringDef(szStrings, "auto_pickup");
	m_szAutoReload = m_buteMgr.GetStringDef(szStrings, "auto_reload");
	m_szConfirm = m_buteMgr.GetStringDef(szStrings, "confirm");
	m_szOverwrite = m_buteMgr.GetStringDef(szStrings, "overwrite");
	m_szOverwrite2 = m_buteMgr.GetStringDef(szStrings, "overwrite2");
	m_szAudio = m_buteMgr.GetStringDef(szStrings, "audio");
	m_szSfxVolume = m_buteMgr.GetStringDef(szStrings, "sfx_volume");
	m_szMusicVolume = m_buteMgr.GetStringDef(szStrings, "music_volume");
	m_szControls = m_buteMgr.GetStringDef(szStrings, "controls");
	m_szUseJoystick = m_buteMgr.GetStringDef(szStrings, "use_joystick");
	m_szCfgJoystick = m_buteMgr.GetStringDef(szStrings, "cfg_joystick");
	m_szCfgMouse = m_buteMgr.GetStringDef(szStrings, "cfg_mouse");
	m_szCfgCtrls = m_buteMgr.GetStringDef(szStrings, "cfg_ctrls");
	m_szDefaultCfgCtrls = m_buteMgr.GetStringDef(szStrings, "default_cfg_ctrls");
	m_szJoystick = m_buteMgr.GetStringDef(szStrings, "joystick");
	m_szJoystickAxis = m_buteMgr.GetStringDef(szStrings, "joystick_axis");
	m_szXAxis = m_buteMgr.GetStringDef(szStrings, "x_axis");
	m_szYAxis = m_buteMgr.GetStringDef(szStrings, "y_axis");
	m_szZAxis = m_buteMgr.GetStringDef(szStrings, "z_axis");
	m_szZRotation = m_buteMgr.GetStringDef(szStrings, "z_rotation");
	m_szXAxisDead = m_buteMgr.GetStringDef(szStrings, "x_axis_dead");
	m_szYAxisDead = m_buteMgr.GetStringDef(szStrings, "y_axis_dead");
	m_szInvertY = m_buteMgr.GetStringDef(szStrings, "invert_y");
	m_szMechMode = m_buteMgr.GetStringDef(szStrings, "mech_mode");
	m_szTurnAxis = m_buteMgr.GetStringDef(szStrings, "turn_axis");
	m_szDeadZone = m_buteMgr.GetStringDef(szStrings, "dead_zone");
	m_szInvert = m_buteMgr.GetStringDef(szStrings, "invert");
	m_szPrev = m_buteMgr.GetStringDef(szStrings, "prev");
	m_szNext = m_buteMgr.GetStringDef(szStrings, "next");
	m_szLookAxis = m_buteMgr.GetStringDef(szStrings, "look_axis");
	m_szMoveAxis = m_buteMgr.GetStringDef(szStrings, "move_axis");
	m_szStrafeAxis = m_buteMgr.GetStringDef(szStrings, "strafe_axis");
	m_szAdvanced = m_buteMgr.GetStringDef(szStrings, "advanced");
	m_szBilinear = m_buteMgr.GetStringDef(szStrings, "bilinear");
	m_szDetailTextures = m_buteMgr.GetStringDef(szStrings, "detail_textures");
	m_szDecals = m_buteMgr.GetStringDef(szStrings, "decals");
	m_szKeyboard = m_buteMgr.GetStringDef(szStrings, "keyboard");
	m_szMouse = m_buteMgr.GetStringDef(szStrings, "mouse");
	m_szInvertMouse = m_buteMgr.GetStringDef(szStrings, "invert_mouse");
	m_szSensitivity = m_buteMgr.GetStringDef(szStrings, "sensitivity");
	m_szResolution2 = m_buteMgr.GetStringDef(szStrings, "resolution2");
	m_szTextureDepth2 = m_buteMgr.GetStringDef(szStrings, "texture_depth2");
	m_szBit16 = m_buteMgr.GetStringDef(szStrings, "bit16");
	m_szBit32 = m_buteMgr.GetStringDef(szStrings, "bit32");
	m_szGameOver = m_buteMgr.GetStringDef(szStrings, "game_over");
	m_szGameSaved = m_buteMgr.GetStringDef(szStrings, "game_saved");
			// No shipped LOCALE.TXT has this key, so the CD release's own text is shown when it is missing
	if (!m_szGameSaved || !strcmp(m_szGameSaved, "undefined"))
		m_szGameSaved = "Game saved.";
	m_szToMainMenu = m_buteMgr.GetStringDef(szStrings, "to_main_menu");
	m_szCustomMenu = m_buteMgr.GetStringDef(szStrings, "custom_menu");
	m_szBack = m_buteMgr.GetStringDef(szStrings, "back");
	m_szSaveGameMenu = m_buteMgr.GetStringDef(szStrings, "save_game_menu");
	m_szQuickSave = m_buteMgr.GetStringDef(szStrings, "quick_save");
	m_szSavedGames = m_buteMgr.GetStringDef(szStrings, "saved_games");
	m_szLoadGameMenu = m_buteMgr.GetStringDef(szStrings, "load_game_menu");
	m_szQuickLoad = m_buteMgr.GetStringDef(szStrings, "quick_load");
	m_szAutoSave = m_buteMgr.GetStringDef(szStrings, "auto_save");
	m_szEasy = m_buteMgr.GetStringDef(szStrings, "easy");
	m_szLow = m_buteMgr.GetStringDef(szStrings, "low");
	m_szHigh = m_buteMgr.GetStringDef(szStrings, "high");
	m_szMipmapDetail = m_buteMgr.GetStringDef(szStrings, "mipmap_detail");
	m_szMipmapMedium = m_buteMgr.GetStringDef(szStrings, "mipmap_medium");
	m_szMedium = m_buteMgr.GetStringDef(szStrings, "medium");
	m_szHard = m_buteMgr.GetStringDef(szStrings, "hard");
	m_szEasyDesc = m_buteMgr.GetStringDef(szStrings, "easy_desc");
	m_szMediumDesc = m_buteMgr.GetStringDef(szStrings, "medium_desc");
	m_szHardDesc = m_buteMgr.GetStringDef(szStrings, "hard_desc");
	m_szGamma = m_buteMgr.GetStringDef(szStrings, "gamma");
	m_szNotUsed = m_buteMgr.GetStringDef(szStrings, "not_used");
	m_szAt = m_buteMgr.GetStringDef(szStrings, "at");
	m_szAm = m_buteMgr.GetStringDef(szStrings, "am");
	m_szPm = m_buteMgr.GetStringDef(szStrings, "pm");
	m_szRestartLevel = m_buteMgr.GetStringDef(szStrings, "restart_level");
	m_szRestart = m_buteMgr.GetStringDef(szStrings, "restart");
	m_szDisabled = m_buteMgr.GetStringDef(szStrings, "disabled");
	m_szPressButton = m_buteMgr.GetStringDef(szStrings, "press_button");
	m_szUndefined = m_buteMgr.GetStringDef(szStrings, "undefined");
	m_szSoundFlt = m_buteMgr.GetStringDef(szStrings, "sound_flt");
	m_szMouseSmoothing = m_buteMgr.GetStringDef(szStrings, "mouse_smoothing");
	m_szForward = m_buteMgr.GetStringDef(szStrings, "forward");
	m_szReverse = m_buteMgr.GetStringDef(szStrings, "reverse");
	m_szTurnLeft = m_buteMgr.GetStringDef(szStrings, "turn_left");
	m_szTurnRight = m_buteMgr.GetStringDef(szStrings, "turn_right");
	m_szStrafeLeft = m_buteMgr.GetStringDef(szStrings, "strafe_left");
	m_szStrafeRight = m_buteMgr.GetStringDef(szStrings, "strafe_right");
	m_szCrouch = m_buteMgr.GetStringDef(szStrings, "crouch");
	m_szJump = m_buteMgr.GetStringDef(szStrings, "jump");
	m_szRun = m_buteMgr.GetStringDef(szStrings, "run");
	m_szAlwaysRun = m_buteMgr.GetStringDef(szStrings, "always_run");
	m_szZippo = m_buteMgr.GetStringDef(szStrings, "zippo");
	m_szBadge = m_buteMgr.GetStringDef(szStrings, "badge");
	m_szRadio = m_buteMgr.GetStringDef(szStrings, "radio");
	m_szPrimaryWeapon = m_buteMgr.GetStringDef(szStrings, "primary_weapon");
	m_szSecondaryWeapon = m_buteMgr.GetStringDef(szStrings, "secondary_weapon");
	m_szHolster = m_buteMgr.GetStringDef(szStrings, "holster");
	m_szReload = m_buteMgr.GetStringDef(szStrings, "reload");
	m_szActivate = m_buteMgr.GetStringDef(szStrings, "activate");
	m_szObjectives = m_buteMgr.GetStringDef(szStrings, "objectives");
	m_szNextWeapon = m_buteMgr.GetStringDef(szStrings, "next_weapon");
	m_szPrevWeapon = m_buteMgr.GetStringDef(szStrings, "prev_weapon");
	m_szPersonView = m_buteMgr.GetStringDef(szStrings, "person_view");
	m_szLeanLeft = m_buteMgr.GetStringDef(szStrings, "lean_left");
	m_szLeanRight = m_buteMgr.GetStringDef(szStrings, "lean_right");
	m_szFireWeapon = m_buteMgr.GetStringDef(szStrings, "fire_weapon");
	m_szAltFire = m_buteMgr.GetStringDef(szStrings, "alt_fire");
	m_szLookUp = m_buteMgr.GetStringDef(szStrings, "look_up");
	m_szLookDown = m_buteMgr.GetStringDef(szStrings, "look_down");
	m_szButton0 = m_buteMgr.GetStringDef(szStrings, "button_0");
	m_szButton1 = m_buteMgr.GetStringDef(szStrings, "button_1");
	m_szLeftAlt = m_buteMgr.GetStringDef(szStrings, "left_alt");
	m_szRightAlt = m_buteMgr.GetStringDef(szStrings, "right_alt");
	m_szNumpad1 = m_buteMgr.GetStringDef(szStrings, "numpad_1");
	m_szNumpad2 = m_buteMgr.GetStringDef(szStrings, "numpad_2");
	m_szNumpad3 = m_buteMgr.GetStringDef(szStrings, "numpad_3");
	m_szNumpad4 = m_buteMgr.GetStringDef(szStrings, "numpad_4");
	m_szNumpad5 = m_buteMgr.GetStringDef(szStrings, "numpad_5");
	m_szNumpad6 = m_buteMgr.GetStringDef(szStrings, "numpad_6");
	m_szNumpad7 = m_buteMgr.GetStringDef(szStrings, "numpad_7");
	m_szNumpad8 = m_buteMgr.GetStringDef(szStrings, "numpad_8");
	m_szNumpad9 = m_buteMgr.GetStringDef(szStrings, "numpad_9");
	m_szNumpadPlus = m_buteMgr.GetStringDef(szStrings, "numpad_plus");
	m_szNumpadMinus = m_buteMgr.GetStringDef(szStrings, "numpad_minus");
	m_szNumpadMul = m_buteMgr.GetStringDef(szStrings, "numpad_mul");
	m_szNumpadDiv = m_buteMgr.GetStringDef(szStrings, "numpad_div");
	m_szUpArrow = m_buteMgr.GetStringDef(szStrings, "up_arrow");
	m_szLeftArrow = m_buteMgr.GetStringDef(szStrings, "left_arrow");
	m_szDownArrow = m_buteMgr.GetStringDef(szStrings, "down_arrow");
	m_szRightArrow = m_buteMgr.GetStringDef(szStrings, "right_arrow");
	m_szPgUp = m_buteMgr.GetStringDef(szStrings, "pg_up");
	m_szPgDown = m_buteMgr.GetStringDef(szStrings, "pg_down");
	m_szHome = m_buteMgr.GetStringDef(szStrings, "home");
	m_szEnd = m_buteMgr.GetStringDef(szStrings, "end");
	m_szBackspace = m_buteMgr.GetStringDef(szStrings, "backspace");
	m_szTab = m_buteMgr.GetStringDef(szStrings, "tab");
	m_szEnter = m_buteMgr.GetStringDef(szStrings, "enter");
	m_szLeftCtrl = m_buteMgr.GetStringDef(szStrings, "left_ctrl");
	m_szRightCtrl = m_buteMgr.GetStringDef(szStrings, "right_ctrl");
	m_szLeftShift = m_buteMgr.GetStringDef(szStrings, "left_shift");
	m_szRightShift = m_buteMgr.GetStringDef(szStrings, "right_shift");
	m_szSpace = m_buteMgr.GetStringDef(szStrings, "space");
	m_szCapsLock = m_buteMgr.GetStringDef(szStrings, "caps_lock");
	m_szWheelUp = m_buteMgr.GetStringDef(szStrings, "wheel_up");
	m_szWheelDown = m_buteMgr.GetStringDef(szStrings, "wheel_down");
	m_szMapMap1 = m_buteMgr.GetStringDef(szStrings, "map_map_1");
	m_szMap321 = m_buteMgr.GetStringDef(szStrings, "map_32_1");
	m_szMapElevator1 = m_buteMgr.GetStringDef(szStrings, "map_elevator_1");
	m_szMap391 = m_buteMgr.GetStringDef(szStrings, "map_39_1");
	m_szMapRoof1 = m_buteMgr.GetStringDef(szStrings, "map_roof_1");
	m_szMap392 = m_buteMgr.GetStringDef(szStrings, "map_39_2");
	m_szMap382 = m_buteMgr.GetStringDef(szStrings, "map_38_2");
	m_szMapBasement1 = m_buteMgr.GetStringDef(szStrings, "map_basement_1");
	m_szMapParkade1 = m_buteMgr.GetStringDef(szStrings, "map_parkade_1");
	m_szMapBasement2 = m_buteMgr.GetStringDef(szStrings, "map_basement_2");
	m_szMapSubbasement1 = m_buteMgr.GetStringDef(szStrings, "map_subbasement_1");
	m_szMapSewer1 = m_buteMgr.GetStringDef(szStrings, "map_sewer_1");
	m_szMapSubbasement2 = m_buteMgr.GetStringDef(szStrings, "map_subbasement_2");
	m_szMap41 = m_buteMgr.GetStringDef(szStrings, "map_4_1");
	m_szMap211 = m_buteMgr.GetStringDef(szStrings, "map_21_1");
	m_szMap201 = m_buteMgr.GetStringDef(szStrings, "map_20_1");
	m_szMap51 = m_buteMgr.GetStringDef(szStrings, "map_5_1");
	m_szMap331 = m_buteMgr.GetStringDef(szStrings, "map_33_1");
	m_szMap231 = m_buteMgr.GetStringDef(szStrings, "map_23_1");
	m_szMap393 = m_buteMgr.GetStringDef(szStrings, "map_39_3");
	m_szMap332 = m_buteMgr.GetStringDef(szStrings, "map_33_2");
	m_szMap341 = m_buteMgr.GetStringDef(szStrings, "map_34_1");
	m_szMapVault1 = m_buteMgr.GetStringDef(szStrings, "map_vault_1");
	m_szMap342 = m_buteMgr.GetStringDef(szStrings, "map_34_2");
	m_szMap351 = m_buteMgr.GetStringDef(szStrings, "map_35_1");
	m_szMapSubbasement3 = m_buteMgr.GetStringDef(szStrings, "map_subbasement_3");
	m_szMapElevator3 = m_buteMgr.GetStringDef(szStrings, "map_elevator_3");
	m_szMap394 = m_buteMgr.GetStringDef(szStrings, "map_39_4");
	m_szMapRoof2 = m_buteMgr.GetStringDef(szStrings, "map_roof_2");
	m_szMap304 = m_buteMgr.GetStringDef(szStrings, "map_30_4");
	m_szMap311 = m_buteMgr.GetStringDef(szStrings, "map_31_1");
	m_szMapVault2 = m_buteMgr.GetStringDef(szStrings, "map_vault_2");
	m_nFontFont1 = m_buteMgr.GetInt(szFonts, "font1");
	m_nFontFont2 = m_buteMgr.GetInt(szFonts, "font2");
	m_nFontFont3 = m_buteMgr.GetInt(szFonts, "font3");
	m_nFontBackgrounda = m_buteMgr.GetInt(szFonts, "backgrounda");
	m_nFontBackgroundb = m_buteMgr.GetInt(szFonts, "backgroundb");
	m_nFontNewgame = m_buteMgr.GetInt(szFonts, "newgame");
	m_nFontSavegame = m_buteMgr.GetInt(szFonts, "savegame");
	m_nFontLoadgame = m_buteMgr.GetInt(szFonts, "loadgame");
	m_nFontOptions = m_buteMgr.GetInt(szFonts, "options");
	m_nFontExit = m_buteMgr.GetInt(szFonts, "exit");
	m_nFontNewtext = m_buteMgr.GetInt(szFonts, "newtext");
	m_nFontSavetext = m_buteMgr.GetInt(szFonts, "savetext");
	m_nFontLoadtext = m_buteMgr.GetInt(szFonts, "loadtext");
	m_nFontOptionstext = m_buteMgr.GetInt(szFonts, "optionstext");
	m_nFontExittext = m_buteMgr.GetInt(szFonts, "exittext");
	m_nFontVideotext = m_buteMgr.GetInt(szFonts, "videotext");
	m_nFontAudiotext = m_buteMgr.GetInt(szFonts, "audiotext");
	m_nFontControlstext = m_buteMgr.GetInt(szFonts, "controlstext");
	m_nFontBacktext = m_buteMgr.GetInt(szFonts, "backtext");
	m_nFontVideo = m_buteMgr.GetInt(szFonts, "video");
	m_nFontAudio = m_buteMgr.GetInt(szFonts, "audio");
	m_nFontControls = m_buteMgr.GetInt(szFonts, "controls");
	m_nFontBack = m_buteMgr.GetInt(szFonts, "back");
	m_nFontWelcome = m_buteMgr.GetInt(szFonts, "welcome");
	m_nFontResumetext = m_buteMgr.GetInt(szFonts, "resumetext");
	m_nFontResume = m_buteMgr.GetInt(szFonts, "resume");
	m_nFontGameplaytext = m_buteMgr.GetInt(szFonts, "gameplaytext");
	m_nFontGameplay = m_buteMgr.GetInt(szFonts, "gameplay");
	m_nYouSurex = m_buteMgr.GetInt(szCoords, "you_surex");
	m_nYouSurey = m_buteMgr.GetInt(szCoords, "you_surey");
	m_nYouSureYesx = m_buteMgr.GetInt(szCoords, "you_sure_yesx");
	m_nYouSureYesy = m_buteMgr.GetInt(szCoords, "you_sure_yesy");
	m_nYouSureNox = m_buteMgr.GetInt(szCoords, "you_sure_nox");
	m_nYouSureNoy = m_buteMgr.GetInt(szCoords, "you_sure_noy");
	m_nRightx = m_buteMgr.GetInt(szCoords, "rightx");
	m_nRighty = m_buteMgr.GetInt(szCoords, "righty");
	m_nMainstartx = m_buteMgr.GetInt(szCoords, "mainstartx");
	m_nMainstarty = m_buteMgr.GetInt(szCoords, "mainstarty");
	m_nOptionsstartx = m_buteMgr.GetInt(szCoords, "optionsstartx");
	m_nOptionsstarty = m_buteMgr.GetInt(szCoords, "optionsstarty");
	m_nNewgamestartx = m_buteMgr.GetInt(szCoords, "newgamestartx");
	m_nNewgamestarty = m_buteMgr.GetInt(szCoords, "newgamestarty");
	m_nLoadgamestartx = m_buteMgr.GetInt(szCoords, "loadgamestartx");
	m_nLoadgamestarty = m_buteMgr.GetInt(szCoords, "loadgamestarty");
	m_nLoadgamestartx2 = m_buteMgr.GetInt(szCoords, "loadgamestartx");
	m_nVideostarty = m_buteMgr.GetInt(szCoords, "videostarty");
	m_nControlsstartx = m_buteMgr.GetInt(szCoords, "controlsstartx");
	m_nControlsstarty = m_buteMgr.GetInt(szCoords, "controlsstarty");
	m_nAudiostartx = m_buteMgr.GetInt(szCoords, "audiostartx");
	m_nAudiostarty = m_buteMgr.GetInt(szCoords, "audiostarty");
	m_nGameplaystartx = m_buteMgr.GetInt(szCoords, "gameplaystartx");
	m_nGameplaystarty = m_buteMgr.GetInt(szCoords, "gameplaystarty");
	m_nWelcomex = m_buteMgr.GetInt(szCoords, "welcomex");
	m_nWelcomey = m_buteMgr.GetInt(szCoords, "welcomey");
	m_nDevx = m_buteMgr.GetInt(szCoords, "devx");
	m_nDevy = m_buteMgr.GetInt(szCoords, "devy");
	m_nLeftquitposx = m_buteMgr.GetInt(szCoords, "leftquitposx");
	m_nLeftquitposy = m_buteMgr.GetInt(szCoords, "leftquitposy");
	m_nRightmenustartx = m_buteMgr.GetInt(szCoords, "rightmenustartx");
	m_nRightmenustarty = m_buteMgr.GetInt(szCoords, "rightmenustarty");
	m_nRightmenuendx = m_buteMgr.GetInt(szCoords, "rightmenuendx");
	m_nRightmenuendy = m_buteMgr.GetInt(szCoords, "rightmenuendy");
	m_nRightquitposx = m_buteMgr.GetInt(szCoords, "rightquitposx");
	m_nRightquitposy = m_buteMgr.GetInt(szCoords, "rightquitposy");
	m_nSavetextx = m_buteMgr.GetInt(szCoords, "savetextx");
	m_nSavetexty = m_buteMgr.GetInt(szCoords, "savetexty");
	m_nLoadtextx = m_buteMgr.GetInt(szCoords, "loadtextx");
	m_nLoadtexty = m_buteMgr.GetInt(szCoords, "loadtexty");
	m_nOptionstextx = m_buteMgr.GetInt(szCoords, "optionstextx");
	m_nOptionstexty = m_buteMgr.GetInt(szCoords, "optionstexty");
	m_nExittextx = m_buteMgr.GetInt(szCoords, "exittextx");
	m_nExittexty = m_buteMgr.GetInt(szCoords, "exittexty");
	m_nAudiotextx = m_buteMgr.GetInt(szCoords, "audiotextx");
	m_nAudiotexty = m_buteMgr.GetInt(szCoords, "audiotexty");
	m_nControlstextx = m_buteMgr.GetInt(szCoords, "controlstextx");
	m_nControlstexty = m_buteMgr.GetInt(szCoords, "controlstexty");
	m_nGameplaytextx = m_buteMgr.GetInt(szCoords, "gameplaytextx");
	m_nGameplaytexty = m_buteMgr.GetInt(szCoords, "gameplaytexty");
	m_nBacktextx = m_buteMgr.GetInt(szCoords, "backtextx");
	m_nBacktexty = m_buteMgr.GetInt(szCoords, "backtexty");
	m_nNewbacktextx = m_buteMgr.GetInt(szCoords, "newbacktextx");
	m_nNewbacktexty = m_buteMgr.GetInt(szCoords, "newbacktexty");
	m_nResumetextx = m_buteMgr.GetInt(szCoords, "resumetextx");
	m_nResumetexty = m_buteMgr.GetInt(szCoords, "resumetexty");
	m_nNewx = m_buteMgr.GetInt(szCoords, "newx");
	m_nNewy = m_buteMgr.GetInt(szCoords, "newy");
	m_nStartx = m_buteMgr.GetInt(szCoords, "startx");
	m_nStarty = m_buteMgr.GetInt(szCoords, "starty");
	m_nSavex = m_buteMgr.GetInt(szCoords, "savex");
	m_nSavey = m_buteMgr.GetInt(szCoords, "savey");
	m_nLoadx = m_buteMgr.GetInt(szCoords, "loadx");
	m_nLoady = m_buteMgr.GetInt(szCoords, "loady");
	m_nOptionsx = m_buteMgr.GetInt(szCoords, "optionsx");
	m_nOptionsy = m_buteMgr.GetInt(szCoords, "optionsy");
	m_nExitx = m_buteMgr.GetInt(szCoords, "exitx");
	m_nExity = m_buteMgr.GetInt(szCoords, "exity");
	m_nResumex = m_buteMgr.GetInt(szCoords, "resumex");
	m_nResumey = m_buteMgr.GetInt(szCoords, "resumey");

	return LTTRUE;
}

// An empty Term the shell's destructor calls
void CDHLocaleMgr::Term()
{
}

