project(NOLF_ServerRes)

# NOLF's server resource DLL (sres.dll). NOLF shipped none, and the engine requires one (main.cpp).

set(exec_src main.cpp)

if(LINUX)
	include_directories(../../../libs/DynRes)
	list(APPEND exec_src ServerRes.rc.cpp)
	add_custom_command(OUTPUT ServerRes.rc.cpp
		COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/DynRes/rc.parser.py
			${CMAKE_CURRENT_SOURCE_DIR}/ServerRes.rc
			DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ServerRes.rc
			${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/DynRes/rc.parser.py)
endif(LINUX)

list(APPEND exec_src ServerRes.rc)

add_library(${PROJECT_NAME} SHARED ${exec_src})

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME SRes)

include_directories(. ../../../sdk/inc)

if(LINUX)
	target_link_libraries(${PROJECT_NAME} LIB_DynRes)
	target_link_options(${PROJECT_NAME} PRIVATE -Wl,--no-undefined)
endif(LINUX)
