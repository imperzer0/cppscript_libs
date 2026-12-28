#ifndef CPPSCRIPT_IO_UTILS_H
#define CPPSCRIPT_IO_UTILS_H
#include <functional>
#include <sys/types.h>


namespace cs
{
    // Reads entire contents of the FILE* stream
    // Returns true if successful and false otherwise
    extern bool read_all(int istream, std::function<void(const char* data, ssize_t size)> processor);
}



#endif //CPPSCRIPT_IO_UTILS_H
