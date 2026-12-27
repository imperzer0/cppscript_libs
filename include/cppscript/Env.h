//
// Created by jim on 26 Dec 2026.
//

#ifndef CPPSCRIPT_LIBS_ENV_H
#define CPPSCRIPT_LIBS_ENV_H
#include <map>
#include <string>
#include <vector>

namespace cs
{
    class Environment_Value
    {
        std::vector<std::string> values_ = { };

    public:
        Environment_Value() = default;

        Environment_Value(std::string val);
        Environment_Value(const char* val);

        Environment_Value(const Environment_Value& other) = default;
        Environment_Value(Environment_Value&& other) = default;

        Environment_Value& operator=(const Environment_Value& other) = default;
        Environment_Value& operator=(Environment_Value&& other) = default;

        ~Environment_Value() = default;

        operator std::string() const;

        explicit operator bool() const;

        bool operator<(const Environment_Value& other) const;

        [[nodiscard]] bool empty() const;

        [[nodiscard]] size_t count() const;

        [[nodiscard]] decltype(values_)::const_reference first() const;

        [[nodiscard]] decltype(values_)::const_reference last() const;

        const std::vector<std::string>& all() const;

        Environment_Value& append(Environment_Value other);

        Environment_Value& remove_last();
    };

    class Environment
    {
        std::map<Environment_Value, Environment_Value> map_;

        Environment(decltype(map_) map);

    public:
        // envp[] should be terminated with a nullptr
        // Otherwise it will cause SIGSEGV - Segmentation fault,
        // as the parser tries to access elements out of bounds.
        static Environment Parse(char* envp[]);
        static Environment Parse(std::vector<char*> envp);

        Environment() = default;
        Environment(const Environment& other) = default;
        Environment(Environment&& other) = default;

        Environment& operator=(const Environment& other) = default;
        Environment& operator=(Environment&& other) noexcept = default;

        ~Environment() = default;

        explicit operator bool() const;

        const decltype(map_)::mapped_type& operator[](const decltype(map_)::key_type& key) const;

        [[nodiscard]] const decltype(map_)& map() const;
    };
}

#endif //CPPSCRIPT_LIBS_ENV_H
