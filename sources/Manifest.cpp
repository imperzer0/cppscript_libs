//
// Created by jim on 25 Dec 2026.
//

#ifndef CPPSCRIPT_VERSION
#define CPPSCRIPT_VERSION "2.2.0"
#endif //CPPSCRIPT_VERSION

#ifndef CPPSCRIPT_NAME
#define CPPSCRIPT_NAME "cppscript_libs"
#endif //CPPSCRIPT_NAME

namespace cppscript
{
    extern "C" __attribute__((visibility("default"))) const char* LibName() noexcept { return CPPSCRIPT_NAME; }
    extern "C" __attribute__((visibility("default"))) const char* LibVersion() noexcept { return CPPSCRIPT_VERSION; }
}
