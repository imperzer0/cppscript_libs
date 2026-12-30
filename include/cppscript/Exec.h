#ifndef CPPSCRIPT_EXEC_H
#define CPPSCRIPT_EXEC_H
#include <string>
#include <vector>
#include <pstl/glue_execution_defs.h>

#define STR(text) #text

namespace cs
{
    class Exec
    {
        friend class argument_error;

        class Result;

        // Grabs everything necessary for running a child process
        class Init
        {
            friend class argument_error;
            friend class Exec;

            // Empty by default but has to be set later
            // otherwise exec() will throw an exception
            std::string file_ = { };

            std::vector<std::string> args_ = { };

            std::vector<std::string> env_ = { };
            char** env_c = nullptr;

            // A unix file descriptor to a readable object
            int stdin_fd_ = -1;

            bool capture_stdout_ = false; // Don't by default
            bool capture_stderr_ = false; // Don't by default

            // Keep this constructor private
            // We use a strategy pattern to initialize this object
            Init();

        public:
            // Move
            Init(Init&& init) noexcept;

            // Copy
            Init(const Init& init);

            // Set path of the executable
            Init& file(std::string file);

            // Set command line arguments
            Init& arguments(std::vector<std::string> args);

            // Set environment variables
            Init& environment(std::vector<std::string> env);
            // Set environment variables
            Init& environment(char** env);

            // An input to pass to the child process
            Init& pass_input(int stdin_fd);

            // An input to pass to the child process
            Init& pass_input(const FILE* stdin_file);

            // An input to pass to the child process
            Init& pass_input(const std::string& str);

            // Should stdout be captured?
            Init& capture_stdout(bool capture_stdout = true);

            // Should stderr be captured?
            Init& capture_stderr(bool capture_stderr = true);

            // Checks whether the current instance is runnable
            bool is_runnable() const;

            // Run the program and capture stdout/stderr if configured
            Result exec();
        };

        // A result of exec()
        class Result
        {
            friend class Exec;
            friend class Init;

            int stdout_fd_ = -1;
            int stderr_fd_ = -1;

            int status_ = 0;
            pid_t child_pid_ = -1;

            // Keep this constructor private
            // This object is to be initialized only by Init::exec() function
            Result() noexcept;

        public:
            // Move
            Result(Result&& result) noexcept;

            // Copy
            Result(const Result& result) = delete;

            // Wait for the child process to exit
            bool wait();

            // Exit Code
            int exit_code() const;

            // Termination Signal
            int termination_signal() const;

            // Returns true if execvpe was successful
            bool was_exec_successful() const;

            // Get open FILE* of stdout
            int get_stdout() const;

            // Get open FILE* of stderr
            int get_stderr() const;
        };

    public:
        // This class is not to be initialized

        Exec() = delete;

        Exec(Exec&&) = delete;

        Exec(const Exec&) = delete;

        static Init Init();
    };

    class argument_error : public std::runtime_error
    {
        std::string class_name_;
        const class Exec::Init* instance_;

    public:
        argument_error(std::string class_name, const class Exec::Init* instance);

        const char* what() const noexcept override;
    };
}



#endif //CPPSCRIPT_EXEC_H
