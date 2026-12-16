#ifndef LOCALAIOS_PLUGIN_LOADER_H
#define LOCALAIOS_PLUGIN_LOADER_H

#include "core/SchedulerPolicy.h"

#include <memory>
#include <string>

class PluginLoader final : public ISchedulerSelectionPolicy {
public:
    explicit PluginLoader(const std::string& libraryPath);
    ~PluginLoader() override;

    PluginLoader(const PluginLoader&) = delete;
    PluginLoader& operator=(const PluginLoader&) = delete;
    PluginLoader(PluginLoader&&) = delete;
    PluginLoader& operator=(PluginLoader&&) = delete;

    std::optional<std::size_t> select(
        const std::vector<SchedulerCandidate>& candidates) const override;

    bool isLoaded() const;
    std::string failureReason() const;

private:
    struct Impl;

    std::unique_ptr<Impl> impl;
    std::unique_ptr<const ISchedulerSelectionPolicy> fallbackPolicy;
};

#endif
