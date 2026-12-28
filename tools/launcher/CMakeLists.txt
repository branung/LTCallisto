cmake_minimum_required(VERSION 3.10)
project(LTCallisto CXX)

find_package(SDL2 QUIET)
if(NOT SDL2_FOUND)
	message(STATUS "SDL2 not found, so the launcher is not built")
	return()
endif()

set(LT_LAUNCHER_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "")

# The GitHub repository (owner/name) whose latest release LTCallisto offers as an update. Empty turns the check off.
set(LTCALLISTO_UPDATE_REPO "branung/LTCallisto" CACHE STRING "GitHub repository LTCallisto updates from")

# The public key releases are signed with (sign_release.py keygen). Without one LTCallisto is built without updates,
# since it installs nothing it can't verify
set(LT_UPDATE_KEY_FILE ${LT_LAUNCHER_DIR}/update_key.txt)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${LT_UPDATE_KEY_FILE})
set(update_key "")
if(EXISTS ${LT_UPDATE_KEY_FILE})
	file(STRINGS ${LT_UPDATE_KEY_FILE} update_key REGEX "^[0-9a-fA-F]+$" LIMIT_COUNT 1)
	string(LENGTH "${update_key}" update_key_len)
	if(NOT update_key_len EQUAL 64)
		set(update_key "")
	endif()
endif()
set(LT_UPDATE_KEY "${update_key}" CACHE INTERNAL "")

# The build stamp in the launchers' footer, and in the zip's name (stamp.cmake), taken again on every build.
# The source exists from configure on, so a launcher target in another folder can list it
set(LT_LAUNCHER_STAMP_CPP ${CMAKE_BINARY_DIR}/tools/launcher/ltcallisto_stamp.cpp CACHE INTERNAL "")
set(LT_LAUNCHER_STAMP_TXT ${CMAKE_BINARY_DIR}/tools/launcher/ltcallisto_stamp.txt CACHE INTERNAL "")
if(NOT EXISTS ${LT_LAUNCHER_STAMP_CPP})
	file(WRITE ${LT_LAUNCHER_STAMP_CPP} "const char *g_szLauncherBuild = \"unstamped\";\n")
endif()
add_custom_target(LTCallisto_Stamp
	COMMAND ${CMAKE_COMMAND} -DSTAMP_CPP=${LT_LAUNCHER_STAMP_CPP} -DSTAMP_TXT=${LT_LAUNCHER_STAMP_TXT}
		-P ${LT_LAUNCHER_DIR}/stamp.cmake
	BYPRODUCTS ${LT_LAUNCHER_STAMP_CPP} ${LT_LAUNCHER_STAMP_TXT}
	VERBATIM)

# lt_launcher_target(<target> [<profile>]): a launcher for <profile>'s game, or without one the combined launcher listing every game
function(lt_launcher_target target)
	add_executable(${target}
		${LT_LAUNCHER_DIR}/launcher_core.cpp
		${LT_LAUNCHER_DIR}/launcher_gpu.cpp
		${LT_LAUNCHER_DIR}/launcher_sdl2.cpp
		${LT_LAUNCHER_DIR}/launcher_splash.cpp
		${LT_LAUNCHER_STAMP_CPP})
	add_dependencies(${target} LTCallisto_Stamp)
	target_include_directories(${target} PRIVATE ${LT_LAUNCHER_DIR} ${SDL2_INCLUDE_DIRS})
	target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/libs/rezmgr ${CMAKE_SOURCE_DIR}/libs/lith ${CMAKE_SOURCE_DIR}/sdk/inc)
	target_link_libraries(${target} ${SDL2_LIBRARIES} LIB_RezMgr)

	if(ARGC GREATER 1)
		target_compile_definitions(${target} PRIVATE LTLAUNCH_PROFILE=${ARGV1})
	elseif(LTCALLISTO_UPDATE_REPO)
		# The combined launcher checks GitHub for a newer build (launcher_updater.cpp).
		# Only the network calls differ: WinHTTP on Windows, libcurl on Linux and macOS, loaded at run time.
		# Building on Linux needs libcurl's header (libcurl4-openssl-dev), not its library
		set(http_src "")
		if(NOT LT_UPDATE_KEY)
			message(STATUS "tools/launcher/update_key.txt has no key, so LTCallisto is built without updates")
		elseif(WIN32)
			set(http_src ${LT_LAUNCHER_DIR}/launcher_http_win.cpp)
		else()
			find_path(LT_CURL_INCLUDE_DIR curl/curl.h)
			if(LT_CURL_INCLUDE_DIR)
				set(http_src ${LT_LAUNCHER_DIR}/launcher_http_linux.cpp)
			else()
				message(STATUS "curl/curl.h not found, so LTCallisto is built without updates")
			endif()
		endif()

		if(http_src)
			target_sources(${target} PRIVATE
				${LT_LAUNCHER_DIR}/launcher_update.cpp
				${LT_LAUNCHER_DIR}/launcher_updater.cpp
				${LT_LAUNCHER_DIR}/launcher_sign.cpp
				${http_src})
			target_compile_definitions(${target} PRIVATE LTLAUNCH_UPDATES=1
				LTCALLISTO_UPDATE_REPO="${LTCALLISTO_UPDATE_REPO}" LTCALLISTO_UPDATE_KEY="${LT_UPDATE_KEY}")
			target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/json/single_include)
			if(TARGET LIB_ZLib)
				target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/libs/zlib)
				target_link_libraries(${target} LIB_ZLib)
			else()
				target_include_directories(${target} PRIVATE ${ZLIB_INCLUDE_DIRS})
				target_link_libraries(${target} ${ZLIB_LIBRARIES})
			endif()
			if(WIN32)
				target_link_libraries(${target} winhttp shell32)
			else()
				target_include_directories(${target} PRIVATE ${LT_CURL_INCLUDE_DIR})
				target_link_libraries(${target} ${CMAKE_DL_LIBS})
			endif()
		endif()
	endif()

	if(NOT MSVC)
		target_compile_options(${target} PRIVATE -Wall -Wextra)
	endif()

	if(WIN32)
		set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE TRUE)
		target_link_libraries(${target} ole32 uuid) # The folder dialog
		target_link_libraries(${target} dxgi advapi32) # The GPU list and its setting
	elseif(NOT APPLE)
		# The GPU list asks Vulkan, loaded at run time. Building it needs Vulkan's headers (libvulkan-dev), not its library.
		find_path(LT_VULKAN_INCLUDE_DIR vulkan/vulkan.h)
		if(LT_VULKAN_INCLUDE_DIR)
			target_compile_definitions(${target} PRIVATE LTLAUNCH_VULKAN=1)
			target_include_directories(${target} PRIVATE ${LT_VULKAN_INCLUDE_DIR})
			target_link_libraries(${target} ${CMAKE_DL_LIBS})
		else()
			message(STATUS "vulkan/vulkan.h not found, so ${target} lists no GPUs")
		endif()
	endif()
