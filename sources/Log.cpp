//
// Created by jim on 25 Dec 2026.
//

#include <cppscript/Log.h>

namespace cs
{
    extern "C" void print_prefix(std::ostream& os, const char* color, const char* type, const char* fn)
    {
        os << XTERM_COLOR(102) << "[" << fn << "] " << color << "[" << type << "] " << (color[0] == 0 ? "" : "\e[0m");
    }

    Log&& operator<<(Log&& log, Endl_t)
    {
        std::clog << std::endl;
        log.endl_flag = true;
        std::clog.flush();
        return std::move(log);
    }

    cs::Log::Log(const char* color, const char* type, const char* fn)
    {
        this->color = color;
        this->type = type;
        this->fn = fn;
        print_prefix(std::clog, color, type, fn);
        std::clog.flush();
    }

    extern "C" Endl_t Endl = Endl_t();
}
