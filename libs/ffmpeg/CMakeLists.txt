# FFmpeg 7.0.2 cut down to Bink 1 audio and video.
# Credit to the Lithtech Jupiter System (LTJS) fork for cutting down the import down to the essentials. Used under LGPL 2.1 (see LICENSE.txt).
# ltjs_changelog.txt says what was removed. The sources are LTJS's unchanged, and this file replaces its build.
# BinkFFmpegVideoInst is the only user.
project(LIB_FFmpegBink C)

file(GLOB FFMPEG_BINK_SOURCES
	${CMAKE_CURRENT_SOURCE_DIR}/libavcodec/*.c
	${CMAKE_CURRENT_SOURCE_DIR}/libavformat/*.c
	${CMAKE_CURRENT_SOURCE_DIR}/libavutil/*.c)

# Included by other units and never compiled on their own
list(FILTER FFMPEG_BINK_SOURCES EXCLUDE REGEX "_template\\.c$")

add_library(${PROJECT_NAME} STATIC ${FFMPEG_BINK_SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

set_target_properties(${PROJECT_NAME} PROPERTIES
	C_STANDARD 99
	C_STANDARD_REQUIRED ON
	C_EXTENSIONS OFF)

include(TestBigEndian)
test_big_endian(FFMPEG_BINK_BIGENDIAN)
if (FFMPEG_BINK_BIGENDIAN)
	set(FFMPEG_BINK_BIGENDIAN 1)
else()
	set(FFMPEG_BINK_BIGENDIAN 0)
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE
	_ISOC11_SOURCE
	__STRICT_ANSI__
	_FILE_OFFSET_BITS=64
	_LARGEFILE_SOURCE
	_USE_MATH_DEFINES
	LTJS_FFMPEG_AV_HAVE_BIGENDIAN=${FFMPEG_BINK_BIGENDIAN})

if (MSVC)
	target_compile_definitions(${PROJECT_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS)
	target_compile_options(${PROJECT_NAME} PRIVATE /wd4127 /wd4244 /wd4456 /wd4457)
else()
	# glibc declares M_PI and the other XSI names only when asked, and _USE_MATH_DEFINES is MSVC's switch.
	# FFmpeg's own configure passes these two for glibc.
	target_compile_definitions(${PROJECT_NAME} PRIVATE
		_POSIX_C_SOURCE=200112
		_XOPEN_SOURCE=600)
endif()
