//
// Created by jim on 16 Jun 2026.
//

#include "cppscript/io_utils.h"

#include <unistd.h>
#include <linux/limits.h>

bool ::ioutils::read_all(int istream, std::function<void(const char* data, ssize_t size)> processor)
{
    char buffer[PIPE_BUF];
    ssize_t bytes_read = 0;
    while ((bytes_read = read(istream, buffer, sizeof(buffer))) > 0)
        processor(buffer, bytes_read);

    return bytes_read == 0;
}

