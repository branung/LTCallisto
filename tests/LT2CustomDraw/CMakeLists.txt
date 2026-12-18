project(Test_LT2CustomDraw)

# CLT2CustomDraw's state translations, checked without a device against LT2's
# canvas table and Jupiter's drawprim table by evaluating both blends
add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} LIB_LT2CompatClient)
set_target_properties(${PROJECT_NAME}
	PROPERTIES OUTPUT_NAME testLT2CustomDraw)
