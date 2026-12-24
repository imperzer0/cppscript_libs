add_executable(TestLog TestLog.cpp)
add_executable(TestExec TestExec.cpp)

# Links directly to the SHARED target built by CMake
target_link_libraries(TestExec PRIVATE cppscript_libs)

add_test(NAME TestLog COMMAND TestLog)
add_test(NAME TestExec COMMAND TestExec)
