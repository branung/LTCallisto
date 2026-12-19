project(NOLF_ObjectDLL)

# NOLF's server objects. The source list is Monolith's own Object.dsp, which leaves out six dead files on disk.
#
# AnimationLex.cpp and AnimationParse.cpp are flex and bison output, generated once from this directory with:
#
#     ../flex.exe  -Pyyanimation -oAnimationLex.cpp AnimationLex.l
#     ../bison.exe --defines -v -pyyanimation -oAnimationParse.cpp AnimationParse.y
#     mv animationparse.cpp   AnimationParse.cpp
#     mv animationparse.cpp.h AnimationLexSymbols.h
#     rm  animationparse.cpp.output

find_package(SDL2 REQUIRED)

add_library(${PROJECT_NAME} SHARED
	AI.cpp
	AIAnimal.cpp
	AIAnimalState.cpp
	AIAnimalStrategy.cpp
	AIBrain.cpp
	AIButeMgr.cpp
	AIDog.cpp
	AIDogReactions.cpp
	AIGroup.cpp
	AIHelicopter.cpp
	AIHuman.cpp
	AIHumanReactions.cpp
	AIHumans.cpp
	AIHumanState.cpp
	AIHumanStrategy.cpp
	AIMovement.cpp
	AINode.cpp
	AINodeMgr.cpp
	AINudge.cpp
	AIPath.cpp
	AIPathMgr.cpp
	AIPoodle.cpp
	AIReactions.cpp
	AIRegion.cpp
	AIRegionMgr.cpp
	AISense.cpp
	AIShark.cpp
	AISounds.cpp
	AIState.cpp
	AISteering.cpp
	AITarget.cpp
	AIUtils.cpp
	AIVehicle.cpp
	AIVehicleState.cpp
	AIVehicleStrategy.cpp
	AIVolume.cpp
	AIVolumeMgr.cpp
	Alarm.cpp
	AmmoBox.cpp
	AnimationLex.cpp
	AnimationMgr.cpp
	AnimationMgrHuman.cpp
	AnimationParse.cpp
	AnimationParser.cpp
	AnimatorAIAnimal.cpp
	AnimatorAIVehicle.cpp
	AnimatorPlayer.cpp
	Attachments.cpp
	Body.cpp
	BodyState.cpp
	Breakable.cpp
	CachedFiles.cpp
	Camera.cpp
	Character.cpp
	CharacterHitBox.cpp
	CharacterMgr.cpp
	CinematicTrigger.cpp
	ClientLightFX.cpp
	ClientSFX.cpp
	ClientWeaponSFX.cpp
	CommandMgr.cpp
	Controller.cpp
	DebrisFuncs.cpp
	Destructible.cpp
	DestructibleModel.cpp
	DialogueWindow.cpp
	DisplayMeter.cpp
	DisplayTimer.cpp
	Door.cpp
	DoorKnob.cpp
	Editable.cpp
	EventCounter.cpp
	ExitTrigger.cpp
	Explosion.cpp
	Fire.cpp
	GameBase.cpp
	GameServerShell.cpp
	GameStartPoint.cpp
	GearItems.cpp
	GlobalServerMgr.cpp
	Group.cpp
	HHWeaponModel.cpp
	HingedDoor.cpp
	Intelligence.cpp
	IntelMgr.cpp
	Key.cpp
	KeyData.cpp
	KeyFramer.cpp
	keyframer_light.cpp
	KeyPad.cpp
	LaserTrigger.cpp
	Lightning.cpp
	Lock.cpp
	Mine.cpp
	ModItem.cpp
	MusicMgr.cpp
	MyGameSpyMgr.cpp
	NodeLine.cpp
	# object_list.cpp is not built, because ltengineobjects.cpp below already expands its DEFINE_CLASSES()
	ObjectiveSprite.cpp
	ObjectRemover.cpp
	ParticleSystem.cpp
	PickupItem.cpp
	PlayerObj.cpp
	PlayerVehicle.cpp
	PolyGrid.cpp
	Projectile.cpp
	ProjectileTypes.cpp
	Prop.cpp
	PropType.cpp
	PropTypeMgr.cpp
	RandomSpawner.cpp
	RotatingDoor.cpp
	RotatingWorldModel.cpp
	ScaleSprite.cpp
	Scanner.cpp
	ScreenShake.cpp
	SearchLight.cpp
	SecurityCamera.cpp
	ServerButeMgr.cpp
	ServerMark.cpp
	ServerSoundMgr.cpp
	ServerUtilities.cpp
	SFXFuncs.cpp
	SoundFX.cpp
	Sparam.cpp
	Spawner.cpp
	Speaker.cpp
	Sprinkles.cpp
	Steam.cpp
	Switch.cpp
	TeleportPoint.cpp
	TranslucentWorldModel.cpp
	Trigger.cpp
	Video.cpp
	VolumeBrush.cpp
	VolumeBrushTypes.cpp
	Weapon.cpp
	WeaponItems.cpp
	Weapons.cpp
	WorldModelDebris.cpp
	WorldProperties.cpp
	ZipHook.cpp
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
	../Shared/MissionData.cpp
	../Shared/MissionMgr.cpp
	../Shared/ModelButeMgr.cpp
	../Shared/NetDefs.cpp
	../Shared/PlayerSummary.cpp
	../Shared/ServerOptionMgr.cpp
	../Shared/SharedFXStructs.cpp
	../Shared/SharedMission.cpp
	../Shared/SharedMovement.cpp
	../Shared/SoundFilterMgr.cpp
	../Shared/SoundMgr.cpp
	../Shared/Stdafx.cpp
	../Shared/SurfaceFunctions.cpp
	../Shared/SurfaceMgr.cpp
	../Shared/TeamMgr.cpp
	../Shared/TemplateList.cpp
	../Shared/VersionMgr.cpp
	../Shared/WeaponMgr.cpp

	# The SDK sources every game module compiles for itself. GameAlloc.cpp supplies stdlith's allocator hooks.
	../Shared/GameAlloc.cpp
	../../../sdk/inc/iltbaseclass.cpp
	../../../sdk/inc/ltmodule.cpp
	../../../sdk/inc/ltengineobjects.cpp
	../../../sdk/inc/ltobjref.cpp
	../../../sdk/inc/ltquatbase.cpp
	../../../sdk/inc/LTEulerAngles.cpp)

