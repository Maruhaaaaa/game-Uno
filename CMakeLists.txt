cmake_minimum_required(VERSION 3.16)
project(uno_game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(FLTK_SKIP_OPENGL TRUE)
set(FLTK_SKIP_FLUID TRUE)
find_package(FLTK REQUIRED)

add_library(uno_core STATIC
  src/core/Card.cpp
  src/core/Deck.cpp
  src/core/Player.cpp
  src/core/Game.cpp
)
target_include_directories(uno_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

file(GLOB GRAPH_LIB_SOURCES
  "${CMAKE_CURRENT_SOURCE_DIR}/lib/Graph_lib/*.cpp"
)

add_executable(uno
  src/main.cpp
  src/ui/Render.cpp
  src/ui/Scale.cpp
  src/ui/Shapes.cpp
  src/ui/UnoWindow.cpp
  ${GRAPH_LIB_SOURCES}
)

target_include_directories(uno PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/lib
  ${FLTK_INCLUDE_DIR}
)
target_link_libraries(uno PRIVATE
  uno_core
  ${FLTK_LIBRARIES}
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
  add_custom_command(TARGET uno POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_SOURCE_DIR}/assets"
      "$<TARGET_FILE_DIR:uno>/assets"
  )
endif()

add_executable(uno_tests
  tests/test.cpp
)
target_link_libraries(uno_tests PRIVATE
  uno_core
)