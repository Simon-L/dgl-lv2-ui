cmake_minimum_required(VERSION 3.25)

project(simplelv2cpp
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)
# set(CMAKE_OBJCXX_STANDARD 20)
# set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
# set(CMAKE_OBJCXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# set(CMAKE_COLOR_DIAGNOSTICS ON)

find_package(PkgConfig)
pkg_check_modules(LV2 REQUIRED lv2)

message(STATUS "${LV2_INCLUDE_DIRS}")

add_library(amp SHARED
    amp.cpp
)

add_library(amp_ui SHARED
    amp_ui.cpp
)

set_target_properties(amp amp_ui
    PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/simplelv2cpp.lv2"
    PREFIX ""
)

configure_file("manifest.ttl" "${CMAKE_BINARY_DIR}/bin/simplelv2cpp.lv2/manifest.ttl" COPYONLY)
configure_file("amp.ttl" "${CMAKE_BINARY_DIR}/bin/simplelv2cpp.lv2/amp.ttl" COPYONLY)