cmake_minimum_required(VERSION 3.16)
project(Lithtech)

# macOS takes every Linux path and adds if(APPLE) only where it differs.
#   -ffp-contract=off  Clang fuses a*b+c on arm64
#   .so suffix         modules are loaded by their Linux names, and dlopen ignores what a Mach-O file is called
#   libs/MacCompat     stand-ins for glibc and Linux kernel headers macOS lacks
#   openal-soft        Homebrew's is keg only, so pkg-config cannot see it unasked
if(APPLE)
    add_compile_options(-ffp-contract=off)
    # The macOS SDK marks sprintf and vsprintf deprecated, which NOLF 2's -Werror targets would make fatal
    add_compile_options(-Wno-error=deprecated-declarations)
    # NOLF 2's client includes "vkdefs.h" beside its own VKDefs.h, and both define every key with the same value
    add_compile_options(-Wno-error=nonportable-include-path)
    set(CMAKE_SHARED_LIBRARY_SUFFIX ".so")
    include_directories(AFTER SYSTEM "${CMAKE_SOURCE_DIR}/libs/MacCompat/include")
    find_program(LT_BREW brew)
    if(LT_BREW)
        execute_process(COMMAND ${LT_BREW} --prefix openal-soft
            OUTPUT_VARIABLE LT_OPENAL_PREFIX OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(LT_OPENAL_PREFIX AND EXISTS "${LT_OPENAL_PREFIX}/lib/pkgconfig/openal.pc")
            set(ENV{PKG_CONFIG_PATH} "${LT_OPENAL_PREFIX}/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
        endif()
    endif()
endif()

if(NOT WIN32)
  find_package(PkgConfig)
  pkg_check_modules(DXVK dxvk-d3d9)
  if(DXVK_FOUND)
    set(GL OFF)
    set(VK ON)
  else()
    set(GL ON)
    set(VK OFF)
  endif()
endif()

option(BUILD_ENGINE "Build engine" ON)
option(BUILD_NOLF2 "Build No One Lives Forever 2 game code" ON)
option(BUILD_TRON "Build Tron 2.0 game code" OFF)
option(BUILD_BLOOD2 "Build Blood II game code" OFF)
option(BUILD_FEAR "Build F.E.A.R. game code" OFF)
option(BUILD_NOLF "Build No One Lives Forever game code" OFF)
option(BUILD_SHOGO "Build Shogo game code" OFF)
option(BUILD_DIEHARD "Build Die Hard: Nakatomi Plaza game code" OFF)
option(BUILD_TOOLS "Build tools" OFF)
option(BUILD_LAUNCHER "Build the game launcher" ON)
if(WIN32)
option(ENABLE_D3D "Enable Direct3D" ON)
option(ENABLE_DIRECTX "Enable DirectX" ON)
option(ENABLE_DIRECTSHOW "Enable DirectShow" ON)
# DirectSound stays as the fallback, and is used alone when this is off or OpenAL Soft isn't at OPENAL_SDK_DIR
option(ENABLE_OPENAL "Use OpenAL as audio backend" ON)
set(OPENAL_SDK_DIR "C:/SDK/openal-soft-1.25.2-bin" CACHE PATH "Root of an OpenAL Soft binary release (ENABLE_OPENAL on Windows)")
option(ENABLE_DIRECTMUSIC "Use DirectMusic as music backend" ON)
else(WIN32)
option(ENABLE_OPENGL "Enable OpenGL 3.3" ${GL})
option(ENABLE_VULKAN "Enable Vulkan" OFF)
option(ENABLE_DXVK "Enable DXVK" ${VK})
option(ENABLE_OPENAL "Use OpenAL as audio backend" ON)
option(ENABLE_DIRECTMUSIC OFF)
endif(WIN32)
option(FINAL_BUILD "Strip the developer console, counters and diagnostics" OFF)
option(BUILD_TESTS "Build the offline checks (testDtxLT1, testModelABC, testWorldV56, testButeMerge, testCommands, testLT1Mod, testBlood2Tables)" OFF)
option(USE_INTERNAL_ZLIB "Use bundled zlib" ON)			# eventually want default to be OFF
option(USE_INTERNAL_FREETYPE "Use bundled freetype" ON)	# eventually want default to be OFF

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/OUT")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED 17)

if (ENABLE_DXVK)
	option(ENABLE_D3D "Enable Direct3D" ON)
	pkg_check_modules(DXVK dxvk-d3d9)
	add_definitions(-DUSE_DXVK)
endif()

if (ENABLE_OPENAL AND WIN32)
	# The runtime is soft_oal.dll, copied beside Lithtech.exe as OpenAL32.dll. MP3 comes from Windows' ACM
	set(OPENAL_PROBLEM)
	foreach(f include/AL/al.h include/AL/efx.h libs/Win64/OpenAL32.def bin/Win64/soft_oal.dll)
		if(NOT OPENAL_PROBLEM AND NOT EXISTS "${OPENAL_SDK_DIR}/${f}")
			set(OPENAL_PROBLEM "no ${f} at OPENAL_SDK_DIR (${OPENAL_SDK_DIR})")
		endif()
	endforeach()
	set(OPENAL_INCLUDEDIR "${OPENAL_SDK_DIR}/include/AL")
	# The linker can't delay load through the release's own OpenAL32.lib, so make one from its .def
	set(OPENAL_IMPORT_LIB "${CMAKE_BINARY_DIR}/OpenAL32.lib")
	if(NOT OPENAL_PROBLEM AND NOT EXISTS "${OPENAL_IMPORT_LIB}")
		execute_process(COMMAND "${CMAKE_AR}" /nologo /machine:x64
			"/def:${OPENAL_SDK_DIR}/libs/Win64/OpenAL32.def" /name:OpenAL32.dll "/out:${OPENAL_IMPORT_LIB}"
			RESULT_VARIABLE OPENAL_LIB_RESULT OUTPUT_QUIET)
		if(NOT OPENAL_LIB_RESULT EQUAL 0)
			set(OPENAL_PROBLEM "could not make ${OPENAL_IMPORT_LIB} from the release's OpenAL32.def")
		endif()
	endif()
	set(OPENAL_LIBRARIES "${OPENAL_IMPORT_LIB}" msacm32)
	set(OPENAL_RUNTIME_DLL "${OPENAL_SDK_DIR}/bin/Win64/soft_oal.dll")
	# What the packages take, under the names they ship as. OpenAL Soft is LGPL, so its license texts go with it
	set(OPENAL_PACKAGE_FILES)
	if(NOT OPENAL_PROBLEM)
		foreach(pair "bin/Win64/soft_oal.dll|OpenAL32.dll" "COPYING|OpenAL-Soft-COPYING.txt" "LICENSE-pffft|OpenAL-Soft-LICENSE-pffft.txt")
			string(REPLACE "|" ";" pair "${pair}")
			list(GET pair 0 src)
			list(GET pair 1 name)
			if(EXISTS "${OPENAL_SDK_DIR}/${src}")
				configure_file("${OPENAL_SDK_DIR}/${src}" "${CMAKE_BINARY_DIR}/openal_package/${name}" COPYONLY)
				list(APPEND OPENAL_PACKAGE_FILES "${CMAKE_BINARY_DIR}/openal_package/${name}")
			else()
				message(WARNING "ENABLE_OPENAL: no ${src} at OPENAL_SDK_DIR (${OPENAL_SDK_DIR}), so the packages leave ${name} out")
			endif()
		endforeach()
	endif()
	if(OPENAL_PROBLEM)
		message(WARNING "ENABLE_OPENAL: ${OPENAL_PROBLEM}. Building with DirectSound alone. "
			"Unpack openal-soft-1.25.2-bin.zip from openal-soft.org there, or set OPENAL_SDK_DIR, and configure again.")
		# For this configure only, as the cached option stays on for the next one
		set(ENABLE_OPENAL OFF)
	endif()
endif()

if (ENABLE_OPENAL AND NOT WIN32)
	pkg_check_modules(OPENAL REQUIRED openal)
	pkg_check_modules(MPG123 REQUIRED libmpg123)
	# pkg-config names the libraries bare, and Homebrew's folders are not on Apple ld's search path
	if(APPLE)
		link_directories(${OPENAL_LIBRARY_DIRS} ${MPG123_LIBRARY_DIRS})
	endif()
endif()

if(ENABLE_D3D)
    add_definitions(-D__D3D -D__D3DREND)
endif(ENABLE_D3D)


if(WIN32)
    add_definitions(-D_WINDOWS)
else(WIN32)
    add_definitions(-D_LINUX -D__LINUX)
    set(LINUX 1)
    # The string modules are generated by libs/DynRes/rc.parser.py, run through Python rather than by its #! line,
    # which a Windows checkout ends with a carriage return
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
endif(WIN32)

if(MSVC)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_DEPRECATE)
endif(MSVC)

if(DEBUG)
    add_definitions(-D_DEBUG)
elseif(FINAL_BUILD)
    add_definitions(-D_FINAL)
endif()


if(USE_INTERNAL_ZLIB)
    #set zlib vars
    add_subdirectory(libs/zlib)							# LIB_ZLib
else(USE_INTERNAL_ZLIB)
    find_package(ZLIB)
endif(USE_INTERNAL_ZLIB)

# move to Lib_UI CMakeLists.txt?
if(USE_INTERNAL_FREETYPE)
    #set freetype vars
else(USE_INTERNAL_FREETYPE)
    find_package(Freetype)
endif(USE_INTERNAL_FREETYPE)


add_subdirectory(libs/lith)								# LIB_Lith
add_subdirectory(libs/stdlith)							# LIB_StdLith
add_subdirectory(libs/ltmem)							# LIB_LTMem
add_subdirectory(libs/rezmgr)							# LIB_RezMgr
add_subdirectory(libs/RandomGen)                        # LIB_Random
add_subdirectory(libs/DECompat)                         # LIB_DECompat, the LithTech 1.0 compatibility layer

if(LINUX)
    set(JSON_BuildTests off)
    add_subdirectory(libs/DynRes)
    add_subdirectory(json)
endif(LINUX)

# Movies: Smacker through libsmacker, and Bink 1 through a FFmpeg cut down to its Bink decoder, both under LGPL 2.1.
# Both play in SmackerVideoMgr, and any other file goes to DirectShow
option(ENABLE_SMACKER "Play Smacker (.smk) movies with libsmacker" ON)
option(ENABLE_BINK_FFMPEG "Play Bink 1 (.bik) movies with a Bink-only FFmpeg" ON)
if (ENABLE_SMACKER)
	add_subdirectory(libs/libsmacker)						# LIB_Smacker
	if (ENABLE_BINK_FFMPEG)
		add_subdirectory(libs/ffmpeg)						# LIB_FFmpegBink
	endif()
endif()

# dmusic is static, as Windows ships its own dmusic.dll which a shared build would collide with
option(ENABLE_LT1_MUSIC "Play LT1 IMA music through the built-in ima.dll driver" ON)
if (ENABLE_LT1_MUSIC)
	set(DM_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
	set(DM_ENABLE_ASAN OFF CACHE BOOL "" FORCE)
	set(DM_BUILD_STATIC ON CACHE BOOL "" FORCE)
	add_subdirectory(libs/dmusic)						# dmusic, dmusic-tsf
endif()

if(BUILD_ENGINE)
    add_subdirectory(runtime/ui)						# LIB_UI
    add_subdirectory(runtime/info)						# LIB_Info
    add_subdirectory(runtime/sound)						# LIB_ILTSound
    add_subdirectory(runtime/server)					# DLL_Server
    add_subdirectory(runtime/client)					# EXE_Lithtech

	if(ENABLE_D3D)
		add_subdirectory(runtime/render_a/src/sys/d3d)	# LIB_D3DRender
	endif(ENABLE_D3D)
	 if(WIN32)
        # With OpenAL too, because the engine falls back to it
        add_subdirectory(runtime/sound/src/sys/s_dx8)	# DLL_SndDrvDX8

        if(ENABLE_DIRECTSHOW)
            add_subdirectory(libs/dshow)					# LIB_DShow
        endif(ENABLE_DIRECTSHOW)

        add_subdirectory(runtime/winbuild/ltmsg)		# DLL_LTMsg
    endif(WIN32)
endif(BUILD_ENGINE)

if(BUILD_NOLF2)
    add_subdirectory(libs/MFCStub)						# LIB_MFCStub
    add_subdirectory(libs/ButeMgr)						# LIB_ButeMgr
    add_subdirectory(libs/CryptMgr)						# LIB_CryptMgr
    add_subdirectory(libs/RegMgr)						# LIB_RegMgr
    add_subdirectory(libs/LTGUIMgr)						# LIB_LTGUIMgr
    add_subdirectory(libs/ServerDir)					# ServerDir
    add_subdirectory(libs/WONAPI)						# LIB_WONAPI
    add_subdirectory(games/NOLF2/ClientFxDLL NOLF2/ClientFxDLL)					# ClientFXDLL
    add_subdirectory(games/NOLF2/ClientRes/TO2 NOLF2/ClientRes/TO2)				# ClientRes
    add_subdirectory(games/NOLF2/ClientShellDLL/TO2 NOLF2/ClientShellDLL/TO2)			# ClientShellDLL
    add_subdirectory(games/NOLF2/ObjectDLL/TO2 NOLF2/ObjectDLL/TO2)				# ObjectDLL
    add_subdirectory(games/NOLF2/ServerRes/TO2 NOLF2/ServerRes/TO2)				# ServerRes
endif(BUILD_NOLF2)

if(BUILD_FEAR)
    if(NOT BUILD_NOLF2)
        add_subdirectory(libs/MFCStub)						# LIB_MFCStub
        add_subdirectory(libs/ButeMgr)						# LIB_ButeMgr
        add_subdirectory(libs/CryptMgr)						# LIB_CryptMgr
        add_subdirectory(libs/RegMgr)						# LIB_RegMgr
        add_subdirectory(libs/LTGUIMgr)						# LIB_LTGUIMgr
        add_subdirectory(libs/ServerDir)					# ServerDir
        add_subdirectory(libs/WONAPI)						# LIB_WONAPI
    endif(NOT BUILD_NOLF2)
    add_subdirectory(games/FEAR/ClientFxDLL FEAR/ClientFxDLL)					# ClientFXDLL
#	add_subdirectory(games/NOLF2/ClientRes/TO2 NOLF2/ClientRes/TO2)				# ClientRes
    add_subdirectory(games/FEAR/ClientShellDLL FEAR/ClientShellDLL)				# ClientShellDLL
#	add_subdirectory(games/NOLF2/ObjectDLL/TO2 NOLF2/ObjectDLL/TO2)				# ObjectDLL
#	add_subdirectory(games/NOLF2/ServerRes/TO2 NOLF2/ServerRes/TO2)				# ServerRes
endif(BUILD_FEAR)

if(BUILD_TRON)
    if(NOT BUILD_NOLF2)
        add_subdirectory(libs/MFCStub)
        add_subdirectory(libs/ButeMgr)
        add_subdirectory(libs/CryptMgr)
        add_subdirectory(libs/RegMgr)
        add_subdirectory(libs/LTGUIMgr)
        add_subdirectory(libs/ServerDir)
        add_subdirectory(libs/WONAPI)
        add_subdirectory(games/NOLF2/ClientFxDLL NOLF2/ClientFxDLL)		# ClientFXDLL
    endif(NOT BUILD_NOLF2)
    add_subdirectory(games/NOLF2/ClientRes/TRON NOLF2/ClientRes/TRON)		# ClientRes
    add_subdirectory(games/NOLF2/ClientShellDLL/TRON NOLF2/ClientShellDLL/TRON)	# ClientShellDLL
    add_subdirectory(games/NOLF2/ObjectDLL/TRON NOLF2/ObjectDLL/TRON)		# ObjectDLL
    add_subdirectory(games/NOLF2/ServerRes/TRON NOLF2/ServerRes/TRON)		# ServerRes
endif(BUILD_TRON)
# The mod layer for Shogo and Blood II
# It reads attribute files with ButeMgr, so it brings the
# libraries NOLF2 builds, each added once whatever games are on.
if(BUILD_SHOGO OR BUILD_BLOOD2)
    foreach(lt1mod_lib MFCStub ButeMgr CryptMgr)
        if(NOT TARGET LIB_${lt1mod_lib})
            add_subdirectory(libs/${lt1mod_lib})
        endif()
    endforeach()
    add_subdirectory(libs/lua)                  # LIB_Lua, a mod's Mod\ServerScript.lua
    add_subdirectory(libs/LT1Mod)               # LIB_LT1Mod
endif()
if(BUILD_SHOGO)
    # Shogo only needs game code and the engine SDK
    add_subdirectory(games/Shogo/ClientRes Shogo/ClientRes)           # CRes
    add_subdirectory(games/Shogo/ClientShellDLL Shogo/ClientShellDLL)      # CShell
    add_subdirectory(games/Shogo/ServerRes Shogo/ServerRes)           # SRes

    # ObjectDLL builds against libs/DECompat and is off by default
    option(BUILD_SHOGO_OBJECTDLL "Build Shogo's server objects" OFF)
    if(BUILD_SHOGO_OBJECTDLL)
        add_subdirectory(games/Shogo/ObjectDLL Shogo/ObjectDLL)       # Object.lto
    endif(BUILD_SHOGO_OBJECTDLL)
endif(BUILD_SHOGO)
if(BUILD_BLOOD2)
    add_subdirectory(games/Blood2/ClientRes Blood2/ClientRes)          # CRes

    # Both DLLs are mid-port and off by default, so turning Blood II on doesn't break a tree that only wants CRes
    option(BUILD_BLOOD2_OBJECTDLL "Build Blood II's server objects (doesn't build yet)" OFF)
    if(BUILD_BLOOD2_OBJECTDLL)
        add_subdirectory(games/Blood2/ObjectDLL Blood2/ObjectDLL)      # Object.lto
    endif(BUILD_BLOOD2_OBJECTDLL)

    option(BUILD_BLOOD2_CLIENTSHELL "Build Blood II's client shell (doesn't build yet)" OFF)
    if(BUILD_BLOOD2_CLIENTSHELL)
        add_subdirectory(games/Blood2/ClientShellDLL Blood2/ClientShellDLL) # CShell
    endif(BUILD_BLOOD2_CLIENTSHELL)

    # The Nightmare Levels: the same modules built again with _ADDON into their own folder
    option(BUILD_BLOOD2_ADDON "Also build Blood II: The Nightmare Levels" OFF)
    if(BUILD_BLOOD2_ADDON)
        set(BLOOD2_ADDON ON)
        add_subdirectory(games/Blood2/ClientRes Blood2NM/ClientRes)
        if(BUILD_BLOOD2_OBJECTDLL)
            add_subdirectory(games/Blood2/ObjectDLL Blood2NM/ObjectDLL)
        endif()
        if(BUILD_BLOOD2_CLIENTSHELL)
            add_subdirectory(games/Blood2/ClientShellDLL Blood2NM/ClientShellDLL)
        endif()
        unset(BLOOD2_ADDON)
    endif(BUILD_BLOOD2_ADDON)
endif(BUILD_BLOOD2)

# The LithTech 2.x compatibility layer, added once by whichever LT2 game needs it
if(BUILD_MM9)
    if(NOT TARGET LIB_LT2Compat)
        add_subdirectory(libs/LT2Compat)        # LIB_LT2Compat, LIB_LT2CompatClient
        add_subdirectory(tests/LT2CustomDraw)   # testLT2CustomDraw: ILTCustomDraw over ILTDrawPrim
    endif()
endif(BUILD_MM9)

if(BUILD_NOLF)
    # No One Lives Forever (LithTech 2.2), through LT2Compat and its support libraries
    foreach(nolf_lib MFCStub ButeMgr CryptMgr RegMgr LTGUIMgr)
        if(NOT TARGET LIB_${nolf_lib})
            add_subdirectory(libs/${nolf_lib})
        endif()
    endforeach()
    if(NOT TARGET LIB_LT2Compat)
        add_subdirectory(libs/LT2Compat)        # LIB_LT2Compat, LIB_LT2CompatClient
    endif()
    if(NOT TARGET LIB_GameSpyStub)
        add_subdirectory(libs/GameSpyStub)      # LIB_GameSpyStub
    endif()
    add_subdirectory(games/NOLF/ClientRes NOLF/ClientRes)            # CRes
    add_subdirectory(games/NOLF/ServerRes NOLF/ServerRes)            # SRes
    option(BUILD_NOLF_OBJECTDLL "Build NOLF's server objects" ON)
    if(BUILD_NOLF_OBJECTDLL)
        add_subdirectory(games/NOLF/ObjectDLL NOLF/ObjectDLL)        # Object.lto
    endif(BUILD_NOLF_OBJECTDLL)
    option(BUILD_NOLF_CLIENTSHELL "Build NOLF's client shell" ON)
    if(BUILD_NOLF_CLIENTSHELL)
        add_subdirectory(games/NOLF/ClientShellDLL NOLF/ClientShellDLL)   # CShell
    endif(BUILD_NOLF_CLIENTSHELL)
endif(BUILD_NOLF)

if(BUILD_DIEHARD)
    # Die Hard: Nakatomi Plaza (LithTech 2.5). Its game code is NOLF's, reworked, so it builds through LT2Compat
    # and NOLF's support libraries, each added here unless another game already has
    foreach(dh_lib MFCStub CryptMgr RegMgr)
        if(NOT TARGET LIB_${dh_lib})
            add_subdirectory(libs/${dh_lib})
        endif()
    endforeach()
    if(NOT TARGET LIB_LT2Compat)
        add_subdirectory(libs/LT2Compat)        # LIB_LT2Compat, LIB_LT2CompatClient
    endif()
    add_subdirectory(games/DieHard/ClientRes DieHard/ClientRes)         # CRes
    add_subdirectory(games/DieHard/ServerRes DieHard/ServerRes)         # SRes
    option(BUILD_DIEHARD_OBJECTDLL "Build Die Hard's object module" ON)
    if(BUILD_DIEHARD_OBJECTDLL)
        add_subdirectory(games/DieHard/ObjectDLL DieHard/ObjectDLL)     # Object.lto
    endif(BUILD_DIEHARD_OBJECTDLL)
    option(BUILD_DIEHARD_CLIENTSHELL "Build Die Hard's client shell" ON)
    if(BUILD_DIEHARD_CLIENTSHELL)
        add_subdirectory(games/DieHard/ClientShellDLL DieHard/ClientShellDLL) # CShell
    endif(BUILD_DIEHARD_CLIENTSHELL)
endif(BUILD_DIEHARD)

# Each game's modules go in a folder of their own under OUT's Games folder, where LTCallisto finds them
if(WIN32)
    function(lt_game_output subdir)
        foreach(target ${ARGN})
            if(TARGET ${target})
                set_target_properties(${target} PROPERTIES
                    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/OUT/$<CONFIG>/Games/${subdir}")
            endif()
        endforeach()
    endfunction()
else()
    # The .so modules stay in their build dirs and are copied into OUT/Games/<subdir>,
    # where the engine opens them from its working directory. One target per folder,
    # since add_custom_command(TARGET) can't name a target from another directory.
    # A game with default configs gets those too, as the packages do: without one every setting reads 0,
    # so there's no sound and nothing is bound. One already there is the player's and is kept
    function(lt_game_output subdir)
        set(cfgs "")
        if(subdir STREQUAL "Shogo")
            set(cfgs games/Shogo/Config/autoexec.cfg games/Shogo/Config/defkeybd.cfg)
        elseif(subdir STREQUAL "Blood2" OR subdir STREQUAL "Blood2/Nightmares")
            set(cfgs games/Blood2/Config/autoexec.cfg)
        endif()
        set(dest "${CMAKE_BINARY_DIR}/OUT/Games/${subdir}")
        set(cmds "")
        set(deps "")
        foreach(target ${ARGN})
            if(TARGET ${target})
                list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E copy_if_different
                                 $<TARGET_FILE:${target}> "${dest}/")
                list(APPEND deps ${target})
            endif()
        endforeach()
        foreach(cfg ${cfgs})
            get_filename_component(leaf ${cfg} NAME)
            list(APPEND cmds COMMAND sh -c "[ -e \"$1\" ] || cp \"$0\" \"$1\""
                             "${CMAKE_SOURCE_DIR}/${cfg}" "${dest}/${leaf}")
        endforeach()
        if(deps)
            string(REPLACE "/" "_" name "lt_stage_${subdir}")
            add_custom_target(${name} ALL
                COMMAND ${CMAKE_COMMAND} -E make_directory "${dest}"
                ${cmds}
                COMMENT "Copying game modules into OUT/Games/${subdir}"
                VERBATIM)
            add_dependencies(${name} ${deps})
        endif()
    endfunction()
endif(WIN32)

# On Linux NOLF2's client shell links libServerDir.so and finds it beside itself ($ORIGIN).
# Windows keeps ServerDir.dll beside the engine, where NOLF2 finds it today
set(nolf2_linux_modules "")
if(NOT WIN32)
    set(nolf2_linux_modules ServerDir)
endif()
lt_game_output(NOLF2      NOLF2_ClientShellDLL NOLF2_ClientRes NOLF2_ServerRes NOLF2_ObjectDLL ${nolf2_linux_modules})
lt_game_output(NOLF2/Game NOLF2_ClientFXDLL)

lt_game_output(Shogo      SHOGO_ClientShellDLL SHOGO_ClientRes SHOGO_ObjectDLL SHOGO_ServerRes)

lt_game_output(Blood2     BLOOD2_ClientShellDLL BLOOD2_ClientRes BLOOD2_ObjectDLL)
lt_game_output(Blood2/Nightmares BLOOD2NM_ClientShellDLL BLOOD2NM_ClientRes BLOOD2NM_ObjectDLL)

lt_game_output(NOLF       NOLF_ClientShellDLL NOLF_ClientRes NOLF_ObjectDLL NOLF_ServerRes)

lt_game_output(DieHard    DIEHARD_ClientShellMatched DIEHARD_ClientRes DIEHARD_ServerRes DIEHARD_ObjectDLL)

if(BUILD_TOOLS)
    add_subdirectory(tools/DtxView)			# TOOLS_DtxView
    add_subdirectory(tools/LithRez)			# TOOLS_LithRez
endif(BUILD_TOOLS)

if(BUILD_LAUNCHER)
    add_subdirectory(tools/launcher)		# LTCallisto
endif(BUILD_LAUNCHER)

if(NOT WIN32)
add_subdirectory(tests/RegMgr)
add_subdirectory(tests/CShell)
add_subdirectory(tests/DynRes)
add_subdirectory(tests/DynResDLL)
add_subdirectory(tests/rndgen)
endif(NOT WIN32)

if(BUILD_TESTS)
    add_subdirectory(tests/DtxLT1)
    add_subdirectory(tests/ModelABC)
    add_subdirectory(tests/WorldV56)
    if(TARGET LIB_ButeMgr)
        add_subdirectory(tests/ButeMerge)       # testButeMerge: a mod's bute overlay
    endif()
    if(TARGET LIB_LT1Mod)
        add_subdirectory(tests/Commands)        # testCommands: LT1Mod's port of NOLF1's CommandMgr
        add_subdirectory(tests/LT1Mod)          # testLT1Mod: the mod layer's self-test
        if(BUILD_BLOOD2)
            add_subdirectory(tests/Blood2Tables)    # testBlood2Tables: Blood II's mod tables
        endif()
    endif()
endif(BUILD_TESTS)

# testOpenALDriver: the OpenAL driver's own output against the DirectSound driver's laws, with no sound card needed
if(BUILD_TESTS AND ENABLE_OPENAL)
    add_subdirectory(tests/OpenALDriver)
endif()

# testLT2ModelLightVS: LT2's model-light shaders on a real device
if(BUILD_TESTS AND (ENABLE_DXVK OR WIN32))
    add_subdirectory(tests/LT2ModelLightVS)
endif()

# Each game in a folder of its own under OUT/<config>_Builds
if(WIN32)
    find_package(SDL2 QUIET)

    # lt_game_package(<folder>
    #     TARGETS <targets>              Copied into the folder
    #     SUBFOLDER <name>               A folder inside it (NOLF2's Game, Blood II's Nightmares)
    #     SUBFOLDER_TARGETS <targets>    Copied into that folder, which is only made when one of them is built
    #     SUBFOLDER_FILES <files>        Copied into that folder like FILES, when it's made
    #     FILES <files>                  Copied when changed, so a rebuild resets autoexec.cfg to its default
    #     DIRS <names>                   Made in the folder
    #     LAUNCHER <name>                The launcher built into the folder as <name>.exe
    #     SERVER_NAME <name>)            ltserver copied as <name>.exe
    function(lt_game_package game)
        cmake_parse_arguments(PKG "" "SUBFOLDER;LAUNCHER;SERVER_NAME" "TARGETS;SUBFOLDER_TARGETS;SUBFOLDER_FILES;FILES;DIRS" ${ARGN})

        set(dir "${CMAKE_BINARY_DIR}/OUT/$<CONFIG>_Builds/${game}")
        set(cmds COMMAND ${CMAKE_COMMAND} -E make_directory "${dir}")
        set(deps)

        foreach(t EXE_Lithtech DLL_Server DLL_SndDrvDX8 DLL_LTMsg ServerDir ${PKG_TARGETS})
            if(TARGET ${t})
                list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${t}>" "${dir}")
                list(APPEND deps ${t})
            endif()
        endforeach()

        if(TARGET SDL2::SDL2)
            list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:SDL2::SDL2>" "${dir}")
        endif()
        foreach(f ${OPENAL_PACKAGE_FILES})
            list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E copy_if_different "${f}" "${dir}")
        endforeach()

        set(subcmds)
        foreach(t ${PKG_SUBFOLDER_TARGETS})
            if(TARGET ${t})
                list(APPEND subcmds COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${t}>" "${dir}/${PKG_SUBFOLDER}")
                list(APPEND deps ${t})
            endif()
        endforeach()
        if(subcmds)
            foreach(f ${PKG_SUBFOLDER_FILES})
                list(APPEND subcmds COMMAND ${CMAKE_COMMAND} -E copy_if_different "${f}" "${dir}/${PKG_SUBFOLDER}")
            endforeach()
            list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E make_directory "${dir}/${PKG_SUBFOLDER}" ${subcmds})
        endif()

        foreach(f ${PKG_FILES})
            list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E copy_if_different "${f}" "${dir}")
        endforeach()

        foreach(d ${PKG_DIRS})
            list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E make_directory "${dir}/${d}")
        endforeach()

        if(PKG_LAUNCHER AND COMMAND lt_add_launcher)
            string(TOUPPER ${game} prefix)
            lt_add_launcher(${prefix}_Launcher ${PKG_LAUNCHER} "${dir}")
        endif()

        if(PKG_SERVER_NAME AND TARGET ltserver)
            list(APPEND cmds COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:ltserver>"
                "${dir}/${PKG_SERVER_NAME}$<TARGET_FILE_SUFFIX:ltserver>")
            list(APPEND deps ltserver)
        endif()

        add_custom_target(${game}_Package ALL ${cmds} VERBATIM)
        if(deps)
            add_dependencies(${game}_Package ${deps})
        endif()
    endfunction()

    if(BUILD_SHOGO)
        lt_game_package(Shogo
            TARGETS SHOGO_ClientShellDLL SHOGO_ClientRes SHOGO_ObjectDLL SHOGO_ServerRes
            FILES ${CMAKE_SOURCE_DIR}/games/Shogo/Config/autoexec.cfg ${CMAKE_SOURCE_DIR}/games/Shogo/Config/defkeybd.cfg
            DIRS Custom
            LAUNCHER Shogo
            SERVER_NAME ShogoServer)
    endif()

    if(BUILD_BLOOD2)
        lt_game_package(Blood2
            TARGETS BLOOD2_ClientShellDLL BLOOD2_ClientRes BLOOD2_ObjectDLL
            SUBFOLDER Nightmares
            SUBFOLDER_TARGETS BLOOD2NM_ClientShellDLL BLOOD2NM_ClientRes BLOOD2NM_ObjectDLL
            SUBFOLDER_FILES ${CMAKE_SOURCE_DIR}/games/Blood2/Config/autoexec.cfg
            FILES ${CMAKE_SOURCE_DIR}/games/Blood2/Config/autoexec.cfg
            DIRS Custom
            LAUNCHER Blood2)
    endif()

    if(BUILD_NOLF2)
        lt_game_package(NOLF2
            TARGETS NOLF2_ClientShellDLL NOLF2_ClientRes NOLF2_ServerRes NOLF2_ObjectDLL
            SUBFOLDER Game
            SUBFOLDER_TARGETS NOLF2_ClientFXDLL
            LAUNCHER NOLF2)
    endif()

    # A fresh LTCallisto-win64_v<year>.<month><day>.<time>.zip in OUT on every build, of OUT/<config>'s
    # engine, launcher and game modules (tools/launcher/package_zip.cmake).
    # The stamp is the build's own, shown in the launcher's footer too (tools/launcher/stamp.cmake)
    if(TARGET LTCallisto)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(zip_arch win64)
        else()
            set(zip_arch win32)
        endif()

        set(zip_top "$<TARGET_FILE:LTCallisto>")
        set(zip_deps LTCallisto)
        foreach(t EXE_Lithtech DLL_Server DLL_SndDrvDX8 DLL_LTMsg ServerDir ltserver)
            if(TARGET ${t})
                string(APPEND zip_top "|$<TARGET_FILE:${t}>")
                list(APPEND zip_deps ${t})
            endif()
        endforeach()
        if(TARGET SDL2::SDL2)
            string(APPEND zip_top "|$<TARGET_FILE:SDL2::SDL2>")
        endif()
        foreach(f ${OPENAL_PACKAGE_FILES})
            string(APPEND zip_top "|${f}")
        endforeach()

        # Built first, so the zip holds this build's modules
        foreach(t SHOGO_ClientShellDLL SHOGO_ClientRes SHOGO_ObjectDLL SHOGO_ServerRes
                  BLOOD2_ClientShellDLL BLOOD2_ClientRes BLOOD2_ObjectDLL
                  BLOOD2NM_ClientShellDLL BLOOD2NM_ClientRes BLOOD2NM_ObjectDLL
                  NOLF2_ClientShellDLL NOLF2_ClientRes NOLF2_ServerRes NOLF2_ObjectDLL NOLF2_ClientFXDLL
                  DIEHARD_ClientShellMatched DIEHARD_ClientRes DIEHARD_ServerRes DIEHARD_ObjectDLL)
            if(TARGET ${t})
                list(APPEND zip_deps ${t})
            endif()
        endforeach()

        # The same default configs the per-game packages get
        set(zip_cfgs "")
        foreach(f autoexec.cfg defkeybd.cfg)
            string(APPEND zip_cfgs "${CMAKE_SOURCE_DIR}/games/Shogo/Config/${f}*Games/Shogo|")
        endforeach()
        string(APPEND zip_cfgs "${CMAKE_SOURCE_DIR}/games/Blood2/Config/autoexec.cfg*Games/Blood2|"
                               "${CMAKE_SOURCE_DIR}/games/Blood2/Config/autoexec.cfg*Games/Blood2/Nightmares")

        add_custom_target(LTCallisto_Zip ALL
            COMMAND ${CMAKE_COMMAND}
                "-DOUT_DIR=${CMAKE_BINARY_DIR}/OUT/$<CONFIG>"
                "-DZIP_DIR=${CMAKE_BINARY_DIR}/OUT"
                "-DARCH=${zip_arch}"
                "-DTOP_FILES=${zip_top}"
                "-DCONFIG_FILES=${zip_cfgs}"
                "-DEMPTY_DIRS=Games/Shogo/Custom|Games/Blood2/Custom"
                "-DSTAMP_FILE=${LT_LAUNCHER_STAMP_TXT}"
                -P "${CMAKE_SOURCE_DIR}/tools/launcher/package_zip.cmake"
            VERBATIM)
        add_dependencies(LTCallisto_Zip ${zip_deps})
    endif()
