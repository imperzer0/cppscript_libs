#ifndef CPPSCRIPT_LOG_H
#define CPPSCRIPT_LOG_H
#include <iostream>
#include <vector>

// XTerm colors from 0 to 255
// Refer to https://i.sstatic.net/UQVe5.png
#define XTERM_COLOR(No) "\033[38;5;"#No"m"

class Endl_t { };

Endl_t Endl = Endl_t();

static void print_prefix(std::ostream& os, const char* color, const char* type, const char* fn)
{
    os << XTERM_COLOR(102) << "[" << fn << "] " << color << "[" << type << "] " << (color[0] == 0 ? "" : "\e[0m");
}

class Log
{
    friend Log&& operator<<(Log&& log, Endl_t);

    template <typename V>
    friend Log&& operator<<(Log&& log, const V& val);

    const char* color;
    const char* type;
    const char* fn;
    bool endl_flag = false;

    template <typename Element>
    void Print_Element(const std::vector<Element>& array)
    {
        std::clog << "{";

        std::clog << array.front();
        if (array.size() > 1)
            for (auto i = array.begin() + 1; i != array.end(); ++i)
            {
                std::clog << ",";
                Print_Element(*i);
            }

        std::clog << "}";
    }

    template <typename Element>
    void Print_Element(const Element& element)
    {
        std::clog << element;
    }

public:
    Log(const char* color, const char* type, const char* fn)
    {
        this->color = color;
        this->type = type;
        this->fn = fn;
        print_prefix(std::clog, color, type, fn);
        std::clog.flush();
    }

    template <typename Element>
    Log&& Print_Array(const char* name, const std::vector<Element>& array)
    {
        std::clog << name << "[" << array.size() << "]{";

        Print_Element(array.front());
        if (array.size() > 1)
            for (auto i = array.begin() + 1; i != array.end(); ++i)
            {
                std::clog << ", ";
                Print_Element(*i);
            }

        std::clog << "}";

        return std::move(*this);
    }

#define Print_Array(array) Print_Array(#array, array)
};

inline Log&& operator<<(Log&& log, Endl_t)
{
    std::clog << std::endl;
    log.endl_flag = true;
    std::clog.flush();
    return std::move(log);
}

template <typename V>
Log&& operator<<(Log&& log, const V& val)
{
    if (log.endl_flag)
    {
        print_prefix(std::clog, log.color, log.type, log.fn);
        log.endl_flag = false;
    }
    std::clog << val;
    return std::move(log);
}

#define DBG Log(XTERM_COLOR(31), "DBG", __PRETTY_FUNCTION__)
#define INF Log(XTERM_COLOR(11), "INF", __PRETTY_FUNCTION__)
#define WRN Log(XTERM_COLOR(166), "WRN", __PRETTY_FUNCTION__)
#define ERR Log(XTERM_COLOR(88), "ERR", __PRETTY_FUNCTION__)


#endif // CPPSCRIPT_LOG_H
