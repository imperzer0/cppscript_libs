//
// Created by jim on 25 Dec 2026.
//

#include <getopt.h>
#include <ostream>
#include <unordered_map>

#include <cppscript/Args.h>

namespace cs::Args
{
    namespace
    {
        // Internal C-table cache tied to the active parser instance
        // Thread-local avoids header pollution while keeping zero overhead
        thread_local struct
        {
            const Parser* owner = nullptr;
            std::vector<option> c_options;
            std::unordered_map<int, size_t> id_to_spec;
        } g_table;
    }


    OptionResult::operator bool() const { return status != Status::End; }
    bool OptionResult::unknown() const noexcept { return status == Status::Unknown; }
    bool OptionResult::missing_value() const noexcept { return status == Status::MissingValue; }

    bool OptionResult::operator==(std::string_view long_name) const
    {
        return !unknown() &&
            !missing_value() &&
            !this->long_name.empty() &&
            this->long_name == long_name;
    }

    bool OptionResult::operator==(char short_name) const
    {
        return !unknown() &&
            !missing_value() &&
            this->short_name == static_cast<unsigned char>(short_name);
    }

    OptionResult::operator std::string_view() const
    {
        return raw.has_value() ? raw.value() : std::string_view{ };
    }


    Arg::Arg(char short_name, std::string long_name, Policy policy) :
        short_name(short_name), long_name(std::move(long_name)), policy(policy) { }

    Arg::Arg(std::string long_name, Policy policy) :
        long_name(std::move(long_name)), policy(policy) { }


    Parser::Parser(Mode mode) : mode_(mode) { }

    Parser::Parser(int argc, char** argv, Mode mode) :
        mode_(mode), argc_(argc), argv_(argv) { }


    Parser& Parser::add(Arg arg) &
    {
        specs_.emplace_back(std::move(arg));
        prepared_ = false;
        buffered_.reset();
        return *this;
    }

    Parser Parser::add(Arg arg) && { return std::move(add(std::move(arg))); }


    Parser& Parser::bind(int argc, char* argv[]) &
    {
        argv_ = argv;
        argc_ = argc;
        prepared_ = false;
        buffered_.reset();
        return *this;
    }

    Parser Parser::bind(int argc, char* argv[]) && { return std::move(bind(argc, argv)); }


    void Parser::prepare()
    {
        if (prepared_ && g_table.owner == this) return;

        short_opts_ = ":"; // Leading ':' suppresses stderr and returns ':' on missing arg
        g_table.owner = this;
        g_table.c_options.clear();
        g_table.id_to_spec.clear();

        int next_long_only_id = 256; // Strictly above unsigned char range (0..255)

        for (size_t i = 0; i < specs_.size(); ++i)
        {
            const auto& spec = specs_[i];
            int id = spec.short_name != 0
                     ? static_cast<unsigned char>(spec.short_name)
                     : next_long_only_id++;

            g_table.id_to_spec[id] = i;

            if (spec.short_name != 0)
            {
                short_opts_ += spec.short_name;
                if (spec.policy == Arg::Policy::Required) short_opts_ += ':';
                else if (spec.policy == Arg::Policy::Optional) short_opts_ += "::";
            }

            if (!spec.long_name.empty())
            {
                g_table.c_options.push_back({
                    spec.long_name.c_str(),
                    static_cast<int>(spec.policy),
                    nullptr,
                    id
                });
            }
        }

        // Required NULL terminator for getopt_long / getopt_long_only
        g_table.c_options.push_back({nullptr, 0, nullptr, 0});

        // Reset POSIX/GNU global state
        opterr = 0;
        optind = 1;
        prepared_ = true;
    }

