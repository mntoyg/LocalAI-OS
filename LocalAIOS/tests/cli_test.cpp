#include "utils/Config.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

int failures = 0;

void check(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

template <typename Action>
std::string exceptionMessage(Action action)
{
    try
    {
        action();
    }
    catch (const std::exception& error)
    {
        return error.what();
    }
    return {};
}

void testConfigAndPluginOptionsCanBeCombined()
{
    const StartupOptions options = parseStartupArguments(
        {"--scheduler-plugin", "plugin.dll", "--config", "custom.yaml"});
    check(options.configPath == std::filesystem::path("custom.yaml"),
          "--config should preserve the requested config path");
    check(options.schedulerPluginPath == std::filesystem::path("plugin.dll"),
          "--scheduler-plugin should preserve the requested plugin path");
}

void testInvalidArgumentsAreRejected()
{
    const std::vector<std::pair<std::vector<std::string>, std::string>> cases = {
        {{"--unknown"}, "unknown option"},
        {{"--config"}, "missing config path"},
        {{"--config", "--scheduler-plugin", "plugin.dll"},
         "config path replaced by option"},
        {{"--config", ""}, "empty config path"},
        {{"--scheduler-plugin"}, "missing plugin path"},
        {{"--scheduler-plugin", ""}, "empty plugin path"},
        {{"--config", "a.yaml", "--config", "b.yaml"}, "duplicate config"},
        {{"--scheduler-plugin", "a.dll", "--scheduler-plugin", "b.dll"},
         "duplicate plugin option"}
    };

    for (const auto& testCase : cases)
    {
        const std::string error = exceptionMessage([&]() {
            (void)parseStartupArguments(testCase.first);
        });
        check(!error.empty(), testCase.second + " should be rejected");
    }
}

} // namespace

int main()
{
    testConfigAndPluginOptionsCanBeCombined();
    testInvalidArgumentsAreRejected();

    if (failures != 0)
        std::cerr << failures << " CLI test(s) failed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
