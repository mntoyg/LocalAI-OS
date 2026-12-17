#include "cli/CLI.h"
#include "core/Kernel.h"
#include "utils/Config.h"

#include <exception>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::vector<std::string> arguments;
    arguments.reserve(argc > 1 ? static_cast<std::size_t>(argc - 1) : 0);
    for (int index = 1; index < argc; ++index)
        arguments.emplace_back(argv[index]);

    StartupOptions options;
    try {
        options = parseStartupArguments(arguments);
    } catch (const std::exception& error) {
        std::cerr << "[CLI] " << error.what() << '\n'
                  << "Usage: LocalAIOS [--config <path>] "
                  << "[--scheduler-plugin <library-path>]\n";
        return 2;
    }

    try {
        const SystemConfig config = loadSystemConfig(options);
        if (config.pluginPath) {
            Kernel kernel(config.policy, config.pluginPath->string());
            runCLI(kernel);
        } else {
            Kernel kernel(config.policy);
            runCLI(kernel);
        }
    } catch (const std::exception& error) {
        std::cerr << "[Kernel] Startup failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
