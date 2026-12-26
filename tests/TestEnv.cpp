//
// Created by jim on 26 Dec 2026.
//
//
// Created by jim on 25 Dec 2026.
//

#include <cppscript/Env.h>
#include <cppscript/Manifest.h>

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>


using namespace cs;

// Helper to invoke Arguments::parse with a clean initializer list
static Environment run_parse(const std::vector<std::string>& raw_env)
{
    std::vector<char*> envp;
    envp.reserve(raw_env.size());
    for (const auto& s : raw_env)
        envp.push_back(const_cast<char*>(s.c_str()));
    return std::move(Environment::Parse(envp));
}


static void test_error_on_empty_envp();
static void test_key_value_and_repeated_keys();
static void test_valueless_flags_mid_and_trailing();
static void test_mixed_arguments_and_mutation();
static void test_out_of_range_exception();


int main()
{
    std::cout << "Library Name: \"" << LibName() << "\"\n";
    std::cout << "Library Version: (" << LibVersion() << ")\n";
    std::cout << std::endl;

    test_error_on_empty_envp();
    test_key_value_and_repeated_keys();
    test_valueless_flags_mid_and_trailing();
    test_mixed_arguments_and_mutation();
    test_out_of_range_exception();

    std::cout << "\nAll tests passed!\n";
    return 0;
}


#define PRINT_SUCCESS (std::cout << "\033[32m[PASS]\033[0m " << (__PRETTY_FUNCTION__) << std::endl)

void test_error_on_empty_envp()
{
    auto env = Environment::Parse(nullptr);
    assert(!env);
    assert(env.map().empty());
    PRINT_SUCCESS;
}

void test_key_value_and_repeated_keys()
{
    auto env = run_parse({
        "Key=Val",
        "Key=Val2",
        "A=Alpha",
        "B=Beta",
        "Key=Val3",
        "C=Gamma",
        "D=Delta"
    });

    assert(env);
    assert(env.map().size() == 5);

    // Single value key
    auto alpha = env["A"];
    assert(alpha);
    assert(alpha.count() == 1);
    assert(alpha.first() == "Alpha");
    std::cout << "  [] A=Alpha." << std::endl;

    // Repeated key stored as list
    auto keys = env["Key"];
    assert(keys);
    assert(keys.count() == 3);
    assert(keys.first() == "Val");
    assert(keys.last() == "Val3");
    std::cout << "  [] Key=Val,Val2,Val3." << std::endl;

    std::vector<std::string> expected = {"Val", "Val2", "Val3"};
    assert(keys.all() == expected);
    PRINT_SUCCESS;
}

void test_valueless_flags_mid_and_trailing()
{
    auto env = run_parse({
        "Verbose",
        "B=Beta",
        "Valueless="
    });

    assert(env);
    assert(env.map().size() == 3);

    auto verbose = env["Verbose"];
    assert(verbose.empty());
    assert(!verbose); // operator bool() checks !values_.empty()
    assert(verbose.count() == 0);

    // Valued flag in between
    assert(env["B"].first() == "Beta");

    auto valueless = env["Valueless"];
    assert(!valueless.empty());
    assert(valueless.count() == 1);
    assert(valueless.first() == "");
    PRINT_SUCCESS;
}

void test_mixed_arguments_and_mutation()
{
    auto env = run_parse({
        "Include=/usr/include",
        "Verbose",
        "Include=/opt/include",
        "Include=/opt/include/all"
    });

    assert(env);
    assert(env.map().size() == 2);

    auto inc = env["Include"];
    assert(inc.count() == 3);
    assert(inc.last() == "/opt/include/all");

    // Test append and remove_last on returned copy
    inc.append("/local/include");
    assert(inc.count() == 4);
    assert(inc.last() == "/local/include");

    // Test remove_last()
    inc.remove_last();
    assert(inc.count() == 3);
    assert(inc.last() == "/opt/include/all");
    PRINT_SUCCESS;
}

void test_out_of_range_exception()
{
    auto env = run_parse({"ARG1=val", "Arg2=VAL"});
    assert(env);

    bool threw_key = false;
    try
    {
        (void)env["nonexistent"];
    }
    catch (const std::out_of_range&)
    {
        threw_key = true;
    }
    assert(threw_key);
    PRINT_SUCCESS;
}
