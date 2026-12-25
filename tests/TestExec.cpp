//
// Created by jim on 25 Dec 2026.
//

#include <cppscript/Exec.h>
#include <cppscript/Manifest.h>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>


using namespace cs;

// Helper to drain a captured pipe, echo it so output stays visible, and close the fd
static std::string read_all_and_close(int fd, bool is_stderr = false)
{
    std::string out;
    if (fd < 0)
        return out;

    char buf[256];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0)
    {
        out.append(buf, static_cast<size_t>(n));
    }
    close(fd);

    if (!out.empty())
    {
        if (is_stderr)
            std::cerr << "\033[33m[stderr]\033[0m " << out;
        else
            std::cout << "\033[36m[stdout]\033[0m " << out;
    }
    return out;
}


static void test_missing_file_throws();
static void test_direct_terminal_output();
static void test_exit_codes();
static void test_capture_stdout_and_stderr();
static void test_pass_input_string();
static void test_pass_input_file_and_fd();
static void test_custom_environment();
static void test_signal_termination();


int main()
{
    std::cout << std::unitbuf;
    std::cout << "Library Name: \"" << cs::LibName() << "\"\n";
    std::cout << "Library Version: (" << cs::LibVersion() << ")\n";
    std::cout << std::endl;

    test_missing_file_throws();
    test_direct_terminal_output();
    test_exit_codes();
    test_capture_stdout_and_stderr();
    test_pass_input_string();
    test_pass_input_file_and_fd();
    test_custom_environment();
    test_signal_termination();

    std::cout << "\nAll tests passed!" << std::endl << std::endl;
    return 0;
}


#define PRINT_SUCCESS (std::cout << "\033[32m[PASS]\033[0m " << (__PRETTY_FUNCTION__) << std::endl)

void test_missing_file_throws()
{
    auto init = Exec::Init();
    assert(!init.is_runnable());

    bool threw = false;
    try
    {
        (void)init.exec();
    }
    catch (const argument_error& e)
    {
        threw = true;
        std::string msg = e.what();
        assert(msg.find("Execution Error") != std::string::npos);
        std::cout << "  Caught: " << msg << "\n";
    }
    assert(threw);
    PRINT_SUCCESS;
}

void test_direct_terminal_output()
{
    // capture_stdout / capture_stderr default to false, so child prints directly to terminal
    auto res = Exec::Init()
        .file("/bin/sh")
        .arguments({"-c", "echo '  [child] direct stdout'; echo '  [child] direct stderr' >&2"})
        .exec();

    res;

    assert(res.wait());
    assert(res.was_exec_successful());
    assert(res.exit_code() == 0);
    PRINT_SUCCESS;
}

void test_exit_codes()
{
    auto res_ok = Exec::Init()
        .file("/bin/sh")
        .arguments({"-c", "exit 0"})
        .exec();

    res_ok;

    assert(res_ok.wait());
    assert(res_ok.was_exec_successful());
    assert(res_ok.exit_code() == 0);

    auto res_fail = Exec::Init()
        .file("/bin/sh")
        .arguments({"-c", "echo '  [child] exiting with 42'; exit 42"})
        .exec();

    res_fail;

    assert(res_fail.wait());
    assert(res_fail.was_exec_successful());
    assert(res_fail.exit_code() == 42);
    PRINT_SUCCESS;
}

void test_capture_stdout_and_stderr()
{
    auto res = Exec::Init()
        .file("/bin/sh")
        .arguments({"-c", "echo 'hello out'; echo 'hello err' >&2"})
        .capture_stdout(true)
        .capture_stderr(true)
        .exec();

    std::string out = read_all_and_close(res.get_stdout(), false);
    std::string err = read_all_and_close(res.get_stderr(), true);

    assert(res.wait());
    assert(res.was_exec_successful());
    assert(res.exit_code() == 0);
    assert(out == "hello out\n");
    assert(err == "hello err\n");
    PRINT_SUCCESS;
}

void test_pass_input_string()
{
    const std::string payload = "  [stdin->cat] line 1\n  [stdin->cat] line 2\n";

    auto res = Exec::Init()
        .file("/bin/cat")
        .pass_input(payload)
        .exec();

    res;

    assert(res.wait());
    assert(res.was_exec_successful());
    assert(res.exit_code() == 0);
    PRINT_SUCCESS;
}

void test_pass_input_file_and_fd()
{
    // 1. Using FILE*
    FILE* tmp = tmpfile();
    assert(tmp != nullptr);
    const char* file_msg = "  [FILE*->cat] hello from tmpfile\n";
    fwrite(file_msg, 1, std::strlen(file_msg), tmp);
    rewind(tmp);

    auto res_file = Exec::Init()
        .file("/bin/cat")
        .pass_input(tmp)
        .exec();

    res_file;

    assert(res_file.wait());
    assert(res_file.exit_code() == 0);
    fclose(tmp);

    // 2. Using raw pipe fd
    int pfd[2];
    assert(pipe(pfd) == 0);
    const char* fd_msg = "  [fd->cat] hello from raw pipe\n";
    write(pfd[1], fd_msg, std::strlen(fd_msg));
    close(pfd[1]);

    auto res_fd = Exec::Init()
        .file("/bin/cat")
        .pass_input(pfd[0])
        .exec();

    res_fd;

    assert(res_fd.wait());
    assert(res_fd.exit_code() == 0);
    PRINT_SUCCESS;
}

void test_custom_environment()
{
    // Test vector<string> environment
    auto res_vec = Exec::Init()
        .file("/bin/sh")
        .arguments({"-c", "printf '  [env vec] %s %s\\n' \"$FOO\" \"$BAR\""})
        .environment({"FOO=hello", "BAR=world"})
        .exec();

    res_vec;

    assert(res_vec.wait());
    assert(res_vec.exit_code() == 0);

    // Test char** environment
    char e1[] = "C_VAR=from_char_ptr";
    char* custom_envp[] = {e1, nullptr};

    auto res_c = Exec::Init()
        .file("/bin/sh")
        .arguments({"-c", "printf '  [env char**] %s\\n' \"$C_VAR\""})
        .environment(custom_envp)
        .exec();

    res_c;

    assert(res_c.wait());
    assert(res_c.exit_code() == 0);
    PRINT_SUCCESS;
}

void test_signal_termination()
{
    auto res = Exec::Init()
        .file("/bin/sh")
        .arguments({"-c", "echo '  [child] terminating via SIGKILL'; kill -9 $$"})
        .exec();

    res;

    assert(res.wait());
    assert(!res.was_exec_successful());
    PRINT_SUCCESS;
}
