#ifndef CPPSCRIPT_ARGS_H
#define CPPSCRIPT_ARGS_H

#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace cs::Args
{
    enum class Mode { Short, Long, LongOnly };

    enum class Status : int { End = -1, Valid = 0, Unknown = '?', MissingValue = ':' };

    struct OptionResult
    {
        Status status = Status::End;
        int short_name = -1;
        std::string_view long_name = { };
        std::optional<std::string_view> value = std::nullopt;

        explicit operator bool() const;
        [[nodiscard]] bool unknown() const noexcept;
        [[nodiscard]] bool missing_value() const noexcept;

        bool operator==(std::string_view long_name) const;
        bool operator==(char short_name) const;

        operator std::string_view() const;

    private:
        friend class Parser;

        std::optional<std::string_view> raw = std::nullopt;
    };

    struct Arg
    {
        enum class Policy : int { None = 0, Required, Optional };

        char short_name = 0;
        std::string long_name = { };
        Policy policy = Policy::None;

        Arg(char short_name, std::string long_name = { }, Policy policy = Policy::None);
        Arg(std::string long_name, Policy policy = Policy::None);
    };

    class Parser
    {
        Mode mode_;
        int argc_ = 0;
        char** argv_ = nullptr;
        std::string short_opts_ = ":";
        std::vector<Arg> specs_ = { };


        // Lookahead & lazy initialization state
        bool prepared_ = false;
        std::optional<OptionResult> buffered_ = std::nullopt;


        void prepare();

        std::optional<OptionResult> fetch_next();

    public:
        class Iterator
        {
            Parser* parser_ = nullptr;
            OptionResult current_ = { };

        public:
            using iterator_concept = std::input_iterator_tag;
            using value_type = OptionResult;
            using difference_type = std::ptrdiff_t;

            Iterator();
            explicit Iterator(Parser* parser);

            [[nodiscard]] const OptionResult& operator*() const noexcept;
            [[nodiscard]] const OptionResult* operator->() const noexcept;

            Iterator& operator++();
            void operator++(int);

            [[nodiscard]] bool operator==(std::default_sentinel_t) const;
        };

        Parser() = delete;
        Parser(Mode mode);
        Parser(int argc, char** argv, Mode mode);

        Parser& add(Arg arg) &;
        Parser add(Arg arg) &&;

        Parser& bind(int argc, char* argv[]) &;
        Parser bind(int argc, char* argv[]) &&;

        bool has_next();
        OptionResult next();

        [[nodiscard]] Iterator begin();
        [[nodiscard]] std::default_sentinel_t end() const noexcept;

        [[nodiscard]] std::span<char*> positional() const;
    };

    Parser Short();
    Parser Short(int argc, char** argv);

    Parser Long();
    Parser Long(int argc, char** argv);

    Parser LongOnly();
    Parser LongOnly(int argc, char** argv);
}

std::ostream& operator<<(std::ostream& os, const cs::Args::OptionResult& res);

#endif //CPPSCRIPT_ARGS_H
