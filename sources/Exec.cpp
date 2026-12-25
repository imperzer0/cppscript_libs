//
// Created by jim on 15 Jun 2026.
//

#include "cppscript/Exec.h"

#include <unistd.h>
#include <wait.h>


namespace cs
{
    Exec::Init::Init(Init&& init) noexcept :
        file_{std::move(init.file_)}, args_{std::move(init.args_)}, env_{std::move(init.env_)},
        stdin_fd_{init.stdin_fd_}, capture_stdout_{init.capture_stdout_}, capture_stderr_{init.capture_stderr_} { }

    Exec::Init::Init(const Init& init) = default;

    Exec::Init::Init() = default;

    class Exec::Init& Exec::Init::file(std::string file)
    {
        file_ = std::move(file);
        return *this;
    }

    class Exec::Init& Exec::Init::arguments(std::vector<std::string> args)
    {
        args_ = std::move(args);
        return *this;
    }

    class Exec::Init& Exec::Init::environment(std::vector<std::string> env)
    {
        env_ = std::move(env);
        return *this;
    }

    class Exec::Init& Exec::Init::environment(char** env)
    {
        env_c = env;
        return *this;
    }

    class Exec::Init& Exec::Init::pass_input(int stdin_fd)
    {
        stdin_fd_ = stdin_fd;
        return *this;
    }

    class Exec::Init& Exec::Init::pass_input(const FILE* stdin_file)
    {
        stdin_fd_ = stdin_file->_fileno;
        return *this;
    }

    class Exec::Init& Exec::Init::pass_input(const std::string& str)
    {
        int strpipe[2];
        if (pipe(strpipe) < 0)
            throw std::runtime_error("Could not open a pipe.");

        write(strpipe[1], str.c_str(), str.size());
        close(strpipe[1]);

        stdin_fd_ = strpipe[0];

        return *this;
    }

    class Exec::Init& Exec::Init::capture_stdout(bool capture_stdout)
    {
        capture_stdout_ = capture_stdout;
        return *this;
    }

    class Exec::Init& Exec::Init::capture_stderr(bool capture_stderr)
    {
        capture_stderr_ = capture_stderr;
        return *this;
    }

    bool Exec::Init::is_runnable() const { return !file_.empty(); }

    Exec::Result Exec::Init::exec()
    {
        if (!is_runnable())
            throw argument_error(STR(Exec), this);

        int stdout_pipe[2]{-1, -1}, stderr_pipe[2]{-1, -1};

        if (capture_stdout_)
            pipe(stdout_pipe);

        if (capture_stderr_)
            pipe(stderr_pipe);

        Result result = { };

        result.child_pid_ = fork();

        if (result.child_pid_ < 0)
            throw std::runtime_error("Could not fork() this process");

        if (result.child_pid_ == 0) // child
        {
            close(stdout_pipe[0]);
            close(stderr_pipe[0]);

            if (stdin_fd_ >= 0) // Check if open
                dup2(stdin_fd_, STDIN_FILENO);

            if (stdout_pipe[1] >= 0) // Check if open
                dup2(stdout_pipe[1], STDOUT_FILENO);

            if (stderr_pipe[1] >= 0) // Check if open
                dup2(stderr_pipe[1], STDERR_FILENO);

            std::vector<char*> argv;
            argv.emplace_back(file_.data());
            for (auto& a : args_)
                argv.emplace_back(a.data());
            argv.emplace_back(nullptr);

            std::vector<char*> envp;
            if (env_c == nullptr)
            {
                for (auto& e : env_)
                    envp.emplace_back(e.data());
                envp.emplace_back(nullptr);
            }

            execvpe(file_.c_str(), argv.data(), env_c == nullptr ? envp.data() : env_c);

            return std::move(result);
        }

        // Close stdin for the parent process
        close(stdin_fd_);

        // Close input sides to enable reading
        close(stdout_pipe[1]);
        close(stderr_pipe[1]);

        result.stdout_fd_ = stdout_pipe[0];
        result.stderr_fd_ = stderr_pipe[0];

        return std::move(result);
    }

    Exec::Result::Result() noexcept = default;

    Exec::Result::Result(Result&& result) noexcept = default;

    bool Exec::Result::wait() { return waitpid(child_pid_, &status_, 0) > 0; }

    int Exec::Result::exit_code() const { return WEXITSTATUS(status_); }

    int Exec::Result::termination_signal() const { return WSTOPSIG(status_); }

    bool Exec::Result::was_exec_successful() const { return WIFEXITED(status_); }

    int Exec::Result::get_stdout() const { return stdout_fd_; }

    int Exec::Result::get_stderr() const { return stderr_fd_; }


    class Exec::Init Exec::Init() { return { }; }



    argument_error::argument_error(std::string class_name, const class Exec::Init* instance) :
        runtime_error{"Execution Error"},
        class_name_(std::move(class_name)), instance_(instance) { }

    const char* argument_error::what() const noexcept
    {
        auto* err = new std::string("Execution Error: ");
        (*err += class_name_) += "{ [REQUIRED] file:\"";
        (*err += instance_->file_) += "\", argv[]{ ";

        for (int i = 0; auto& arg : instance_->args_)
            ((*err += "\"") += arg) += ++i < instance_->args_.size() ? "\", " : "\"";
        *err += "}, envp[]{ ";
        for (int i = 0; auto& env : instance_->env_)
            ((*err += "\"") += env) += ++i < instance_->env_.size() ? "\", " : "\"";
        *err += "}, ";

        ((*err += "stdin_pipe:") += std::to_string(instance_->stdin_fd_)) += ", ";
        ((*err += "print_stdout:") += instance_->capture_stdout_ ? "on" : "off") += ", ";
        (*err += "print_stderr:") += instance_->capture_stdout_ ? "on" : "off";
        *err += " }";

        // ReSharper disable once CppDFALocalValueEscapesFunction
        //
        // Leaks memory, but probably won't matter that much. Right?
        return err->c_str();
    }
}
