//
// Created by jim on 26 Dec 2026.
//

#include "cppscript/Env.h"

namespace cs
{
    Environment Environment::Parse(char* envp[])
    {
        if (envp == nullptr)
            return { };

        decltype(map_) map;
        for (char** p = envp; *p; ++p)
        {
            std::string env = *p;

            if (env.empty())
                continue;

            auto pos = env.find_first_of('=');

            if (pos != std::string::npos)
            {
                auto key = env.substr(0, pos);
                auto value = env.substr(pos + 1);
                if (auto [it, success] = map.try_emplace(std::move(key), std::move(value));
                    !success)
                    it->second.append(std::move(value));
                continue;
            }

            map.try_emplace(std::move(env));
        }

        return std::move(map);
    }

    Environment Environment::Parse(std::vector<char*> envp)
    {
        // Ensure the array is terminated by nullptr
        if (envp.back() != nullptr)
            envp.push_back(nullptr);

        return std::move(Parse(envp.data()));
    }

    Environment::Environment() = default;
    Environment::Environment(const Environment& other) = default;
    Environment::Environment(Environment&& other) = default;

    Environment& Environment::operator=(const Environment& other) = default;
    Environment& Environment::operator=(Environment&& other) noexcept = default;

    Environment::~Environment() = default;

    const decltype(Environment::map_)& Environment::map() const { return map_; }

    Environment::operator bool() const { return !map_.empty(); }

    const decltype(Environment::map_)::mapped_type& Environment::operator[](const decltype(map_)::key_type& key) const { return map_.at(key); }

    Environment::Environment(decltype(Environment::map_) map) : map_(std::move(map)) { }


    Environment_Value::Environment_Value() = default;
    Environment_Value::Environment_Value(std::string val) : values_{std::move(val)} { }

    Environment_Value::Environment_Value(const char* val) : values_{val} { }

    Environment_Value::Environment_Value(const Environment_Value& other) = default;
    Environment_Value::Environment_Value(Environment_Value&& other) = default;

    Environment_Value& Environment_Value::operator=(const Environment_Value& other) = default;
    Environment_Value& Environment_Value::operator=(Environment_Value&& other) = default;

    Environment_Value::~Environment_Value() = default;

    Environment_Value::operator std::string() const
    {
        std::string result;
        for (size_t i = 0; i < values_.size();)
        {
            result += values_[i];
            result += ++i == values_.size() ? "" : " ";
        }
        return std::move(result);
    }

    Environment_Value::operator bool() const { return !values_.empty(); }

    bool Environment_Value::operator<(const Environment_Value& other) const { return values_ < other.values_; }

    bool Environment_Value::empty() const { return values_.empty(); }

    size_t Environment_Value::count() const { return values_.size(); }

    decltype(Environment_Value::values_)::const_reference Environment_Value::first() const { return values_.front(); }

    decltype(Environment_Value::values_)::const_reference Environment_Value::last() const { return values_.back(); }

    const std::vector<std::string>& Environment_Value::all() const { return values_; }

    Environment_Value& Environment_Value::append(Environment_Value other)
    {
        for (auto& v : other.values_)
            values_.emplace_back(std::move(v));
        return *this;
    }

    Environment_Value& Environment_Value::remove_last()
    {
        values_.pop_back();
        return *this;
    }
}
