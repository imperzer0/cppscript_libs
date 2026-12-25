//
// Created by jim on 25 Dec 2026.
//

#include <cppscript/Args.h>
#include <cppscript/Manifest.h>

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>


using namespace cppscript;

// Helper to invoke Arguments::parse with a clean initializer list
static Arguments run_parse(const std::vector<std::string>& raw_args, Settings settings = { })
{
    std::vector<char*> argv;
    argv.reserve(raw_args.size());
    for (const auto& s : raw_args)
    {
        argv.push_back(const_cast<char*>(s.c_str()));
    }
    return Arguments::Parse(static_cast<int>(argv.size()), argv.data(), std::move(settings));
}


static void test_error_on_empty_argc();
static void test_program_name_only();
static void test_positional_arguments();
static void test_key_value_and_repeated_keys();
static void test_valueless_flags_mid_and_trailing();
static void test_mixed_arguments_and_mutation();
static void test_out_of_range_exceptions();
static void test_explicit_flag_does_not_swallow_positional();
static void test_explicit_greedy_list();
static void test_conflicting_settings_throw();
static void test_repeated_explicit_flags();


int main()
{
    std::cout << "Library Name: \"" << LibName() << "\"\n";
    std::cout << "Library Version: (" << LibVersion() << ")\n";
    std::cout << std::endl;

    test_error_on_empty_argc();
    test_program_name_only();
    test_positional_arguments();
    test_key_value_and_repeated_keys();
    test_valueless_flags_mid_and_trailing();
    test_mixed_arguments_and_mutation();
    test_out_of_range_exceptions();
    test_explicit_flag_does_not_swallow_positional();
    test_explicit_greedy_list();
    test_conflicting_settings_throw();
    test_repeated_explicit_flags();

    std::cout << "\nAll tests passed!\n";
    return 0;
}


#define PRINT_SUCCESS (std::cout << "\033[32m[PASS]\033[0m " << (__PRETTY_FUNCTION__) << std::endl)

void test_error_on_empty_argc()
{
    Arguments args = Arguments::Parse(0, nullptr);
    assert(!args);
    assert(!args.what().empty());
    PRINT_SUCCESS;
}

void test_program_name_only()
{
    auto args = run_parse({"./cppscript"});
    assert(args);
    assert(args.filename() == "./cppscript");
    assert(args.key_value().size() == 0);
    assert(args.positional().size() == 0);
    PRINT_SUCCESS;
}

void test_positional_arguments()
{
    auto args = run_parse({"./cppscript", "build", "src/main.cpp", "release"});
    assert(args);
    assert(args.key_value().size() == 0);
    assert(args.positional().size() == 3);

    assert(args[0].first() == "build");
    assert(args[1].first() == "src/main.cpp");
    assert(args[2].last() == "release");
    assert(args[0].type() == Argument::POSITIONAL);
    assert(args[1].type() == Argument::POSITIONAL);
    assert(args[2].type() == Argument::POSITIONAL);
    PRINT_SUCCESS;
}

void test_key_value_and_repeated_keys()
{
    auto args = run_parse({
        "./cppscript",
        "--tag",
        "alpha",
        "-o",
        "out.bin",
        "--tag",
        "beta",
        "--tag",
        "gamma"
    });

    assert(args);
    assert(args.key_value().size() == 2);
    assert(args.positional().size() == 0);

    // Single value key
    Argument out = args["-o"];
    assert(out);
    assert(out.size() == 1);
    assert(out.first() == "out.bin");
    assert(out.type() == Argument::VALUE);

    // Repeated key stored as list
    Argument tags = args["--tag"];
    assert(tags);
    assert(tags.size() == 3);
    assert(tags.first() == "alpha");
    assert(tags.last() == "gamma");

    std::vector<std::string> expected = {"alpha", "beta", "gamma"};
    assert(tags.all() == expected);
    PRINT_SUCCESS;
}

