cmake_minimum_required(VERSION 3.25)

project(simplelv2cpp
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OBJCXX_STANDARD 20)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# set(CMAKE_COLOR_DIAGNOSTICS ON)

add_subdirectory(dpf)

dpf__add_dgl_opengl3(FALSE, FALSE, FALSE)

find_package(PkgConfig)
pkg_check_modules(LV2 REQUIRED lv2)

message(STATUS "${LV2_INCLUDE_DIRS}")

include(FetchContent)

FetchContent_Declare(
  thorvg-cmake
  GIT_REPOSITORY https://framagit.org/acidsoft/thorvg-cmake
  GIT_TAG main
  GIT_SHALLOW 1
)
FetchContent_MakeAvailable(thorvg-cmake)

# add_library(amp SHARED
#     amp.cpp
# )

add_library(galactic_ui SHARED
    galactic_ui.cpp
)

target_link_libraries(galactic_ui PRIVATE dgl-opengl3 thorvg-cmake)

set_target_properties(galactic_ui
    PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/galactic.lv2"
    PREFIX ""
)

target_compile_definitions(galactic_ui PUBLIC DGL_OPENGL)

configure_file("galactic.lv2/manifest.ttl" "${CMAKE_BINARY_DIR}/bin/galactic.lv2/manifest.ttl" COPYONLY)
configure_file("galactic.lv2/Galactic.ttl" "${CMAKE_BINARY_DIR}/bin/galactic.lv2/Galactic.ttl" COPYONLY)
configure_file("galactic.lv2/res/drawing11.svg" "${CMAKE_BINARY_DIR}/bin/galactic.lv2/res/drawing11.svg" COPYONLY)

add_executable(lilv_dump
lilv_dump.cpp)

find_package(PkgConfig REQUIRED)
pkg_check_modules(lilv REQUIRED lilv-0)

target_include_directories(lilv_dump PUBLIC ${lilv_INCLUDE_DIRS})
target_link_libraries(lilv_dump PUBLIC ${lilv_LIBRARIES})
