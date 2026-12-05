cmake_minimum_required(VERSION 3.22)

project(ScratchTools VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Windows: static MSVC runtime, so the plugins load on machines without the Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(STOOLS_BUILD_PLUGINS "Build the VST3 plugins (needs JUCE and its system dependencies)" ON)
option(STOOLS_BUILD_TESTS "Build the unit tests" ON)
option(STOOLS_COVERAGE "Instrument the build for coverage (GCC/Clang)" OFF)
option(STOOLS_COPY_PLUGINS "Copy each VST3 into the user's VST3 folder after building it" OFF)
set(STOOLS_SANITIZERS "" CACHE STRING "Comma-separated sanitizers, e.g. address,undefined or thread")

include(cmake/ScratchToolsOptions.cmake)

# The DSP and logic of all plugins: plain C++20 without JUCE, measured by the coverage gate (E-02).
add_subdirectory(src/core)

if(STOOLS_BUILD_PLUGINS)
    include(cmake/ScratchToolsPlugin.cmake)
    add_subdirectory(src/plugins)
endif()

if(STOOLS_BUILD_TESTS)
    enable_testing()
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    add_subdirectory(external/googletest EXCLUDE_FROM_ALL)
    add_subdirectory(tests)
endif()
