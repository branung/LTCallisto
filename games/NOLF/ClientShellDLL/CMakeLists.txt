project(NOLF_ClientShellDLL)

# NOLF's client shell. NOLF shipped no project file for it, so every source in the directory is listed.
# It links LT2Compat's client half, which Stdafx.h selects through _CLIENTBUILD.

find_package(SDL2 REQUIRED)

# libs/ServerDir supplies Sync.h off Windows.
# Its stdafx.h shares NOLF's include guard, so on Windows it would replace NOLF's Stdafx.h.
# macOS adds it as a system directory, which is searched after NOLF's own.
if(APPLE)
	include_directories(AFTER SYSTEM ${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/ServerDir)
elseif(NOT WIN32)
	include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/ServerDir)
endif()

if(NOT WIN32)
	# LinSync.h needs dynres.h
	include_directories(${CMAKE_SOURCE_DIR}/libs/DynRes)
endif(NOT WIN32)

add_library(${PROJECT_NAME} SHARED
	BaseFolder.cpp
	BaseLineSystemFX.cpp
	BaseMenu.cpp
	BaseParticleSystemFX.cpp
	BasePolyDrawFX.cpp
	BaseScaleFX.cpp
	BaseSelectionFolder.cpp
	BeamFX.cpp
	BitmapCtrl.cpp
	BodyFX.cpp
	BulletTrailFX.cpp
	CameraOffsetMgr.cpp
	CharacterFX.cpp
	client_physics.cpp
	ClientButeMgr.cpp
	ClientInfoMgr.cpp
	ClientSoundMgr.cpp
	ClientUtilities.cpp
	ClientWeaponUtils.cpp
	CMoveMgr.cpp
	Credits.cpp
	CycleCtrl.cpp
	DamageFXMgr.cpp
	DeathFX.cpp
	DebrisFX.cpp
	DynamicLightFX.cpp
	ExplosionFX.cpp
	FireFX.cpp
	FlashLight.cpp
	FolderAdvDisplay.cpp
	FolderAudio.cpp
	FolderAwards.cpp
	FolderBriefing.cpp
	FolderControls.cpp
	FolderCrosshair.cpp
	FolderCustomControls.cpp
	FolderCustomLevel.cpp
	FolderDifficulty.cpp
	FolderDisplay.cpp
	FolderEffects.cpp
	FolderEscape.cpp
	FolderFavoriteLevels.cpp
	FolderGadgets.cpp
	FolderGallery.cpp
	FolderGame.cpp
	FolderGear.cpp
	FolderHost.cpp
	FolderHostLevels.cpp
	FolderHostOptions.cpp
	FolderIntel.cpp
	FolderInventory.cpp
	FolderJoin.cpp
	FolderJoinLAN.cpp
	FolderJoystick.cpp
	FolderKeyboard.cpp
	FolderLoad.cpp
	FolderMain.cpp
	FolderMgr.cpp
	FolderMission.cpp
	FolderMods.cpp
	FolderMouse.cpp
	FolderMulti.cpp
	FolderMultiBriefing.cpp
	FolderMultiSummary.cpp
	FolderNew.cpp
	FolderObjectives.cpp
	FolderOptions.cpp
	FolderPerformance.cpp
	FolderPlayer.cpp
	FolderSave.cpp
	FolderSingle.cpp
	FolderStats.cpp
	FolderSummary.cpp
	FolderTexture.cpp
	FolderViewInventory.cpp
	FolderWeaponControls.cpp
	FolderWeapons.cpp
	GameClientShell.cpp
	GameSettings.cpp
	GibFX.cpp
	GlobalClientMgr.cpp
	GroupCtrl.cpp
	HeadBobMgr.cpp
	IntelItemMgr.cpp
	InterfaceMeter.cpp
	InterfaceMgr.cpp
	InterfaceResMgr.cpp
	InterfaceSurfMgr.cpp
	InterfaceTimer.cpp
	IpMgr.cpp
	JoystickAxis.cpp
	PadControls.cpp
	KeyFixes.cpp
	KeyState.cpp
	LaserBeam.cpp
	LaserTriggerFX.cpp
	LayoutMgr.cpp
	LeashFX.cpp
	LensFlareFX.cpp
	LightFX.cpp
	LightningFX.cpp
	LightScaleMgr.cpp
	LineSystemFX.cpp
	ListCtrl.cpp
	LoadingScreen.cpp
	LTDecisionWnd.cpp
	LTDialogueWnd.cpp
	LTMaskedWnd.cpp
	LTMenuWnd.cpp
	LTMultiWnd.cpp
	LTTextWnd.cpp
	LtWnd.cpp
	MarkSFX.cpp
	MessageBox.cpp
	MessageBoxCtrl.cpp
	MessageMgr.cpp
	MineFX.cpp
	MissionText.cpp
	MouseMgr.cpp
	MultiplayerMenu.cpp
	Music.cpp
	MuzzleFlashFX.cpp
	MuzzleFlashParticleFX.cpp
	NetInfo.cpp
	NodeController.cpp
	NodeLinesFX.cpp
	ObjEditMgr.cpp
	ObjSpriteFX.cpp
	ParticleExplosionFX.cpp
	ParticleShowerFX.cpp
	ParticleSystemFX.cpp
	ParticleTrailFX.cpp
	ParticleTrailSegmentFX.cpp
	PickupItemFX.cpp
	PlayerCamera.cpp
	PlayerData.cpp
	PlayerSoundFX.cpp
	PlayerStats.cpp
	PlayerVehicleFX.cpp
	PolyDebrisFX.cpp
	PolyGridFX.cpp
	PolyLineFX.cpp
	PopupText.cpp
	ProjectileFX.cpp
	PVFXMgr.cpp
	RandomSparksFX.cpp
	# ScatterFX.cpp is not built, because it is a NOLF2 source that nothing in NOLF uses
	ScreenTintMgr.cpp
	SearchLightFX.cpp
	SFXMgr.cpp
	ShellCasingFX.cpp
	SliderCtrl.cpp
	SmokeFX.cpp
	SoundFX.cpp
	Sparam.cpp
	SpecialFXList.cpp
	sprinklesfx.cpp
	StaticTextCtrl.cpp
	SteamFX.cpp
	Subtitle.cpp
	TracerFX.cpp
	VehicleMgr.cpp
	VideoFX.cpp
	VKDefs.cpp
	WeaponChooser.cpp
	WeaponFX.cpp
	WeaponModel.cpp
	WeatherFX.cpp
	WinUtil.cpp
	../Shared/MissionData.cpp
	# GameAlloc.cpp supplies stdlith's allocator hooks
	../Shared/GameAlloc.cpp
	../Shared/Animator.cpp
	../Shared/AssertMgr.cpp
	../Shared/AttachButeMgr.cpp
	../Shared/BareList.cpp
	../Shared/CommonUtilities.cpp
	../Shared/CRC32.cpp
	../Shared/DamageTypes.cpp
	../Shared/DebrisMgr.cpp
	../Shared/DebugNew.cpp
	../Shared/FXButeMgr.cpp
	../Shared/FXStructs.cpp
	../Shared/GameButeMgr.cpp
	../Shared/GlobalMgr.cpp
	../Shared/MissionMgr.cpp
	../Shared/ModelButeMgr.cpp
	../Shared/NetDefs.cpp
	../Shared/PlayerSummary.cpp
	../Shared/ServerOptionMgr.cpp
	../Shared/SharedFXStructs.cpp
	../Shared/SharedMission.cpp
	../Shared/SoundFilterMgr.cpp
	../Shared/SoundMgr.cpp
	../Shared/Stdafx.cpp
	../Shared/SurfaceFunctions.cpp
	../Shared/SurfaceMgr.cpp
	../Shared/TeamMgr.cpp
	../Shared/TemplateList.cpp
	../Shared/VersionMgr.cpp
	../Shared/WeaponMgr.cpp

	# The SDK sources every game module compiles for itself
	../../../sdk/inc/ltquatbase.cpp
	../../../sdk/inc/LTEulerAngles.cpp
	# The module system that declare_interface and define_interface use
	../../../sdk/inc/iltbaseclass.cpp
	../../../sdk/inc/ltmodule.cpp)

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME CShell)

