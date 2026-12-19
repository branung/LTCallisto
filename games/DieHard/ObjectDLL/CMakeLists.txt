project(DIEHARD_ObjectDLL)

# Die Hard: Nakatomi Plaza's object module. The game units in game/ build as a static library,
# linked whole so each class registers, with ../port/dh_port.h force included.

find_package(SDL2 REQUIRED)

set(DH_GAME ${CMAKE_CURRENT_SOURCE_DIR}/game)
include(${CMAKE_CURRENT_SOURCE_DIR}/matched_units.cmake)
set(DIEHARD_OBJECT_MATCHED_SOURCES)
foreach(u ${DIEHARD_OBJECT_MATCHED_UNITS})
	list(APPEND DIEHARD_OBJECT_MATCHED_SOURCES ${DH_GAME}/${u}.cpp)
endforeach()

add_library(DIEHARD_ObjectMatched STATIC ${DIEHARD_OBJECT_MATCHED_SOURCES})
if(NOT MSVC)
	# Die Hard never constructs a CCommandMgr, so every call runs with this == NULL and each command tests for it.
	# Keep GCC from deleting those tests on the grounds that this is never null.
	set_source_files_properties(${DH_GAME}/dh/CommandMgr.cpp PROPERTIES
		COMPILE_OPTIONS -fno-delete-null-pointer-checks)
endif()

set(DH_PREFIX ${CMAKE_CURRENT_SOURCE_DIR}/../port/dh_port.h)
if(MSVC)
	# /Zc:strictStrings- and /Zc:forScope- accept 2002 code's string literals and loop scope.
	# /we4005 makes a macro redefinition an error, because one can move a shared struct's members.
	target_compile_options(DIEHARD_ObjectMatched PRIVATE "/FI${DH_PREFIX}" /Zc:strictStrings- /Zc:forScope- /we4005)
else()
	target_compile_options(DIEHARD_ObjectMatched PRIVATE -include ${DH_PREFIX} -fPIC -fpermissive
		-Werror=conditionally-supported)
	# Stand-ins for the Win32 headers the units include
	target_include_directories(DIEHARD_ObjectMatched BEFORE PRIVATE ../port/linux)
endif()
if(NOT MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	# Clang has no -fpermissive, and the one acceptance the units need is the address of a temporary
	target_compile_options(DIEHARD_ObjectMatched PRIVATE -Wno-address-of-temporary)
endif()

target_include_directories(DIEHARD_ObjectMatched PRIVATE
	# The stdafx.h in ../port first, so a Die Hard copy of a NOLF unit finds it before NOLF's
	../port
	# Die Hard's copies of NOLF's headers win over NOLF's
	${DH_GAME}/dh
	${DH_GAME}
	../Shared
	../../../sdk/inc
	../../../libs/MFCStub
	../../../libs/stdlith
	../../../libs/lith
	../../../libs/CryptMgr
	../../../libs/RegMgr
	# LT2Compat after sdk/inc, so a name Jupiter has is Jupiter's
	../../../libs/LT2Compat
	../../../libs/LT2Compat/lt2
	# NOLF's headers that Die Hard did not change
	../../NOLF/Shared
	../../NOLF/ObjectDLL
	../../NOLF/gamespy_stub
	${SDL2_INCLUDE_DIRS})
target_link_libraries(DIEHARD_ObjectMatched LIB_LT2Compat)

# The module: every game unit, the port's own sources, and Jupiter's SDK sources
set(DH_PORT_SOURCES
	src/dh_shellhost.cpp
	src/dh_commands.cpp
	src/port_props.cpp
	src/port_proplist.cpp
	src/port_gameinfo.cpp
	src/port_globals.cpp
	src/port_charbutes.cpp
	src/port_sfxfuncs.cpp)
# The client's character bute manager, compiled into the server with the client's headers
set_source_files_properties(src/port_charbutes.cpp PROPERTIES
	INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}/../ClientShellDLL/game/dh)
add_library(${PROJECT_NAME} SHARED
	${DH_PORT_SOURCES}
	# Without the prefix: SETUP_SERVERSHELL() and Jupiter's own module files
	src/dh_setup.cpp
	../../../sdk/inc/ltmodule.cpp
	../../../sdk/inc/iltbaseclass.cpp
	../../../sdk/inc/ltengineobjects.cpp
	../../../sdk/inc/ltobjref.cpp
	../../../sdk/inc/ltquatbase.cpp
	../../../sdk/inc/LTEulerAngles.cpp)
get_target_property(DH_MATCHED_INCLUDES DIEHARD_ObjectMatched INCLUDE_DIRECTORIES)
target_include_directories(${PROJECT_NAME} PRIVATE ${DH_MATCHED_INCLUDES})
if(MSVC)
	set_source_files_properties(${DH_PORT_SOURCES} PROPERTIES
		COMPILE_OPTIONS "/FI${DH_PREFIX};/Zc:strictStrings-;/Zc:forScope-")
	target_link_options(${PROJECT_NAME} PRIVATE /WHOLEARCHIVE:DIEHARD_ObjectMatched)
else()
	set_source_files_properties(${DH_PORT_SOURCES} PROPERTIES
		COMPILE_OPTIONS "-include;${DH_PREFIX};-fpermissive")
	target_compile_options(${PROJECT_NAME} PRIVATE -fPIC)
	if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		target_compile_options(${PROJECT_NAME} PRIVATE -Wno-address-of-temporary)
	endif()
	if(APPLE)
		# ld64 spells --whole-archive as -force_load, and Mach-O cannot declare these aliases in source
		target_link_options(${PROJECT_NAME} PRIVATE
			-Wl,-force_load,$<TARGET_FILE:DIEHARD_ObjectMatched>
			-Wl,-alias,__Z13SetPropSourcej,__Z16DH_SetPropSourcej
			-Wl,-alias,__Z13GetPropStringPKcPc,__Z16DH_GetPropStringPKcPc
			-Wl,-alias,_g_pDHServerDE,_g_pBaseLT)
	else()
		target_link_options(${PROJECT_NAME} PRIVATE
			-Wl,--whole-archive $<TARGET_FILE:DIEHARD_ObjectMatched> -Wl,--no-whole-archive
			-Wl,--no-undefined)
	endif()
endif()
target_link_libraries(${PROJECT_NAME}
	DIEHARD_ObjectMatched
	LIB_LT2Compat
	LIB_MFCStub
	LIB_LTMem
	${SDL2_LIBRARIES})
set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME Object SUFFIX .lto)