else()
    # A fresh LTCallisto-linux64_v<year>.<month><day>.<time>.tar.gz beside OUT on every build, 
    # of OUT's engine, launcher and game modules, with the DXVK library the engine looks for beside itself.
    # SDL2, OpenAL, mpg123 and a Vulkan driver come from the player's system.
    # macOS makes its disk image instead, with LTCallisto_DMG.
    if(TARGET LTCallisto AND NOT APPLE)
        set(tar_top "$<TARGET_FILE:LTCallisto>")
        set(tar_deps LTCallisto)
        if(TARGET EXE_Lithtech)
            string(APPEND tar_top "|$<TARGET_FILE:EXE_Lithtech>")
            list(APPEND tar_deps EXE_Lithtech)
            if(ENABLE_DXVK)
                string(APPEND tar_top "|$<TARGET_FILE_DIR:EXE_Lithtech>/libdxvk_d3d9.so.0")
            endif()
        endif()

        # The staging targets that copy each game's modules into OUT/Games run first
        foreach(t lt_stage_NOLF2 lt_stage_NOLF2_Game lt_stage_Shogo lt_stage_Blood2 lt_stage_Blood2_Nightmares lt_stage_DieHard)
            if(TARGET ${t})
                list(APPEND tar_deps ${t})
            endif()
        endforeach()

        # The same default configs as the Windows zip
        set(tar_cfgs "")
        foreach(f autoexec.cfg defkeybd.cfg)
            string(APPEND tar_cfgs "${CMAKE_SOURCE_DIR}/games/Shogo/Config/${f}*Games/Shogo|")
        endforeach()
        string(APPEND tar_cfgs "${CMAKE_SOURCE_DIR}/games/Blood2/Config/autoexec.cfg*Games/Blood2|"
                               "${CMAKE_SOURCE_DIR}/games/Blood2/Config/autoexec.cfg*Games/Blood2/Nightmares")

        add_custom_target(LTCallisto_Package ALL
            COMMAND ${CMAKE_COMMAND}
                "-DOUT_DIR=${CMAKE_BINARY_DIR}/OUT"
                "-DZIP_DIR=${CMAKE_BINARY_DIR}"
                "-DARCH=linux64"
                "-DARCHIVE=tar.gz"
                "-DTOP_FILES=${tar_top}"
                "-DCONFIG_FILES=${tar_cfgs}"
                "-DEMPTY_DIRS=Games/Shogo/Custom|Games/Blood2/Custom"
                "-DSTAMP_FILE=${LT_LAUNCHER_STAMP_TXT}"
                -P "${CMAKE_SOURCE_DIR}/tools/launcher/package_zip.cmake"
            VERBATIM)
        add_dependencies(LTCallisto_Package ${tar_deps})
    endif()
