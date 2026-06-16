cmake_minimum_required(VERSION 4.2)
project(cppscript_exec)

set(CMAKE_CXX_STANDARD 26)

include_directories(./include/)

add_library(cppscript_exec SHARED
        sources/exec.cpp sources/io_utils.cpp)

