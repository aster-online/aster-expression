cmake_minimum_required(VERSION 3.18)
project(aster_expression VERSION 0.2.0 LANGUAGES CXX)

add_library(aster-expression-engine STATIC
    engine/src/animation/Timeline.cpp
    engine/src/expression/Controller.cpp
    engine/src/layout/Layout.cpp
    engine/src/renderer/Display.cpp
    engine/src/renderer/Contour.cpp
    engine/src/renderer/Effects.cpp
    engine/src/renderer/Renderer.cpp)
add_library(aster::expression ALIAS aster-expression-engine)
target_compile_features(aster-expression-engine PUBLIC cxx_std_17)
target_include_directories(aster-expression-engine PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/engine/include>")

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    add_executable(aster-preview tools/preview.cpp)
    target_link_libraries(aster-preview PRIVATE aster::expression)
    add_executable(render_bench EXCLUDE_FROM_ALL tests/benchmarks/render.cpp)
    target_link_libraries(render_bench PRIVATE aster::expression)
    include(CTest)
    if(BUILD_TESTING)
        foreach(name IN ITEMS rendering/layout animation/controller rendering/renderer rendering/display)
            get_filename_component(target "${name}" NAME)
            add_executable(${target}_test tests/${name}.cpp)
            target_link_libraries(${target}_test PRIVATE aster::expression)
            add_test(NAME ${target} COMMAND ${target}_test)
        endforeach()
    endif()
endif()
