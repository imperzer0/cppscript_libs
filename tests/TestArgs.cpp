//
// Created by jim on 25 Dec 2026.
//
#undef NDEBUG

#include <cppscript/Args.h>
#include <cppscript/Manifest.h>

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

using namespace cs::Args;

// Owns mutable strings and char* array so getopt permutation and string_views stay valid
struct ArgvContext
{
    std::vector<std::string> storage;
    std::vector<char*> argv;

    explicit ArgvContext(std::vector<std::string> raw_args) : storage(std::move(raw_args))
    {
        argv.reserve(storage.size());
        for (auto& s : storage)
            argv.push_back(s.data());
    }

    int argc() const noexcept { return static_cast<int>(argv.size()); }
    char** data() noexcept { return argv.data(); }
};

void test_empty_and_null_argv();
void test_program_name_only();
void test_short_options_and_bundling();
void test_long_options_and_equals_syntax();
void test_long_only_mode();
void test_long_only_option_without_short_char();
void test_optional_argument_policy();
void test_positional_permutation_and_double_dash();
void test_unknown_and_missing_value_errors();
void test_multiple_has_next_calls_and_parser_reassignment();
void test_range_based_for_loop_lvalue_and_rvalue();
void test_option_result_string_conversion();
void test_ostream();


int main()
{
    std::cout << "Library Name: \"" << cs::LibName() << "\"\n";
    std::cout << "Library Version: (" << cs::LibVersion() << ")\n";
    std::cout << std::endl;

    test_empty_and_null_argv();
    test_program_name_only();
    test_short_options_and_bundling();
    test_long_options_and_equals_syntax();
    test_long_only_mode();
    test_long_only_option_without_short_char();
    test_optional_argument_policy();
    test_positional_permutation_and_double_dash();
    test_unknown_and_missing_value_errors();
    test_multiple_has_next_calls_and_parser_reassignment();
    test_range_based_for_loop_lvalue_and_rvalue();
    test_option_result_string_conversion();
    test_ostream();

    std::cout << "\nAll tests passed!\n";
    return 0;
}

#define PRINT_SUCCESS (std::cout << "\033[32m[PASS]\033[0m " << (__PRETTY_FUNCTION__) << std::endl)

void test_empty_and_null_argv()
{
    auto p1 = Short(0, nullptr);
    assert(!p1.has_next());
    assert(!p1.next());
    assert(p1.positional().empty());

    auto p2 = Long(0, nullptr);
    assert(!p2.has_next());
    assert(!p2.next());
    assert(p2.positional().empty());


    auto p3 = LongOnly(0, nullptr);
    assert(!p3.has_next());
    assert(!p3.next());
    assert(p3.positional().empty());

    ArgvContext ctx({ });

    auto p4 = Short(ctx.argc(), ctx.data());
    assert(!p4.has_next());
    assert(p4.positional().empty());

    auto p5 = Long(ctx.argc(), ctx.data());
    assert(!p5.has_next());
    assert(p5.positional().empty());

    auto p6 = LongOnly(ctx.argc(), ctx.data());
    assert(!p6.has_next());
    assert(p6.positional().empty());

    PRINT_SUCCESS;
}

void test_program_name_only()
{
    ArgvContext ctx({"./cppscript"});
    auto parser = Long(ctx.argc(), ctx.data())
        .add({'v', "verbose"});

    assert(!parser.has_next());
    assert(parser.positional().empty());
    PRINT_SUCCESS;
}

