project(LIB_RegMgr)

if(WIN32)
add_library(${PROJECT_NAME} STATIC
	regmgr.cpp)
else(WIN32)
    # target_link_libraries(${PROJECT_NAME} nlohmann_json)
    add_library(${PROJECT_NAME} STATIC
	linregmgr.cpp)
endif(WIN32)

# PUBLIC because regmgr.h includes <nlohmann/json.hpp>, which NOLF's modules need too
target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../lith
    ${CMAKE_SOURCE_DIR}/cppcodec
    ${CMAKE_SOURCE_DIR}/json/single_include)

if(LINUX)
    set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-fpermissive -fPIC")
    # GCC makes the inline statics in json and cppcodec GNU unique, which stops glibc unloading a game module
    target_compile_options(${PROJECT_NAME} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fno-gnu-unique>)
endif(LINUX)

