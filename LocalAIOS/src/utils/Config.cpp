#include "utils/Config.h"

#include <yaml-cpp/yaml.h>

#include <fstream>
#include <set>
#include <stdexcept>
#include <system_error>

namespace {

std::string pathForMessage(const std::filesystem::path& path)
{
    return path.string();
}

void validateMappingKeys(
    const YAML::Node& mapping,
    const std::string& context,
    const std::set<std::string>& supportedKeys)
{
    std::set<std::string> seenKeys;
    for (const auto& entry : mapping)
    {
        if (!entry.first.IsScalar())
            throw std::runtime_error(context + " keys must be strings");

        const std::string key = entry.first.Scalar();
        if (!seenKeys.insert(key).second)
            throw std::runtime_error("Duplicate " + context + " key '" + key + "'");
        if (supportedKeys.count(key) == 0)
            throw std::runtime_error("Unknown " + context + " key '" + key + "'");
    }
}

template <typename ValueType>
bool convertsTo(const YAML::Node& node)
{
    try
    {
        (void)node.as<ValueType>();
        return true;
    }
    catch (const YAML::Exception&)
    {
        return false;
    }
}

std::string readStringScalar(const YAML::Node& node, const std::string& key)
{
    if (!node.IsScalar())
        throw std::runtime_error("Configuration key '" + key + "' must be a string");

    const std::string tag = node.Tag();
    if (tag == "!" || tag == "tag:yaml.org,2002:str")
        return node.Scalar();
    if (tag != "?")
        throw std::runtime_error("Configuration key '" + key + "' must be a string");

    if (convertsTo<bool>(node) || convertsTo<long long>(node) ||
        convertsTo<double>(node))
        throw std::runtime_error("Configuration key '" + key +
                                 "' must be a string, quote ambiguous scalar values");
    return node.Scalar();
}

SchedulerPolicy parsePolicy(const std::string& value)
{
    if (value == "CFS_LITE")
        return SchedulerPolicy::CFS_LITE;
    if (value == "FIFO")
        return SchedulerPolicy::FIFO;
    if (value == "PRIORITY")
        return SchedulerPolicy::PRIORITY;
    if (value == "AI_ADAPTIVE")
        return SchedulerPolicy::AI_ADAPTIVE;

    throw std::runtime_error("Unsupported scheduler.policy '" + value + "'");
}

SystemConfig parseConfigDocument(
    const YAML::Node& root,
    const std::filesystem::path& configDirectory)
{
    SystemConfig config;
    if (!root || root.IsNull())
        return config;
    if (!root.IsMap())
        throw std::runtime_error("Configuration root must be a mapping");

    validateMappingKeys(root, "configuration", {"scheduler"});
    const YAML::Node scheduler = root["scheduler"];
    if (!scheduler)
        return config;
    if (!scheduler.IsMap())
        throw std::runtime_error("Configuration key 'scheduler' must be a mapping");

    validateMappingKeys(scheduler, "scheduler", {"policy", "plugin_path"});
    const YAML::Node policyNode = scheduler["policy"];
    if (policyNode)
        config.policy = parsePolicy(readStringScalar(policyNode, "scheduler.policy"));

    const YAML::Node pluginPathNode = scheduler["plugin_path"];
    if (pluginPathNode)
    {
        const std::string configuredPath =
            readStringScalar(pluginPathNode, "scheduler.plugin_path");
        if (configuredPath.empty())
            throw std::runtime_error(
                "Configuration key 'scheduler.plugin_path' must not be empty");
        if (configuredPath.find('\0') != std::string::npos)
            throw std::runtime_error(
                "Configuration key 'scheduler.plugin_path' must not contain a null byte");

        std::filesystem::path pluginPath(configuredPath);
        if (pluginPath.is_relative())
            pluginPath = configDirectory / pluginPath;
        std::error_code pathError;
        const std::filesystem::path absolutePluginPath =
            std::filesystem::absolute(pluginPath, pathError);
        if (pathError)
            throw std::runtime_error("Unable to resolve scheduler.plugin_path: " +
                                     pathError.message());
        config.pluginPath = absolutePluginPath.lexically_normal();

        const YAML::Node explicitPolicy = scheduler["policy"];
        if (!explicitPolicy)
            config.policy = SchedulerPolicy::AI_ADAPTIVE;
        else if (config.policy != SchedulerPolicy::AI_ADAPTIVE)
            throw std::runtime_error(
                "scheduler.plugin_path requires scheduler.policy: AI_ADAPTIVE");
    }
    else if (config.policy == SchedulerPolicy::AI_ADAPTIVE)
    {
        throw std::runtime_error(
            "scheduler.policy AI_ADAPTIVE requires scheduler.plugin_path");
    }

    return config;
}

} // namespace