void test_short_options_and_bundling()
{
    // Bundled short flags (-vf) where -f requires an argument
    ArgvContext ctx({"./cppscript", "-v", "-f", "config.toml", "-ab", "out.bin"});
    auto parser = Short(ctx.argc(), ctx.data())
                  .add({'v'})
                  .add({'f', { }, Arg::Policy::Required})
                  .add({'a'})
                  .add({'b', { }, Arg::Policy::Required});

    std::vector<OptionResult> results;
    while (parser.has_next())
        results.push_back(parser.next());

    assert(results.size() == 4);

    assert(results[0] == 'v');
    assert(!results[0].value.has_value());

    assert(results[1] == 'f');
    assert(results[1].value.has_value());
    assert(*results[1].value == "config.toml");

    assert(results[2] == 'a');
    assert(!results[2].value.has_value());

    assert(results[3] == 'b');
    assert(*results[3].value == "out.bin");

    assert(parser.positional().empty());
    PRINT_SUCCESS;
}

void test_long_options_and_equals_syntax()
{
    ArgvContext ctx({
        "./cppscript",
        "--verbose",
        "--output=app.exe",
        "-o",
        "second.exe"
    });

    auto parser = Long(ctx.argc(), ctx.data())
                  .add({'v', "verbose"})
                  .add({'o', "output", Arg::Policy::Required});

    assert(parser.has_next());
    auto r1 = parser.next();
    assert(r1 == "verbose");
    assert(r1 == 'v');
    assert(!r1.value.has_value());

    assert(parser.has_next());
    auto r2 = parser.next();
    assert(r2 == "output");
    assert(r2 == 'o');
    assert(r2.value.has_value());
    assert(*r2.value == "app.exe");

    // Matched via short flag '-o', should still match both 'o' and "output"
    assert(parser.has_next());
    auto r3 = parser.next();
    assert(r3 == 'o');
    assert(r3 == "output");
    assert(r3.value.has_value());
    assert(*r3.value == "second.exe");

    assert(!parser.has_next());
    PRINT_SUCCESS;
}

void test_long_only_mode()
{
    // Single-dash long options (-verbose, -output=file.txt) supported via getopt_long_only
    ArgvContext ctx({"./cppscript", "-verbose", "-output=file.txt"});
    auto parser = LongOnly(ctx.argc(), ctx.data())
                  .add({'v', "verbose"})
                  .add({'o', "output", Arg::Policy::Required});

    auto r1 = parser.next();
    assert(r1);
    assert(r1 == "verbose");
    assert(r1 == 'v');

    auto r2 = parser.next();
    assert(r2);
    assert(r2 == "output");
    assert(r2.value.has_value());
    assert(*r2.value == "file.txt");

    assert(!parser.has_next());
    PRINT_SUCCESS;
}

void test_long_only_option_without_short_char()
{
    // Tests ID >= 256 path (no short_name)
    ArgvContext ctx({"./cppscript", "--threads", "8", "--dry-run"});
    auto parser = Long(ctx.argc(), ctx.data())
                  .add({"threads", Arg::Policy::Required})
                  .add({"dry-run"});

    auto r1 = parser.next();
    assert(r1);
    assert(!r1.unknown());
    assert(!r1.missing_value());
    assert(r1 == "threads");
    assert(r1.value.has_value());
    assert(*r1.value == "8");

    auto r2 = parser.next();
    assert(r2);
    assert(r2 == "dry-run");
    assert(!r2.value.has_value());

    assert(!parser.has_next());
    PRINT_SUCCESS;
}

void test_optional_argument_policy()
{
    // GNU getopt requires attached value (-cvalue or --color=always) for optional_argument
    ArgvContext ctx({"./cppscript", "--color", "--color=always", "-cauto"});
    auto parser = Long(ctx.argc(), ctx.data())
        .add({'c', "color", Arg::Policy::Optional});

    auto r1 = parser.next();
    assert(r1 == "color");
    assert(!r1.value.has_value());

    auto r2 = parser.next();
    assert(r2 == "color");
    assert(r2.value.has_value());
    assert(*r2.value == "always");

    auto r3 = parser.next();
    assert(r3 == 'c');
    assert(r3.value.has_value());
    assert(*r3.value == "auto");

    assert(!parser.has_next());
    PRINT_SUCCESS;
}

