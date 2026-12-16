#include "cli/CLI.h"
#include "core/Kernel.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 1 &&
        !(argc == 3 && std::string(argv[1]) == "--scheduler-plugin")) {
        std::cerr << "Usage: LocalAIOS [--scheduler-plugin <library-path>]\n";
        return 2;
    }

    try {
        if (argc == 3) {
            Kernel kernel(argv[2]);
            runCLI(kernel);
        } else {
            Kernel kernel;
            runCLI(kernel);
        }
    } catch (const std::exception& error) {
        std::cerr << "[Kernel] Startup failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