endif(WIN32)

# macOS: a self-contained LTCallisto.app and LTCallisto-macos-arm64_v<stamp>.dmg and .zip in OUT, made by tools/launcher/bundle_mac.sh.
# Built only on request: cmake --build . --target LTCallisto_DMG. The app is signed ad hoc, not notarized.
if(APPLE AND TARGET LTCallisto AND TARGET EXE_Lithtech)
    set(dmg_deps LTCallisto EXE_Lithtech)
    foreach(t lt_stage_Shogo lt_stage_Blood2 lt_stage_Blood2_Nightmares lt_stage_DieHard lt_stage_NOLF2 lt_stage_NOLF2_Game)
        if(TARGET ${t})
            list(APPEND dmg_deps ${t})
        endif()
    endforeach()
    add_custom_target(LTCallisto_DMG
        COMMAND bash "${CMAKE_SOURCE_DIR}/tools/launcher/bundle_mac.sh"
            "${CMAKE_BINARY_DIR}/OUT" "${CMAKE_SOURCE_DIR}" "${LT_LAUNCHER_STAMP_TXT}"
            # The games LTCallisto_Package ships
            Shogo Blood2 Blood2/Nightmares DieHard NOLF2
        COMMENT "Making LTCallisto.app and its .dmg"
        VERBATIM)
    add_dependencies(LTCallisto_DMG ${dmg_deps})
