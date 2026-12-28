//
// Created by jim on 25 Dec 2026.
//

#include <stdexcept>

#include <cppscript/Args.h>

namespace cs
{
    Arguments::Arguments(
            Argument filename,
            std::map<Argument, Argument> key_value_arguments,
            std::vector<Argument> positional_arguments
        ) : filename_(std::move(filename)),
            optional_(std::move(key_value_arguments)),
            positional_(std::move(positional_arguments)) { }

    Arguments Arguments::Parse(int argc, char* argv[], const Settings& settings)
    {
        if (argc < 1)
        {
            Arguments args = { };
            args.Error = "Invalid Arguments: No filename (argv[0]).";
            return std::move(args);
        }

        Argument filename = {{argv[0]}, Argument::POSITIONAL};
        std::map<Argument, Argument> key_value_arguments;
        std::vector<Argument> positional_arguments;

        Argument key;
        bool no_more_key_value = false;
        for (int i = 1; i < argc; ++i)
        {
            std::string argvi(argv[i]);

            if (key)
            {
                Argument tmp;
                if (argvi.starts_with('-'))
                    tmp = {{ }, Argument::VALUE};
                else tmp = {{argvi}, Argument::VALUE};

                if (!settings.flags_.contains(key))
                {
                    if (auto [pos, success] = key_value_arguments.try_emplace(key, std::move(tmp));
                        !success)
                        pos->second.append(tmp);
                    key = argvi.starts_with('-') ? Argument{{argvi}, Argument::KEY} : settings.lists_.contains(key) ? key : Argument{ };

                    continue; // Skip the rest
                }

                if (auto [pos, success] = key_value_arguments.try_emplace(key, Argument{{ }, Argument::VALUE});
                    !success)
                    pos->second.append(Argument{{ }, Argument::VALUE});
                key = { };
            }

            if (!no_more_key_value && argvi.starts_with("-"))
                key = {{argvi}, Argument::KEY};
            else
                positional_arguments.emplace_back(Argument{{argvi}, Argument::POSITIONAL});

            if (argvi == "--")
                no_more_key_value = true;
        }

        if (key)
        {
            if (key.type() == Argument::KEY)
            {
                if (auto [pos, success] = key_value_arguments.try_emplace(key, Argument{{ }, Argument::VALUE});
                    !success)
                    pos->second.append(Argument{{ }, Argument::VALUE});
            }
            else
            {
                key.type_ = Argument::POSITIONAL;
                positional_arguments.emplace_back(std::move(key));
            }
        }

        return {std::move(filename), std::move(key_value_arguments), std::move(positional_arguments)};
    }

    Arguments::operator bool() const { return Error.empty(); }

    const decltype(Arguments::optional_)::mapped_type& Arguments::operator[](const decltype(optional_)::key_type& option) const
    {
        return optional_.at(option);
    }

    decltype(Arguments::positional_)::const_reference Arguments::operator[](decltype(positional_)::size_type position) const
    {
        return positional_.at(position);
    }

    bool Arguments::contains(const Argument& option) const { return optional_.contains(option); }

    bool Arguments::contains(const char* option) const { return contains(Argument{option}); }

    const decltype(Arguments::filename_)& Arguments::filename() const { return filename_; }

    const decltype(Arguments::optional_)& Arguments::optional() const { return optional_; }

    const decltype(Arguments::positional_)& Arguments::positional() const { return positional_; }

    const decltype(Arguments::Error)& Arguments::what() { return Error; }



    Argument::Argument(decltype(values_) values, decltype(type_) type) :
        type_(type), values_(std::move(values)) { }

    Argument::Argument(std::string value) : type_{STRING}, values_{std::move(value)} { }

    Argument::Argument(const char* value) : type_{STRING}, values_{value} { }

    bool Argument::operator<(const Argument& other) const { return values_ < other.values_; }

    Argument::operator bool() const { return !values_.empty(); }

    Argument::operator std::string() const
    {
        std::string result;
        for (size_t i = 0; i < values_.size();)
        {
            result += values_[i];
            result += ++i == values_.size() ? "" : " ";
        }
        return std::move(result);
    }

    bool Argument::empty() const { return values_.empty(); }

    size_t Argument::count() const { return values_.size(); }

    decltype(Argument::type_) Argument::type() const { return type_; }

    decltype(Argument::values_)::const_reference Argument::first() const { return values_.front(); }

    decltype(Argument::values_)::const_reference Argument::last() const { return values_.back(); }

    const decltype(Argument::values_)& Argument::all() const { return values_; }

    Argument& Argument::append(Argument other)
    {
        for (auto& v : other.values_)
            values_.emplace_back(std::move(v));
        return *this;
    }

    Argument& Argument::remove_last()
    {
        values_.pop_back();
        return *this;
    }


    Settings& Settings::flag(Argument arg) &
    {
        if (lists_.contains(arg))
            throw std::runtime_error(std::string(arg) + " was already defined as a LIST type.");
        flags_.insert(std::move(arg));
        return *this;
    }

    Settings&& Settings::flag(Argument arg) && { return std::move(flag(std::move(arg))); }

    Settings& Settings::list(Argument arg) &
    {
        if (flags_.contains(arg))
            throw std::runtime_error(std::string(arg) + " was already defined as a FLAG type.");
        lists_.insert(std::move(arg));
        return *this;
    }

    Settings&& Settings::list(Argument arg) && { return std::move(list(std::move(arg))); }
}