endfunction()

# lt_add_launcher(<target> <name> <dir>): <name>.exe in <dir>, launching <name>Profile's game from that folder
function(lt_add_launcher target name dir)
	lt_launcher_target(${target} ${name}Profile)
	set_target_properties(${target} PROPERTIES
		OUTPUT_NAME ${name}
		RUNTIME_OUTPUT_DIRECTORY "${dir}"
		PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools/launcher")
endfunction()

lt_launcher_target(LTCallisto)

if(WIN32)
	target_sources(LTCallisto PRIVATE ${LT_LAUNCHER_DIR}/ltcallisto.rc) # Its icon
endif()

# On macOS the combined launcher is LTCallisto.app, so Finder opens it as an app and not in Terminal.
# Its icon is ltcallisto.png made into an .icns at build time by sips and iconutil, which come with macOS.
if(APPLE)
	set(icns_dir ${CMAKE_BINARY_DIR}/tools/launcher/ltcallisto.iconset)
	set(icns ${CMAKE_BINARY_DIR}/tools/launcher/ltcallisto.icns)
	set(png ${LT_LAUNCHER_DIR}/ltcallisto.png)
	# macOS masks a full square icon itself, so the image's own rounded rim comes off and the system's mask makes the corners
	set(cropped ${CMAKE_BINARY_DIR}/tools/launcher/ltcallisto_mac.png)
	set(icns_cmds COMMAND ${CMAKE_COMMAND} -E rm -rf ${icns_dir} COMMAND ${CMAKE_COMMAND} -E make_directory ${icns_dir}
		COMMAND sips -c 976 976 ${png} --out ${cropped})
	foreach(size 16 32 128 256 512)
		math(EXPR size2 "${size} * 2")
		list(APPEND icns_cmds
			COMMAND sips -z ${size} ${size} ${cropped} --out ${icns_dir}/icon_${size}x${size}.png
			COMMAND sips -z ${size2} ${size2} ${cropped} --out ${icns_dir}/icon_${size}x${size}@2x.png)
	endforeach()
	add_custom_command(OUTPUT ${icns} ${icns_cmds} COMMAND iconutil -c icns ${icns_dir} -o ${icns}
		DEPENDS ${png} VERBATIM)
	target_sources(LTCallisto PRIVATE ${icns})
	set_source_files_properties(${icns} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
	set_target_properties(LTCallisto PROPERTIES
		MACOSX_BUNDLE TRUE
		MACOSX_BUNDLE_BUNDLE_NAME LTCallisto
		# The copy in the build tree must not share the installed app's id, or the Dock's Apps list shows neither.
		# bundle_mac.sh gives the shipped copy the plain id.
		MACOSX_BUNDLE_GUI_IDENTIFIER org.ltcallisto.LTCallisto.dev
		MACOSX_BUNDLE_ICON_FILE ltcallisto.icns)
endif()

if(WIN32 AND TARGET SDL2::SDL2)
	add_custom_command(TARGET LTCallisto POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:LTCallisto>)
endif()
