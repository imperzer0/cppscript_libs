cmake_minimum_required(VERSION 4.2)
project(cppscript_libs)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(cppscript_libs SHARED
        sources/Exec.cpp
        sources/IOUtils.cpp
        sources/Args.cpp
        sources/Manifest.cpp
        sources/Log.cpp
        sources/Env.cpp)

target_include_directories(cppscript_libs PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include/)

option(BUILD_TESTS "Checks the build with predefined tests." ON)
if(BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()