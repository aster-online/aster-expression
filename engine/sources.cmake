# Include from an existing C++17 build, including an ESP-IDF component.
set(ASTER_EXPRESSION_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/include")
set(ASTER_EXPRESSION_SOURCES
    "${CMAKE_CURRENT_LIST_DIR}/src/animation/Timeline.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/expression/Controller.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/layout/Layout.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/renderer/Display.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/renderer/Contour.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/renderer/Sdf.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/renderer/Pixel.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/renderer/Effects.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/renderer/Renderer.cpp"
)
