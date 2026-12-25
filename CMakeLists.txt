cmake_minimum_required(VERSION 3.25)

project(CrkwShout VERSION 0.0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(CRKWSHOUT_PLUGIN "Build the VST 3 plug-in" ON)
option(CRKWSHOUT_TESTS "Build the unit tests" ON)

include(cmake/Dependencies.cmake)
include(cmake/Lame.cmake)
include(cmake/Vorbis.cmake)
include(cmake/Shout.cmake)

add_subdirectory(core)

if(CRKWSHOUT_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(CRKWSHOUT_PLUGIN)
  add_subdirectory(plugin)
endif()
