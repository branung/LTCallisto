project(LIB_LT2Compat)

# LithTech 2.x compatibility layer. The two targets never link into the same module:
# the server half carries LT2BaseClass's class registration and the client half a holder for ILTClient
add_library(${PROJECT_NAME} STATIC
	lt2_engineobjects.cpp
	lt2_rand.cpp				# the game modules' rand(), one state per module
	lt2_lightanim.cpp
	lt2_message.cpp
	lt2_server.cpp
	lt2_lt2defaults.cpp)

# lt2_message.cpp is in both targets, because its pending sends are state each module keeps
add_library(LIB_LT2CompatClient STATIC
	lt2_client.cpp
	lt2_rand.cpp
	lt2_customdraw.cpp			# ILTCustomDraw over ILTDrawPrim
	lt2_lightanim.cpp
	lt2_message.cpp
	lt2_lt2defaults.cpp
	lt2_ltguifont.cpp			# CLTGUIFont. LithFontDefs.h defines its create structs inline, with their defaults
	lt2_lithtrack.cpp			# LT2's LithTrackMgr outside edit mode
	lt2_lithfont.cpp			# LT 2.5's LithFont family, and its CLTGUIFont
	lt2_smoothfont.cpp			# a bitmap font at the scale of an upscaled interface
	lt2_ltguictrl.cpp			# the control library's bodies, under LT2's own headers in lithshared/ltguimgr
	lt2_ltguifadecolorctrl.cpp
	lt2_ltguitextitemctrl.cpp
	lt2_ltguicyclectrl.cpp
	lt2_ltguicolumntextctrl.cpp
	lt2_ltguieditctrl.cpp)

# sdk/inc/iclientshell.h includes SDL.h, and lt2_client.h includes it
find_package(SDL2 REQUIRED)

# LT2's LithFont headers, for lt2_lithfont.cpp alone, because on the whole library they would be a second lithfontdefs.h.
# lithfont.h includes <mbstring.h>, which only MSVC has, so the LinuxCompat copy serves it elsewhere
set(LT2_LITHFONT_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/lithshared/lithfontmgr)
if(NOT WIN32)
	list(APPEND LT2_LITHFONT_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/lithshared/LinuxCompat)
endif()
set_source_files_properties(lt2_lithfont.cpp PROPERTIES
	INCLUDE_DIRECTORIES "${LT2_LITHFONT_INCLUDES}")

foreach(lt2_target ${PROJECT_NAME} LIB_LT2CompatClient)
	target_include_directories(${lt2_target} PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}
		${CMAKE_CURRENT_SOURCE_DIR}/lt2
		${CMAKE_CURRENT_SOURCE_DIR}/../../sdk/inc
		${CMAKE_CURRENT_SOURCE_DIR}/../MFCStub		# LithFontDefs.h includes mfcstub.h
		${CMAKE_CURRENT_SOURCE_DIR}/../stdlith
		${CMAKE_CURRENT_SOURCE_DIR}/../lith
		# LT2's own GUI headers. After lt2, whose ltguimgr.h and LTGUIFont.h must win,
		# and before libs/LTGUIMgr, a different library of the same name
		${CMAKE_CURRENT_SOURCE_DIR}/lithshared/ltguimgr
		${SDL2_INCLUDE_DIRS})

	# A redefined constant can move a shared struct, and a drifted signature stops a virtual overriding
	if(MSVC)
		target_compile_options(${lt2_target} PRIVATE /we4005)
	else()
		target_compile_options(${lt2_target} PRIVATE -Woverloaded-virtual)
		set_target_properties(${lt2_target} PROPERTIES COMPILE_FLAGS "-fPIC")
	endif()
endforeach()