endif()

# macOS: the GNU ld options the targets pass, rewritten once for every target, because Apple's ld refuses
# --no-undefined, --whole-archive and --exclude-libs and reads $ORIGIN literally.
#   -Wl,--no-undefined, -Wl,--allow-shlib-undefined   dropped, because they are ld64's default behavior
#   -Wl,--whole-archive X -Wl,--no-whole-archive      -Wl,-force_load,X
#   -Wl,--exclude-libs,...                            dropped, because a dylib exports only what it defines
#   $ORIGIN in an RPATH                               @loader_path
function(lt_apple_translate_link_options dir)
    get_property(targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(t IN LISTS targets)
        get_target_property(type ${t} TYPE)
        if(type STREQUAL "INTERFACE_LIBRARY")
            continue()
        endif()
        get_target_property(opts ${t} LINK_OPTIONS)
        if(opts)
            set(out "")
            set(whole FALSE)
            foreach(o IN LISTS opts)
                if(o STREQUAL "-Wl,--no-undefined" OR o STREQUAL "-Wl,--allow-shlib-undefined"
                   OR o MATCHES "^-Wl,--exclude-libs")
                    continue()
                elseif(o STREQUAL "-Wl,--whole-archive")
                    set(whole TRUE)
                elseif(o STREQUAL "-Wl,--no-whole-archive")
                    set(whole FALSE)
                elseif(whole)
                    list(APPEND out "-Wl,-force_load,${o}")
                else()
                    list(APPEND out "${o}")
                endif()
            endforeach()
            set_property(TARGET ${t} PROPERTY LINK_OPTIONS "${out}")
        endif()
        # The same options inside target_link_libraries.
        # A whole archive library stays a dependency and is force loaded by its file.
        get_target_property(libs ${t} LINK_LIBRARIES)
        if(libs)
            set(out "")
            set(whole FALSE)
            foreach(l IN LISTS libs)
                if(l STREQUAL "-Wl,--no-undefined" OR l STREQUAL "-Wl,--allow-shlib-undefined")
                    continue()
                elseif(l STREQUAL "-Wl,--whole-archive")
                    set(whole TRUE)
                elseif(l STREQUAL "-Wl,--no-whole-archive")
                    set(whole FALSE)
                else()
                    if(whole AND TARGET ${l})
                        set_property(TARGET ${t} APPEND PROPERTY LINK_OPTIONS "-Wl,-force_load,$<TARGET_FILE:${l}>")
                    endif()
                    list(APPEND out "${l}")
                endif()
            endforeach()
            set_property(TARGET ${t} PROPERTY LINK_LIBRARIES "${out}")
        endif()
        foreach(prop INSTALL_RPATH BUILD_RPATH)
            get_target_property(rp ${t} ${prop})
            if(rp)
                string(REPLACE "$ORIGIN" "@loader_path" rp "${rp}")
                set_property(TARGET ${t} PROPERTY ${prop} "${rp}")
            endif()
        endforeach()
    endforeach()
    get_property(subdirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(d IN LISTS subdirs)
        lt_apple_translate_link_options("${d}")
    endforeach()
endfunction()
if(APPLE)
    lt_apple_translate_link_options("${CMAKE_SOURCE_DIR}")
    # The Nightmare Levels build Blood II's source folders a second time, which the walk above never reaches.
    # They are named here by their build folders instead.
    foreach(sub ClientRes ObjectDLL ClientShellDLL)
        if(TARGET BLOOD2NM_${sub})
            lt_apple_translate_link_options("${CMAKE_BINARY_DIR}/Blood2NM/${sub}")
        endif()
    endforeach()
endif()
