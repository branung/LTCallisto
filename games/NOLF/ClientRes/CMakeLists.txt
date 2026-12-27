project(NOLF_ClientRes)

# NOLF's client resource DLL (cres.dll). Its string table and cursor are in the .rc, and main.cpp gives it a DllMain.

set(exec_src main.cpp)

if(LINUX)
	include_directories(../../../libs/DynRes)
	list(APPEND exec_src ClientRes.rc.cpp)
	add_custom_command(OUTPUT ClientRes.rc.cpp
		COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/DynRes/rc.parser.py
			${CMAKE_CURRENT_SOURCE_DIR}/ClientRes.rc
			DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ClientRes.rc
			${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/DynRes/rc.parser.py)
endif(LINUX)

list(APPEND exec_src ClientRes.rc)

add_library(${PROJECT_NAME} SHARED ${exec_src})

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME CRes)

include_directories(. ../Shared ../../../sdk/inc)

if(LINUX)
	target_link_libraries(${PROJECT_NAME} LIB_DynRes)
	target_link_options(${PROJECT_NAME} PRIVATE -Wl,--no-undefined)
endif(LINUX)
