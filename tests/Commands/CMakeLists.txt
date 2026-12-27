project(Test_Commands)

# LT1Mod's CommandMgr port against NOLF1's original NOLF/ObjectDLL/CommandMgr.cpp and the
# engine's own tokenizer (runtime/shared/src/conparse.cpp), with stub/ standing in for the
# engine under both. The originals are compiled from copies in the build tree, because a quoted
# include looks beside the including file first, where the real headers stub/ replaces sit.
set(nolf1_dir ../../games/NOLF/ObjectDLL)
configure_file(${nolf1_dir}/CommandMgr.cpp ${CMAKE_CURRENT_BINARY_DIR}/nolf1/CommandMgr.cpp COPYONLY)
configure_file(${nolf1_dir}/CommandMgr.h ${CMAKE_CURRENT_BINARY_DIR}/nolf1/CommandMgr.h COPYONLY)
configure_file(../../runtime/shared/src/conparse.cpp ${CMAKE_CURRENT_BINARY_DIR}/engine/conparse.cpp COPYONLY)
configure_file(../../runtime/shared/src/conparse.h ${CMAKE_CURRENT_BINARY_DIR}/engine/conparse.h COPYONLY)

add_executable(${PROJECT_NAME}
	main.cpp
	${CMAKE_CURRENT_BINARY_DIR}/nolf1/CommandMgr.cpp
	${CMAKE_CURRENT_BINARY_DIR}/engine/conparse.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE
	stub
	${CMAKE_CURRENT_BINARY_DIR}/nolf1
	${CMAKE_CURRENT_BINARY_DIR}/engine
	../../libs/LT1Mod)
target_compile_definitions(${PROJECT_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS)
if(NOT MSVC)
	# NOLF1's CommandMgr binds string literals to char *, compiled as shipped
	target_compile_options(${PROJECT_NAME} PRIVATE -Wno-write-strings)
endif()
target_link_libraries(${PROJECT_NAME} LIB_LT1Mod)
set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME testCommands)
