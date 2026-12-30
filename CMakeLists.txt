cmake_minimum_required(VERSION 3.18)
project(aster_expression VERSION 0.1.0 LANGUAGES CXX)

add_library(aster-expression-engine INTERFACE)
add_library(aster::expression ALIAS aster-expression-engine)
target_compile_features(aster-expression-engine INTERFACE cxx_std_17)
target_include_directories(aster-expression-engine INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/engine/include>")

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(layout_test tests/rendering/layout.cpp)
        target_link_libraries(layout_test PRIVATE aster::expression)
        add_test(NAME layout COMMAND layout_test)
    endif()
endif()
