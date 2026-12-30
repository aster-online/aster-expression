# Script mode catches any accidental dependency on project() or a compiler.
cmake_minimum_required(VERSION 3.18)
include("${CMAKE_CURRENT_LIST_DIR}/../../engine/sources.cmake")
if(NOT IS_ABSOLUTE "${ASTER_EXPRESSION_INCLUDE_DIR}" OR
   NOT EXISTS "${ASTER_EXPRESSION_INCLUDE_DIR}/aster/generated/Catalog.hpp")
    message(FATAL_ERROR "Missing public headers or generated catalog")
endif()
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../../engine" ABSOLUTE)
file(GLOB_RECURSE expected "${root}/src/*.cpp")
list(SORT expected)
list(SORT ASTER_EXPRESSION_SOURCES)
if(NOT "${expected}" STREQUAL "${ASTER_EXPRESSION_SOURCES}" OR NOT expected)
    message(FATAL_ERROR "Core source manifest differs from engine/src")
endif()
