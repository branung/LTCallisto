project(Test_LT2ModelLightVS)

# Draws LT2's model-light vertex shaders on a D3D9 device and checks them against the law.
# It needs a D3D9 device and nothing of the engine: dxvk-native on Linux, the system's D3D9 on Windows.

include_directories(${CMAKE_SOURCE_DIR}/runtime/render_a/src/sys/d3d)
add_executable(${PROJECT_NAME} main.cpp)

if(WIN32)
	target_link_libraries(${PROJECT_NAME} d3d9 user32)
else()
	find_package(SDL2 REQUIRED)
	target_include_directories(${PROJECT_NAME} PRIVATE ${DXVK_INCLUDE_DIRS} ${SDL2_INCLUDE_DIRS})
	target_link_directories(${PROJECT_NAME} PRIVATE ${DXVK_LIBRARY_DIRS})
	target_link_libraries(${PROJECT_NAME} dxvk_d3d9 ${SDL2_LIBRARIES})
endif()

set_target_properties(${PROJECT_NAME}
	PROPERTIES OUTPUT_NAME testLT2ModelLightVS)
