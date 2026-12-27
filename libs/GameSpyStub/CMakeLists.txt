project(LIB_GameSpyStub)

# LT2's GameSpy server browser, whose implementation shipped only as a library. These stubs let a game that links it link.
add_library(${PROJECT_NAME} STATIC
	gamespy_stub.cpp)

target_include_directories(${PROJECT_NAME} PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/../LT2Compat/lithshared/gamespy/gamespyclientmgr
	# The headers reach goaceng.h as ../gamespy/cengine, which resolves from this directory
	${CMAKE_CURRENT_SOURCE_DIR}/../LT2Compat/lithshared/gamespy
	# For BOOL, TRUE and FALSE off Windows
	${CMAKE_CURRENT_SOURCE_DIR}/../lith)

if(MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE /we4005)
else()
	set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-fPIC")
endif()
