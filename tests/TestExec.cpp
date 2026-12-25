#include <iostream>
#include <cppscript/Exec.h>
#include <cppscript/IOUtils.h>
#include <cppscript/Manifest.h>


int main()
{
    std::cout << "Library Name: \"" << cppscript::LibName() << "\"\n";
    std::cout << "Library Version: (" << cppscript::LibVersion() << ")\n";
    std::cout << std::endl;
    std::cout << "Running subprocess..." << std::endl;

    try
    {
        auto process = Exec::Init()
                       .file("bash")
                       .arguments({"-c", "cat"})
                       .capture_stdout()
                       .pass_input("it just prints out")
                       .exec();

        const auto out = process.get_stdout();
        ioutils::read_all(out, [](const char* data, ssize_t size)
        {
            std::cout.write(data, size);
        });

        process.wait();
        std::cout << "\nProcess exited with exit code " << process.exit_code() << std::endl;
        std::cout << "\nProcess terminated with signal " << process.termination_signal() << std::endl;

        return 0;
    }
    catch (std::runtime_error& e)
    {
        std::cerr << e.what() << std::endl;
        return -1;
    }
}
