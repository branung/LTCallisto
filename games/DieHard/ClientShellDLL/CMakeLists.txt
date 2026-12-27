project(DIEHARD_ClientShellDLL)

# -Woverloaded-virtual=1 is GCC 13's spelling, and GCC 12 and older know only the plain flag
if(NOT MSVC)
	include(CheckCXXCompilerFlag)
	check_cxx_compiler_flag(-Woverloaded-virtual=1 DH_HAVE_WOVERLOADED_1)
	if(DH_HAVE_WOVERLOADED_1)
		set(DH_WOVERLOADED -Woverloaded-virtual=1)
	else()
		set(DH_WOVERLOADED -Woverloaded-virtual)
	endif()
endif()

find_package(SDL2 REQUIRED)

# Die Hard's client shell. The game units in game/ and the effects in clientfx/ build as static libraries,
# with ../port/dh_port_client.h force included, and src/dh_clientglue.cpp is the shell Jupiter sees.
option(BUILD_DIEHARD_CLIENTMATCHED "Build Die Hard's client shell from its game code" ON)
if(BUILD_DIEHARD_CLIENTMATCHED)
	set(DH_GAME ${CMAKE_CURRENT_SOURCE_DIR}/game)
	set(DH_CLIENTFX ${CMAKE_CURRENT_SOURCE_DIR}/clientfx)
	include(${CMAKE_CURRENT_SOURCE_DIR}/matched_units.cmake)
	set(DIEHARD_CLIENT_MATCHED_SOURCES)
	foreach(u ${DIEHARD_CLIENT_MATCHED_UNITS})
		list(APPEND DIEHARD_CLIENT_MATCHED_SOURCES ${DH_GAME}/${u}.cpp)
	endforeach()
	add_library(DIEHARD_ClientMatched STATIC ${DIEHARD_CLIENT_MATCHED_SOURCES})
	set(DH_CLIENT_PREFIX ${CMAKE_CURRENT_SOURCE_DIR}/../port/dh_port_client.h)
	if(MSVC)
		# /we4715 is GCC's -Werror=return-type below
		target_compile_options(DIEHARD_ClientMatched PRIVATE "/FI${DH_CLIENT_PREFIX}" /Zc:strictStrings- /Zc:forScope- /we4005 /we4715)
	else()
		# -Woverloaded-virtual catches a signature that drifted from Jupiter's and stopped overriding.
		# -Werror=return-type catches 2002 code that falls off the end of a function returning a value.
		target_compile_options(DIEHARD_ClientMatched PRIVATE -include ${DH_CLIENT_PREFIX} -fPIC -fpermissive
			-Werror=conditionally-supported ${DH_WOVERLOADED} -Werror=return-type)
	endif()
	if(NOT MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		target_compile_options(DIEHARD_ClientMatched PRIVATE -Wno-address-of-temporary)
	endif()
	# DH_PORT_CLIENTFX gives the shell's effect manager the effects' own basefx.h, because they are linked in
	target_compile_definitions(DIEHARD_ClientMatched PRIVATE _CLIENTBUILD _REZFILE DH_PORT_CLIENTFX)
	# port/client/linux and port/linux are for GCC only.
	# Their windows.h, io.h and mbstring.h would hide the SDK's, and their case shims include themselves on Windows.
	if(MSVC)
		set(DH_CLIENT_PLATFORM_INCLUDES)
	else()
		set(DH_CLIENT_PLATFORM_INCLUDES
			${CMAKE_CURRENT_SOURCE_DIR}/../port/client/linux
			${CMAKE_CURRENT_SOURCE_DIR}/../port/linux)
	endif()
	set(DH_CLIENT_INCLUDES
		${DH_GAME}/dh
		${CMAKE_CURRENT_SOURCE_DIR}/../port/client
		${DH_CLIENT_PLATFORM_INCLUDES}
		${CMAKE_CURRENT_SOURCE_DIR}/../port
		${CMAKE_CURRENT_SOURCE_DIR}/../Shared
		${CMAKE_CURRENT_SOURCE_DIR}/../../../sdk/inc
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/MFCStub
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/stdlith
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/ButeMgr
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/CryptMgr
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/lith
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/RegMgr
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/LT2Compat
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/LT2Compat/lt2
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/LT2Compat/lithshared/ltguimgr
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/LT2Compat/lithshared/gamespy/gamespyclientmgr
		${CMAKE_CURRENT_SOURCE_DIR}/../../NOLF/Shared
		${CMAKE_CURRENT_SOURCE_DIR}/../../NOLF/ClientShellDLL
		${CMAKE_CURRENT_SOURCE_DIR}/../../NOLF/ClientRes
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/ServerDir
		${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/DynRes
		${SDL2_INCLUDE_DIRS})
	target_include_directories(DIEHARD_ClientMatched BEFORE PRIVATE ${DH_CLIENT_INCLUDES})
	target_link_libraries(DIEHARD_ClientMatched LIB_LT2CompatClient)

	# The effect module, linked into the shell so both share one basefx.h, which the module's 32 bit export
	# boundary cannot carry on x64. Its own library, so FxED's LinkList.h and FastList.h come before NOLF's.
	set(DIEHARD_CLIENTFX_UNITS clientfx basefx bouncychunkfx spritefx spritesystemfx polytrailfx)
	set(DIEHARD_CLIENTFX_SOURCES)
	foreach(u ${DIEHARD_CLIENTFX_UNITS})
		list(APPEND DIEHARD_CLIENTFX_SOURCES ${DH_CLIENTFX}/${u}.cpp)
	endforeach()
	# Its own rand() stream, as its own DLL had
	list(APPEND DIEHARD_CLIENTFX_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../port/dh_clientfx_rand.cpp)
	add_library(DIEHARD_ClientFX STATIC ${DIEHARD_CLIENTFX_SOURCES})
	if(MSVC)
		target_compile_options(DIEHARD_ClientFX PRIVATE "/FI${DH_CLIENT_PREFIX}" "/FI${CMAKE_CURRENT_SOURCE_DIR}/../port/dh_clientfx_rand.h" /Zc:strictStrings- /Zc:forScope- /we4005 /we4715)
	else()
		# SHELL: keeps each -include with its file, because CMake drops a repeated option
		target_compile_options(DIEHARD_ClientFX PRIVATE "SHELL:-include ${DH_CLIENT_PREFIX}"
			"SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/../port/dh_clientfx_rand.h" -fPIC -fpermissive
			-Werror=conditionally-supported ${DH_WOVERLOADED} -Werror=return-type)
	endif()
	target_compile_definitions(DIEHARD_ClientFX PRIVATE _CLIENTBUILD _REZFILE DH_PORT_CLIENTFX)
	target_include_directories(DIEHARD_ClientFX BEFORE PRIVATE
		${DH_CLIENTFX} ${DH_CLIENTFX}/include ${DH_CLIENT_INCLUDES})
	target_link_libraries(DIEHARD_ClientFX LIB_LT2CompatClient)

	set(DH_CLIENT_PORT_SOURCES
		src/dh_clientglue.cpp
		src/dh_client_drawprim.cpp
		src/port_fxbutemgr.cpp
		src/port_winutil.cpp
		src/port_hudscale.cpp)
	add_library(DIEHARD_ClientShellMatched SHARED
		${DH_CLIENT_PORT_SOURCES}
		../../../sdk/inc/ltmodule.cpp
		../../../sdk/inc/ltquatbase.cpp)
	target_compile_definitions(DIEHARD_ClientShellMatched PRIVATE _CLIENTBUILD _REZFILE)
	target_include_directories(DIEHARD_ClientShellMatched BEFORE PRIVATE ${DH_CLIENT_INCLUDES})
	if(MSVC)
		set_source_files_properties(${DH_CLIENT_PORT_SOURCES} PROPERTIES
			COMPILE_OPTIONS "/FI${DH_CLIENT_PREFIX};/Zc:strictStrings-;/Zc:forScope-;/we4005;/we4715")
		set(DH_CLIENT_SYSLIBS)
	else()
		set_source_files_properties(${DH_CLIENT_PORT_SOURCES} PROPERTIES
			COMPILE_OPTIONS "-include;${DH_CLIENT_PREFIX};-fpermissive")
		target_compile_options(DIEHARD_ClientShellMatched PRIVATE -fPIC)
		set(DH_CLIENT_SYSLIBS dl pthread)
	endif()
	target_link_libraries(DIEHARD_ClientShellMatched
		DIEHARD_ClientMatched
		DIEHARD_ClientFX
		LIB_LT2CompatClient
		# Not LIB_ButeMgr, because Die Hard's CButeMgr is its own class under the same name
		LIB_MFCStub
		LIB_CryptMgr
		LIB_RegMgr
		LIB_LTMem
		${SDL2_LIBRARIES} ${DH_CLIENT_SYSLIBS})
	if(MSVC)
		target_link_options(DIEHARD_ClientShellMatched PRIVATE /WHOLEARCHIVE:DIEHARD_ClientMatched)
	elseif(APPLE)
		target_link_options(DIEHARD_ClientShellMatched PRIVATE
			-Wl,-force_load,$<TARGET_FILE:DIEHARD_ClientMatched>)
	else()
		target_link_options(DIEHARD_ClientShellMatched PRIVATE
			-Wl,--whole-archive $<TARGET_FILE:DIEHARD_ClientMatched> -Wl,--no-whole-archive
			-Wl,--no-undefined)
	endif()
	set_target_properties(DIEHARD_ClientShellMatched PROPERTIES OUTPUT_NAME CShell)
endif(BUILD_DIEHARD_CLIENTMATCHED)