StartupOptions parseStartupArguments(const std::vector<std::string>& arguments)
{
    StartupOptions options;
    for (std::size_t index = 0; index < arguments.size(); ++index)
    {
        const std::string& option = arguments[index];
        if (option != "--config" && option != "--scheduler-plugin")
            throw std::invalid_argument("Unknown option '" + option + "'");
        if (index + 1 >= arguments.size())
            throw std::invalid_argument("Missing path after " + option);

        const std::string& value = arguments[++index];
        if (value.empty())
            throw std::invalid_argument("Path after " + option + " must not be empty");
        if (value.rfind("--", 0) == 0)
            throw std::invalid_argument("Missing path after " + option);

        if (option == "--config")
        {
            if (options.configPath)
                throw std::invalid_argument("Option --config may only be specified once");
            options.configPath = std::filesystem::path(value);
        }
        else
        {
            if (options.schedulerPluginPath)
                throw std::invalid_argument(
                    "Option --scheduler-plugin may only be specified once");
            options.schedulerPluginPath = std::filesystem::path(value);
        }
    }
    return options;
}

SystemConfig loadSystemConfig(
    const StartupOptions& options,
    const std::filesystem::path& defaultConfigPath)
{
    const bool explicitConfig = options.configPath.has_value();
    const std::filesystem::path configPath =
        explicitConfig ? *options.configPath : defaultConfigPath;
    std::error_code filesystemError;
    const bool configExists = std::filesystem::exists(configPath, filesystemError);
    if (filesystemError)
        throw std::runtime_error("Unable to inspect config file '" +
                                 pathForMessage(configPath) + "': " +
                                 filesystemError.message());
    if (!configExists)
    {
        if (explicitConfig)
            throw std::runtime_error("Config file not found: '" +
                                     pathForMessage(configPath) + "'");
        return SystemConfig{};
    }

    std::ifstream input(configPath);
    if (!input)
        throw std::runtime_error("Unable to read config file '" +
                                 pathForMessage(configPath) + "'");

    std::error_code absoluteError;
    const std::filesystem::path absoluteConfigPath =
        std::filesystem::absolute(configPath, absoluteError);
    if (absoluteError)
        throw std::runtime_error("Unable to resolve config file path: " +
                                 absoluteError.message());

    SystemConfig config;
    try
    {
        const std::vector<YAML::Node> documents = YAML::LoadAll(input);
        if (documents.size() > 1)
            throw std::runtime_error("Configuration must contain exactly one YAML document");
        if (documents.empty())
            config = SystemConfig{};
        else
            config = parseConfigDocument(
                documents.front(), absoluteConfigPath.parent_path());
    }
    catch (const YAML::Exception& error)
    {
        throw std::runtime_error("Invalid config file '" +
                                 pathForMessage(configPath) + "'" +
                                 (error.mark.line >= 0
                                      ? " at line " + std::to_string(error.mark.line + 1)
                                      : std::string{}) +
                                 ": " + error.what());
    }
    catch (const std::runtime_error& error)
    {
        throw std::runtime_error("Invalid config file '" +
                                 pathForMessage(configPath) + "': " + error.what());
    }

    if (options.schedulerPluginPath)
    {
        config.policy = SchedulerPolicy::AI_ADAPTIVE;
        config.pluginPath = *options.schedulerPluginPath;
    }
    return config;
}
