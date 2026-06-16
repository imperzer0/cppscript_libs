cmake_minimum_required(VERSION 4.2)
project(cppscript_exec)

set(CMAKE_CXX_STANDARD 26)

add_library(cppscript_exec SHARED
        cppscript/exec.cpp cppscript/io_utils.cpp)

