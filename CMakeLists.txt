cmake_minimum_required(VERSION 3.30)
project(cppscript-libs VERSION 2.4.1 DESCRIPTION "A library for cppscript scripts")

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/sources/Manifest.cpp.in"
        "${CMAKE_CURRENT_BINARY_DIR}/sources/Manifest.cpp"
        @ONLY
)

add_library(cppscript_libs SHARED
        ${CMAKE_CURRENT_BINARY_DIR}/sources/Manifest.cpp
        sources/Exec.cpp
        sources/IOUtils.cpp
        sources/Log.cpp
        sources/Args.cpp
        sources/Env.cpp)

target_include_directories(cppscript_libs PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include/)

option(BUILD_TESTS "Checks the build with predefined tests." ON)
if (BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif ()

option(GENERATE_PACKAGE "Whether to generate cpack config or not" OFF)
if (GENERATE_PACKAGE)

    set(CPACK_PACKAGING_INSTALL_PREFIX "/")

    # Set SOVERSION so Linux dynamic linker & dpkg shlibs handle it properly
    set_target_properties(cppscript_libs PROPERTIES
            VERSION ${PROJECT_VERSION}
            SOVERSION 2
    )

    # Install .so into /usr/lib
    install(TARGETS cppscript_libs LIBRARY DESTINATION "usr/lib/")

    # Install includes into /usr/include
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/" DESTINATION "usr/include/")

    set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}_${CPACK_PACKAGE_VERSION}_amd64")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Dmytro Perets <dmytroperets@gmail.com>")
    set(CPACK_DEBIAN_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.31), libstdc++6 (>= 11), g++")
    set(CPACK_DEBIAN_PACKAGE_GENERATE_SHLIBS ON)
    set(CPACK_GENERATOR "DEB")

    include(CPack)
endif ()