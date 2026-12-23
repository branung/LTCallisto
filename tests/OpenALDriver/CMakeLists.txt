project(Test_OpenALDriver)

# The OpenAL driver's output through OpenAL Soft's loopback device, against the DirectSound driver's laws.
# main.cpp includes openal.cpp whole to give it that device, so only the MP3 decoder is a source of its own.

# As runtime/client builds the driver
add_definitions(-DUSE_OPENAL)

set(exec_src main.cpp)
if (WIN32)
	set(exec_src ${exec_src} ../../runtime/sound/src/sys/openal/openal_acm.cpp)
endif()

find_package(SDL2 REQUIRED)

include_directories(
	${CMAKE_SOURCE_DIR}/runtime/sound/src
	${CMAKE_SOURCE_DIR}/runtime/sound/src/sys/openal
	${CMAKE_SOURCE_DIR}/runtime/shared/src
	${CMAKE_SOURCE_DIR}/runtime/kernel/src
	${CMAKE_SOURCE_DIR}/runtime/kernel/mem/src
	${CMAKE_SOURCE_DIR}/sdk/inc
	${CMAKE_SOURCE_DIR}/libs/stdlith
	${OPENAL_INCLUDEDIR}
	${MPG123_INCLUDEDIR}
	${SDL2_INCLUDE_DIRS})

add_executable(${PROJECT_NAME} ${exec_src})
target_link_libraries(${PROJECT_NAME} ${OPENAL_LIBRARIES} ${MPG123_LIBRARIES} ${SDL2_LIBRARIES})

set_target_properties(${PROJECT_NAME}
	PROPERTIES OUTPUT_NAME testOpenALDriver)

if (WIN32)
	add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "${OPENAL_RUNTIME_DLL}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/OpenAL32.dll")
endif()