void test_positional_permutation_and_double_dash()
{
    // "input.txt" is permuted after flags; "--" forces "--not-a-flag" to stay positional
    ArgvContext ctx({
        "./cppscript",
        "input.txt",
        "-v",
        "--",
        "--not-a-flag",
        "output.txt"
    });

    auto parser = Long(ctx.argc(), ctx.data())
        .add({'v', "verbose"});

    assert(parser.has_next());
    auto r1 = parser.next();
    assert(r1 == 'v');
    assert(!parser.has_next());

    auto pos = parser.positional();
    assert(pos.size() == 3);
    assert(std::string_view(pos[0]) == "input.txt");
    assert(std::string_view(pos[1]) == "--not-a-flag");
    assert(std::string_view(pos[2]) == "output.txt");
    PRINT_SUCCESS;
}

void test_unknown_and_missing_value_errors()
{
    // Unknown flag '--bogus', followed by '-o' with missing required value
    ArgvContext ctx({"./cppscript", "--bogus", "-o"});
    auto parser = Long(ctx.argc(), ctx.data())
        .add({'o', "output", Arg::Policy::Required});

    auto r1 = parser.next();
    assert(r1);
    assert(r1.unknown());
    assert(!r1.missing_value());
    assert(!(r1 == ""));
    assert(!(r1 == "output"));

    auto r2 = parser.next();
    assert(r2);
    assert(r2.missing_value());
    assert(!r2.unknown());
    assert(!(r2 == ""));
    assert(!(r2 == 'o'));

    assert(!parser.has_next());
    PRINT_SUCCESS;
}

void test_multiple_has_next_calls_and_parser_reassignment()
{
    ArgvContext ctx1({"./cppscript", "-v"});
    auto parser = Long(ctx1.argc(), ctx1.data())
                  .add({'v', "verbose"})
                  .add({'n', "name", Arg::Policy::Required});

    // Multiple has_next() calls must not advance past '-v'
    assert(parser.has_next());
    assert(parser.has_next());
    assert(parser.has_next());
    assert(parser.next() == 'v');
    assert(!parser.has_next());

    // Rebind the same parser to a new argv
    ArgvContext ctx2({"./cppscript", "--name", "cppscript"});
    parser.bind(ctx2.argc(), ctx2.data());

    assert(parser.has_next());
    auto r = parser.next();
    assert(r == "name");
    assert(r.value.has_value());
    assert(*r.value == "cppscript");
    assert(!parser.has_next());
    PRINT_SUCCESS;
}

void test_range_based_for_loop_lvalue_and_rvalue()
{
    // 1. Lvalue range-based for loop
    ArgvContext ctx1({"./cppscript", "-a", "--beta=42", "pos1"});
    auto parser = Long(ctx1.argc(), ctx1.data())
                  .add({'a', "alpha"})
                  .add({'b', "beta", Arg::Policy::Required});

    std::vector<std::string_view> seen;
    for (const auto& arg : parser)
    {
        seen.push_back(arg.long_name);
        if (arg == "beta")
            assert(arg.value.has_value() && *arg.value == "42");
    }
    assert(seen.size() == 2);
    assert(seen[0] == "alpha");
    assert(seen[1] == "beta");
    assert(parser.positional().size() == 1);
    assert(std::string_view(parser.positional()[0]) == "pos1");

    // 2. Chained temporary (rvalue) range-based for loop
    ArgvContext ctx2({"./cppscript", "--beta", "99"});
    int count = 0;
    for (const auto& arg : Long(ctx2.argc(), ctx2.data()).add({'b', "beta", Arg::Policy::Required}))
    {
        assert(arg == "beta");
        assert(*arg.value == "99");
        ++count;
    }
    assert(count == 1);
    PRINT_SUCCESS;
}