# _REZFILE, as Object.dsp defines it, reads the attribute files from the mounted archives, where retail ships them
target_compile_definitions(${PROJECT_NAME} PRIVATE _CLIENTBUILD _REZFILE)
if(NOLF_DEBUG_KEYS)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NOLF_DEBUG_KEYS)
endif(NOLF_DEBUG_KEYS)

include_directories(./
	../Shared
	../ClientRes
	../../../sdk/inc
	../../../libs/MFCStub
	../../../libs/stdlith
	../../../libs/ButeMgr
	../../../libs/CryptMgr
	../../../libs/lith
	../../../libs/RegMgr
	../../../libs/LT2Compat
	# LT2 headers for interfaces Jupiter lacks, after sdk/inc so a name Jupiter has is Jupiter's
	../../../libs/LT2Compat/lt2
	# LT2's GUI headers. libs/LTGUIMgr is a different library with the same header names, so it stays off this path.
	../../../libs/LT2Compat/lithshared/ltguimgr
	# GameSpy's client headers, for FolderJoin.h
	../../../libs/LT2Compat/lithshared/gamespy/gamespyclientmgr
	${SDL2_INCLUDE_DIRS})

# NOLF reuses for loop variables after the loop, as MSVC 6 allowed
if(MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE /Zc:forScope-)

	# C4263 reports a method that no longer overrides, which the stub base class would otherwise hide
	target_compile_options(${PROJECT_NAME} PRIVATE /w14263)
endif()

target_link_libraries(${PROJECT_NAME}
	LIB_LTMem
	LIB_ButeMgr
	LIB_CryptMgr
	LIB_Lith
	LIB_MFCStub
	LIB_RegMgr
	LIB_StdLith
		# Not LIB_LTGUIMgr, which could answer a missing LT2Compat body with an unrelated one
	LIB_LT2CompatClient
		# The GameSpy server browser, stubbed, with its include paths
	LIB_GameSpyStub
	${SDL2_LIBRARIES})

# A redefined engine constant is an error, and drifted virtuals are reported
if(MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE /we4005)
else()
	target_compile_options(${PROJECT_NAME} PRIVATE -Woverloaded-virtual)
endif()

if(LINUX)
	set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-fPIC")
	target_link_options(${PROJECT_NAME} PRIVATE -Wl,--no-undefined)
	# GNU unique symbols keep the module loaded until exit, when the static shell's destructor would reach a finished engine
	target_compile_options(${PROJECT_NAME} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fno-gnu-unique>)
endif(LINUX)
