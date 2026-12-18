#include "plugin/PluginApi.h"

#include <stdexcept>

namespace {

int pluginInstance = 0;

void* createPlugin(const LocalAIOSPluginHostV1*)
{
    return &pluginInstance;
}

int selectCandidate(
    void*,
    const LocalAIOSCandidateV1*,
    uint64_t,
    uint64_t*)
{
    throw std::runtime_error("selection callback failure");
}

void destroyPlugin(void*) {}

const LocalAIOSPluginApiV1 api = {
    LOCALAIOS_PLUGIN_ABI_VERSION,
    sizeof(LocalAIOSPluginApiV1),
    createPlugin,
    selectCandidate,
    destroyPlugin
};

} // namespace

extern "C" LOCALAIOS_PLUGIN_EXPORT const LocalAIOSPluginApiV1*
localaios_get_scheduler_plugin_v1()
{
    return &api;
}
