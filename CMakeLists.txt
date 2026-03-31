# CMakeLists.txt
cmake_minimum_required(VERSION 3.18)

project(mini_macchanger
    VERSION 1.0.0
    DESCRIPTION "MAC address manipulation utility for Linux"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(cmake/CompilerOptions.cmake)

add_subdirectory(core)
add_subdirectory(cli)