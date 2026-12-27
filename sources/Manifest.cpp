//
// Created by jim on 25 Dec 2026.
//

#ifndef CPPSCRIPT_VERSION
#define CPPSCRIPT_VERSION "2.3.1"
#endif //CPPSCRIPT_VERSION

#ifndef CPPSCRIPT_NAME
#define CPPSCRIPT_NAME "cppscript_libs"
#endif //CPPSCRIPT_NAME

namespace cs
{
    extern "C" __attribute__((visibility("default"))) const char* LibName() noexcept { return CPPSCRIPT_NAME; }
    extern "C" __attribute__((visibility("default"))) const char* LibVersion() noexcept { return CPPSCRIPT_VERSION; }
}