void test_option_result_string_conversion()
{
    // 1. Valid options: short-only, long-only, short+long without value, short+long with value, long-only with value
    {
        ArgvContext ctx({
            "./cppscript",
            "-v",
            "--dry-run",
            "-f",
            "-o",
            "out.bin",
            "--threads=8"
        });

        auto parser = Long(ctx.argc(), ctx.data())
                      .add({'v'})
                      .add({"dry-run"})
                      .add({'f', "force"})
                      .add({'o', "output", Arg::Policy::Required})
                      .add({"threads", Arg::Policy::Required});

        auto r_short_only = parser.next();
        assert(std::string(r_short_only) == "-v");

        auto r_long_only = parser.next();
        assert(std::string(r_long_only) == "--dry-run");

        auto r_both_flag = parser.next();
        assert(std::string(r_both_flag) == "-f");

        auto r_both_val = parser.next();
        assert(std::string(r_both_val) == "-o");

        auto r_long_val = parser.next();
        assert(std::string(r_long_val) == "--threads=8");
    }

    // 2. Error results: unknown short, unknown long, unknown long with '=', missing value (short+long & long-only)
    {
        ArgvContext ctx({
            "./cppscript",
            "-x",
            "--bogus",
            "--bogus=42",
            "--threads",
            "-o",
            "-o"
        });

        auto parser = Long(ctx.argc(), ctx.data())
                      .add({'o', "output", Arg::Policy::Required})
                      .add({"threads", Arg::Policy::Required});

        auto r_unk_short = parser.next();
        assert(r_unk_short.unknown());
        assert(std::string(r_unk_short) == "-x");

        auto r_unk_long = parser.next();
        assert(r_unk_long.unknown());
        assert(std::string(r_unk_long) == "--bogus");

        auto r_unk_long_val = parser.next();
        assert(r_unk_long_val.unknown());
        assert(std::string(r_unk_long_val) == "--bogus=42");

        auto r_false_positive = parser.next();
        assert(!r_false_positive.missing_value());
        assert(std::string(r_false_positive) == "--threads");
        assert(r_false_positive.value.value() == "-o");

        auto r_miss = parser.next();
        assert(r_miss.missing_value());
        assert(std::string(r_miss) == "-o");
    }

    // 3. Error results: unknown long only, unknown long only with '=', missing value long-only
    {
        ArgvContext ctx({
            "./cppscript",
            "-x",
            "-bogus",
            "-bogus=42",
            "-threads",
            "-out",
            "-out"
        });

        auto parser = LongOnly(ctx.argc(), ctx.data())
                      .add({"out", Arg::Policy::Required})
                      .add({"threads", Arg::Policy::Required});

        auto r_unk_short = parser.next();
        assert(r_unk_short.unknown());
        assert(r_unk_short.short_name == -1);
        assert(r_unk_short.long_name == "x");
        assert(std::string(r_unk_short) == "-x");

        auto r_unk_long = parser.next();
        assert(r_unk_long.unknown());
        assert(std::string(r_unk_long) == "-bogus");

        auto r_unk_long_val = parser.next();
        assert(r_unk_long_val.unknown());
        assert(std::string(r_unk_long_val) == "-bogus=42");

        auto r_false_positive = parser.next();
        assert(!r_false_positive.missing_value());
        assert(std::string(r_false_positive) == "-threads");
        assert(r_false_positive.value.value() == "-out");

        auto r_miss = parser.next();
        assert(r_miss.missing_value());
        assert(std::string(r_miss) == "-out");

        auto r_none = parser.next();
        assert(!r_none);
    }

    // 3. Default / End sentinel result
    {
        OptionResult empty;
        assert(!empty);
        assert(std::string(empty).empty());
    }

    PRINT_SUCCESS;
}

void test_ostream()
{
    ArgvContext ctx1({"./cppscript", "-verbose", "-name", "Name"});
    auto parser = LongOnly(ctx1.argc(), ctx1.data())
                  .add({"verbose"})
                  .add({"name", Arg::Policy::Required});

    std::stringstream ss;
    assert(ss << parser.next());
    assert(ss.str() == "-verbose");

    ss.str("");
    assert(ss << parser.next());
    assert(ss.str() == "-name");

    PRINT_SUCCESS;
}