# _REZFILE, as Object.dsp defines it, reads the attribute files from the mounted archives, where retail ships them
target_compile_definitions(${PROJECT_NAME} PRIVATE _REZFILE)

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
	# GameSpyMgr.h, a stub that always reports failure, which NOLF already handles
	../gamespy_stub
	${SDL2_INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME}
	LIB_LTMem
	LIB_ButeMgr
	LIB_CryptMgr
	LIB_Lith
	LIB_MFCStub
	LIB_RegMgr
	LIB_StdLith
	LIB_LT2Compat
	${SDL2_LIBRARIES})

set_target_properties(${PROJECT_NAME}
	PROPERTIES OUTPUT_NAME Object
	SUFFIX .lto)

# A redefined engine constant is a compile error, because a redefinition can move a shared struct's fields
if(MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE /we4005)
else()
	# Reports a virtual whose signature drifted from Jupiter's and no longer overrides
	target_compile_options(${PROJECT_NAME} PRIVATE -Woverloaded-virtual)
endif()

if(LINUX)
	set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-fPIC")
	# The generated parser declares register locals, which Clang rejects
	target_compile_options(${PROJECT_NAME} PRIVATE $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wno-register>)

	# Every symbol resolved at link time, as on Windows
	target_link_options(${PROJECT_NAME} PRIVATE -Wl,--no-undefined)
endif(LINUX)
