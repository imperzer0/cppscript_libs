//
// Created by jim on 16 Jun 2026.
//

#ifndef CPPSCRIPT_EXEC_IO_UTILS_H
#define CPPSCRIPT_EXEC_IO_UTILS_H
#include <functional>


namespace ioutils
{
    // Reads entire contents of the FILE* stream
    // Returns true if successful and false otherwise
    extern bool read_all(int istream, std::function<void(const char* data, ssize_t size)> processor);
}



#endif //CPPSCRIPT_EXEC_IO_UTILS_H