    std::optional<OptionResult> Parser::fetch_next()
    {
        this->prepare();

        if (!argv_ || argc_ <= 1)
            return std::nullopt;

        int prev_optind = optind;
        int ch = -1;

        switch (mode_)
        {
            case Mode::Short:
            {
                ch = getopt(argc_, argv_, short_opts_.c_str());
                break;
            }
            case Mode::Long:
            {
                ch = getopt_long(argc_, argv_, short_opts_.c_str(), g_table.c_options.data(), nullptr);
                break;
            }
            case Mode::LongOnly:
            {
                ch = getopt_long_only(argc_, argv_, short_opts_.c_str(), g_table.c_options.data(), nullptr);
                break;
            }
        }

        // -1 means all options have been processed
        if (ch < 0)
            return std::nullopt;

        OptionResult res;

        if (prev_optind < argc_ && argv_[prev_optind] != nullptr)
            res.raw = argv_[prev_optind];

        // Error cases: '?' = unknown option, ':' = missing required argument
        if (ch == '?' || ch == ':')
        {
            res.status = ch == '?' ? Status::Unknown : Status::MissingValue;
            res.short_name = optopt != 0 ? optopt : -1;

            if (prev_optind < argc_ && argv_[prev_optind] != nullptr)
            {
                if (std::string_view token(argv_[prev_optind]);
                    token.starts_with("--"))
                {
                    token.remove_prefix(2);
                    if (auto eq = token.find('='); eq != std::string_view::npos)
                    {
                        res.long_name = token.substr(0, eq);
                        res.value = token.substr(eq + 1);
                    }
                    else res.long_name = token;
                }
                else if (optopt == 0 && token.starts_with("-"))
                {
                    token.remove_prefix(1);
                    if (auto eq = token.find('='); eq != std::string_view::npos)
                    {
                        res.long_name = token.substr(0, eq);
                        res.value = token.substr(eq + 1);
                    }
                    else res.long_name = token;
                }
                else if (ch == ':' && optopt != 0)
                {
                    if (auto it = g_table.id_to_spec.find(optopt); it != g_table.id_to_spec.end())
                        if (!specs_[it->second].long_name.empty())
                            res.long_name = specs_[it->second].long_name;
                }
            }

            return res;
        }

        res.status = Status::Valid;
        res.short_name = ch;

        if (optarg != nullptr)
            res.value = std::string_view(optarg);

        // Matched a registered option
        auto it = g_table.id_to_spec.find(ch);
        if (it != g_table.id_to_spec.end())
        {
            const auto& spec = specs_[it->second];
            if (!spec.long_name.empty())
                res.long_name = spec.long_name;

            if (spec.policy == Arg::Policy::Required)
                res.status = res.value.has_value() ? Status::Valid : Status::MissingValue;
        }

        return res;
    }

    Parser::Iterator::Iterator() = default;
    Parser::Iterator::Iterator(Parser* parser) : parser_(parser) { ++*this; }

    const OptionResult& Parser::Iterator::operator*() const noexcept { return current_; }

    const OptionResult* Parser::Iterator::operator->() const noexcept { return &current_; }

    Parser::Iterator& Parser::Iterator::operator++()
    {
        if (parser_ && parser_->has_next())
        {
            current_ = parser_->next();
        }
        else
        {
            parser_ = nullptr;
            current_ = { };
        }
        return *this;
    }

    void Parser::Iterator::operator++(int) { ++*this; }

    bool Parser::Iterator::operator==(std::default_sentinel_t) const { return parser_ == nullptr; }



    bool Parser::has_next()
    {
        if (!buffered_.has_value())
            buffered_ = fetch_next();

        return buffered_.has_value();
    }

    OptionResult Parser::next()
    {
        if (!buffered_.has_value())
            buffered_ = fetch_next();

        if (!buffered_.has_value())
            return { };

        OptionResult result = buffered_.value();
        buffered_.reset();
        return result;
    }


    Parser::Iterator Parser::begin() { return Iterator{this}; }

    std::default_sentinel_t Parser::end() const noexcept { return std::default_sentinel; }


    std::span<char*> Parser::positional() const
    {
        if (!argv_ || optind >= argc_)
            return { };
        return {argv_ + optind, static_cast<size_t>(argc_ - optind)};
    }


    Parser Short() { return {Mode::Short}; }
    Parser Short(int argc, char** argv) { return {argc, argv, Mode::Short}; }

    Parser Long() { return {Mode::Long}; }
    Parser Long(int argc, char** argv) { return {argc, argv, Mode::Long}; }

    Parser LongOnly() { return {Mode::LongOnly}; }
    Parser LongOnly(int argc, char** argv) { return {argc, argv, Mode::LongOnly}; }
}

std::ostream& operator<<(std::ostream& os, const cs::Args::OptionResult& res)
{
    return operator<<(os, static_cast<std::string_view>(res));
}
