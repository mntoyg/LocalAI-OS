#include "utils/Config.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

int failures = 0;

class TemporaryDirectory {
public:
    TemporaryDirectory()
    {
        const auto nonce = std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count();
        path = std::filesystem::temp_directory_path() /
               ("LocalAIOSConfigTest-" + std::to_string(nonce));
        std::filesystem::create_directories(path);
    }

    ~TemporaryDirectory()
    {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }

    std::filesystem::path path;
};

void check(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void writeConfig(const std::filesystem::path& path, const std::string& text)
{
    std::ofstream output(path, std::ios::binary);
    output << text;
    if (!output)
        throw std::runtime_error("unable to write config test fixture");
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

void testDefaultsAndExplicitConfigRequirement()
{
    TemporaryDirectory directory;
    StartupOptions options;
    const auto missingDefault = directory.path / "missing-system.yaml";

    const SystemConfig defaults = loadSystemConfig(options, missingDefault);
    check(defaults.policy == SchedulerPolicy::CFS_LITE,
          "an absent implicit config should retain CFS-lite");
    check(!defaults.pluginPath,
          "an absent implicit config should not select a plugin");

    const auto emptyConfig = directory.path / "empty-system.yaml";
    writeConfig(emptyConfig, "");
    options.configPath = emptyConfig;
    const SystemConfig empty = loadSystemConfig(options);
    check(empty.policy == SchedulerPolicy::CFS_LITE && !empty.pluginPath,
          "an empty YAML document should preserve startup defaults");

    options.configPath = missingDefault;
    const std::string error = exceptionMessage([&]() {
        (void)loadSystemConfig(options, missingDefault);
    });
    check(error.find("Config file not found") != std::string::npos &&
              error.find("missing-system.yaml") != std::string::npos,
          "a missing explicit config should report its path, got: " + error);
}

void testPolicyParsingAndPluginPathResolution()
{
    TemporaryDirectory directory;
    const auto configPath = directory.path / "system.yaml";
    writeConfig(configPath, "scheduler:\n  policy: FIFO\n");

    StartupOptions options;
    options.configPath = configPath;
    SystemConfig config = loadSystemConfig(options);
    check(config.policy == SchedulerPolicy::FIFO,
          "the configured FIFO policy should be selected");
    check(!config.pluginPath, "FIFO should not require a plugin path");

    writeConfig(configPath,
                "scheduler:\n  plugin_path: plugins/example.dll\n");
    config = loadSystemConfig(options);
    check(config.policy == SchedulerPolicy::AI_ADAPTIVE,
          "a plugin path without an explicit policy should infer AI_ADAPTIVE");
    check(config.pluginPath ==
              std::filesystem::absolute(directory.path / "plugins/example.dll")
                  .lexically_normal(),
          "a relative plugin path should resolve from the config directory");

    writeConfig(configPath,
                "scheduler:\n  policy: AI_ADAPTIVE\n"
                "  plugin_path: plugins/explicit.dll\n");
    config = loadSystemConfig(options);
    check(config.policy == SchedulerPolicy::AI_ADAPTIVE && config.pluginPath,
          "AI_ADAPTIVE with a plugin path should be accepted");

    writeConfig(configPath,
                "scheduler:\n  plugin_path: \"42\"\n");
    config = loadSystemConfig(options);
    check(config.pluginPath ==
              std::filesystem::absolute(directory.path / "42").lexically_normal(),
          "a quoted numeric plugin path should remain a string path");
}

void testLegacyPluginOptionOverridesYaml()
{
    TemporaryDirectory directory;
    const auto configPath = directory.path / "system.yaml";
    writeConfig(configPath,
                "scheduler:\n  policy: CFS_LITE\n");

    StartupOptions options;
    options.configPath = configPath;
    options.schedulerPluginPath = "legacy-plugin.dll";
    const SystemConfig config = loadSystemConfig(options);

    check(config.policy == SchedulerPolicy::AI_ADAPTIVE,
          "the legacy plugin option should select AI_ADAPTIVE");
    check(config.pluginPath == std::filesystem::path("legacy-plugin.dll"),
          "the legacy plugin option should override YAML paths and stay CWD-relative");
}

void testInvalidConfigurationsFailClosed()
{
    TemporaryDirectory directory;
    const auto configPath = directory.path / "system.yaml";
    StartupOptions options;
    options.configPath = configPath;

    const std::vector<std::pair<std::string, std::string>> invalidConfigs = {
        {"malformed YAML", "scheduler: [\n"},
        {"multiple YAML documents",
         "---\nscheduler:\n  policy: FIFO\n---\nscheduler:\n  policy: PRIORITY\n"},
        {"unknown root key", "other: true\n"},
        {"unknown scheduler key", "scheduler:\n  other: true\n"},
        {"wrong scheduler type", "scheduler: []\n"},
        {"null scheduler", "scheduler: null\n"},
        {"wrong policy type", "scheduler:\n  policy: []\n"},
        {"null policy", "scheduler:\n  policy: null\n"},
        {"numeric plugin path", "scheduler:\n  plugin_path: 42\n"},
        {"boolean plugin path", "scheduler:\n  plugin_path: true\n"},
        {"unsupported policy", "scheduler:\n  policy: ROUND_ROBIN\n"},
        {"empty plugin path", "scheduler:\n  plugin_path: ''\n"},
        {"null byte plugin path", "scheduler:\n  plugin_path: \"bad\\0path\"\n"},
        {"non-AI policy with plugin", "scheduler:\n  policy: FIFO\n  plugin_path: plugin.dll\n"},
        {"AI policy without plugin", "scheduler:\n  policy: AI_ADAPTIVE\n"},
        {"duplicate policy", "scheduler:\n  policy: FIFO\n  policy: PRIORITY\n"}
    };

    for (const auto& invalid : invalidConfigs)
    {
        writeConfig(configPath, invalid.second);
        const std::string error = exceptionMessage([&]() {
            (void)loadSystemConfig(options);
        });
        check(!error.empty(), invalid.first + " should be rejected");
    }
}

} // namespace

int main()
{
    testDefaultsAndExplicitConfigRequirement();
    testPolicyParsingAndPluginPathResolution();
    testLegacyPluginOptionOverridesYaml();
    testInvalidConfigurationsFailClosed();

    if (failures != 0)
        std::cerr << failures << " config test(s) failed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