void test_valueless_flags_mid_and_trailing()
{
    auto args = run_parse({
        "./cppscript",
        "--verbose",
        "-o",
        "app.exe",
        "--dry-run"
    });

    assert(args);
    assert(args.key_value().size() == 3);
    assert(args.positional().size() == 0);

    // Mid-command valueless flag (--verbose followed immediately by -o)
    Argument verbose = args["--verbose"];
    assert(verbose.empty());
    assert(!verbose); // operator bool() checks !values_.empty()
    assert(verbose.size() == 0);

    // Valued flag in between
    assert(args["-o"].first() == "app.exe");

    // Trailing valueless flag (--dry-run at the very end)
    Argument dry_run = args["--dry-run"];
    assert(dry_run.empty());
    assert(dry_run.size() == 0);
    PRINT_SUCCESS;
}

void test_mixed_arguments_and_mutation()
{
    auto args = run_parse({
        "./cppscript",
        "input.txt",
        "--include",
        "/usr/include",
        "output.txt",
        "--include",
        "/opt/include",
        "-v"
    });

    assert(args);
    assert(args.positional().size() == 2);
    assert(args[0].first() == "input.txt");
    assert(args[1].first() == "output.txt");

    Argument inc = args["--include"];
    assert(inc.size() == 2);

    // Test append and remove_last on returned copy
    inc.append(Argument("/local/include"));
    assert(inc.size() == 3);
    assert(inc.last() == "/local/include");

    inc.remove_last();
    assert(inc.size() == 2);
    assert(inc.last() == "/opt/include");
    PRINT_SUCCESS;
}

void test_out_of_range_exceptions()
{
    auto args = run_parse({"./cppscript", "only_pos"});
    assert(args);

    bool threw_key = false;
    try
    {
        (void)args["--nonexistent"];
    }
    catch (const std::out_of_range&)
    {
        threw_key = true;
    }
    assert(threw_key);

    bool threw_pos = false;
    try
    {
        (void)args[11];
    }
    catch (const std::out_of_range&)
    {
        threw_pos = true;
    }
    assert(threw_pos);
    PRINT_SUCCESS;
}


void test_explicit_flag_does_not_swallow_positional()
{
    // Without Settings, "--verbose" would swallow "main.cpp" as its value.
    // With Settings::flag, "main.cpp" stays positional!
    auto args = run_parse({
                              "cppscript",
                              "--verbose",
                              "main.cpp",
                              "-d"
                          }, Settings().flag("--verbose").flag("-d"));

    assert(args);
    assert(args.positional().size() == 1);
    assert(args[0].first() == "main.cpp");

    assert(args.key_value().contains("--verbose"));
    assert(args["--verbose"].empty());

    assert(args.key_value().contains("-d"));
    assert(args["-d"].empty());
    PRINT_SUCCESS;
}

void test_explicit_greedy_list()
{
    auto args = run_parse({
                              "cppscript",
                              "--files",
                              "a.cpp",
                              "b.cpp",
                              "c.cpp",
                              "--verbose",
                              "--files",
                              "d.cpp"
                          }, Settings().list("--files").flag("--verbose"));

    assert(args);
    assert(args.positional().empty());

    Argument files = args["--files"];
    assert(files.size() == 4);
    assert(files.first() == "a.cpp");
    assert(files.last() == "d.cpp");
    assert(std::string(files) == "a.cpp b.cpp c.cpp d.cpp");
    assert(files == "a.cpp b.cpp c.cpp d.cpp");

    assert(args.key_value().contains("--verbose"));
    assert(args["--verbose"].empty());
    PRINT_SUCCESS;
}

static void test_conflicting_settings_throw()
{
    Settings s1;
    s1.flag("--mode");

    bool threw = false;
    try
    {
        s1.list("--mode");
    }
    catch (const std::runtime_error&)
    {
        threw = true;
    }
    assert(threw);

    Settings s2;
    s2.list("--mode");

    threw = false;
    try
    {
        s2.flag("--mode");
    }
    catch (const std::runtime_error&)
    {
        threw = true;
    }
    assert(threw);

    PRINT_SUCCESS;
}

void test_repeated_explicit_flags()
{
    auto args = run_parse({
                              "cppscript",
                              "-v",
                              "-v",
                              "main.cpp",
                              "-v"
                          }, Settings().flag("-v"));

    assert(args);
    assert(args.key_value().size() == 1);
    assert(args.positional().size() == 1);
    assert(args[0] == "main.cpp");

    // Repeated explicit flags should exist once in key_value_ with an empty value list
    assert(args.key_value().contains("-v"));
    assert(args["-v"].empty());
    assert(args["-v"].size() == 0);

    PRINT_SUCCESS;
}
