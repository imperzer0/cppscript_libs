add_executable(TestLog TestLog.cpp)
add_executable(TestExec TestExec.cpp)
add_executable(TestArgs TestArgs.cpp)

# Links directly to the SHARED target built by CMake
target_link_libraries(TestExec PRIVATE cppscript_libs)
target_link_libraries(TestArgs PRIVATE cppscript_libs)

add_test(NAME TestLog COMMAND TestLog)
add_test(NAME TestExec COMMAND TestExec)
add_test(NAME TestArgs COMMAND TestArgs)
