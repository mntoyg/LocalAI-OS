#pragma once

#include "core/SchedulerPolicy.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct StartupOptions {
    std::optional<std::filesystem::path> configPath;
    std::optional<std::filesystem::path> schedulerPluginPath;
};

struct SystemConfig {
    SchedulerPolicy policy = SchedulerPolicy::CFS_LITE;
    std::optional<std::filesystem::path> pluginPath;
};

StartupOptions parseStartupArguments(const std::vector<std::string>& arguments);

SystemConfig loadSystemConfig(
    const StartupOptions& options,
    const std::filesystem::path& defaultConfigPath = "config/system.yaml");
