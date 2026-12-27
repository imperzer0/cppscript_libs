#ifndef CPPSCRIPT_ARGS_H
#define CPPSCRIPT_ARGS_H
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Args.h"

namespace cs
{
    class Argument
    {
        friend class Arguments;

    public:
        typedef enum : int { STRING = 0, POSITIONAL, KEY, VALUE } Type;

    private:
        // Argument type
        Type type_ = { };

        // String value
        std::vector<std::string> values_ = { };

        Argument(decltype(values_) values, decltype(type_) type);

    public:
        Argument() = default;

        Argument(std::string value);
        Argument(const char* value);

        Argument(const Argument&) = default;
        Argument& operator=(const Argument&) = default;

        Argument(Argument&&) = default;
        Argument& operator=(Argument&&) = default;

        ~Argument() = default;

        // Required for std::map
        bool operator<(const Argument& other) const;

        // Is this argument not empty?
        explicit operator bool() const;

        operator std::string() const;

        // Is this argument empty?
        [[nodiscard]] bool empty() const;

        // Amount of arguments
        [[nodiscard]] size_t count() const;

        // Argument type
        [[nodiscard]] decltype(type_) type() const;

        // First argument
        [[nodiscard]] decltype(Argument::values_)::const_reference first() const;

        // Last argument
        [[nodiscard]] decltype(Argument::values_)::const_reference last() const;

        // All arguments
        [[nodiscard]] const decltype(values_)& all() const;

        // Append argument to the list
        Argument& append(Argument other);

        // Remove last argument from the list
        //  *Does not return that element. If you need it - obtain it by calling .last()
        Argument& remove_last();
    };

    class Settings
    {
        friend class Arguments;

        // Key-value arguments that are expected to be flags (have to value)
        // "--" should be treated as a flag - we shouldn't expect values for the separator
        std::set<Argument> flags_ = {"--"};
        std::set<Argument> lists_ = { };

    public:
        Settings() = default;

        // Key-value arguments that are expected to be flags (have to value)
        Settings& flag(Argument arg) &;
        Settings&& flag(Argument arg) &&;
        // Key-value arguments that are expected to be lists (have multiple values)
        // They will keep gaining values until another argument is found
        Settings& list(Argument arg) &;
        Settings&& list(Argument arg) &&;
    };

    class Arguments
    {
        friend class Argument;

        Argument filename_ = { };
        // Key -> {Values...} arguments
        std::map<Argument, Argument> optional_ = { };
        // Positional arguments ( argv[N] )
        std::vector<Argument> positional_ = { };

        // Error message
        std::string Error = { };

        Arguments() = default;
        Arguments(
                Argument filename,
                std::map<Argument, Argument> key_value_arguments,
                std::vector<Argument> positional_arguments
            );

    public:
        static Arguments Parse(int argc, char* argv[], const Settings& settings = { });


        Arguments(const Arguments&) = default;
        Arguments& operator=(const Arguments&) = default;

        Arguments(Arguments&&) = default;
        Arguments& operator=(Arguments&&) = default;

        ~Arguments() = default;

        // Validates parsing state
        explicit operator bool() const;

        // Return key-value argument's value
        const decltype(optional_)::mapped_type& operator[](const decltype(optional_)::key_type& option) const;

        // Returns a positional argument
        decltype(positional_)::const_reference operator[](decltype(positional_)::size_type position) const;

        // Returns true if the item is found
        [[nodiscard]] bool contains(const Argument& option) const;
        [[nodiscard]] bool contains(const char* option) const;

        // Application Filename ( argv[0] )
        [[nodiscard]] const decltype(filename_)& filename() const;

        // Key -> { Values... }
        [[nodiscard]] const decltype(optional_)& optional() const;

        // Positional Arguments ( argv[N] )
        [[nodiscard]] const decltype(positional_)& positional() const;

        // Get error message
        const decltype(Error)& what();
    };
}

#endif //CPPSCRIPT_ARGS_H
