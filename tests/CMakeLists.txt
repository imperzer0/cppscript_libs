add_executable(TestLog TestLog.cpp Test-Duplicates.cpp)
add_executable(TestExec TestExec.cpp Test-Duplicates.cpp)
add_executable(TestArgs TestArgs.cpp Test-Duplicates.cpp)
add_executable(TestEnv TestEnv.cpp Test-Duplicates.cpp)

# Links directly to the SHARED target built by CMake
target_link_libraries(TestLog PRIVATE cppscript_libs)
target_link_libraries(TestExec PRIVATE cppscript_libs)
target_link_libraries(TestArgs PRIVATE cppscript_libs)
target_link_libraries(TestEnv PRIVATE cppscript_libs)

add_test(NAME TestLog COMMAND TestLog)
add_test(NAME TestExec COMMAND TestExec)
add_test(NAME TestArgs COMMAND TestArgs)
add_test(NAME TestEnv COMMAND TestEnv)
