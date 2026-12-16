#include "plugin/PluginApi.h"

namespace {

void* createPlugin(const LocalAIOSPluginHostV1*)
{
    return nullptr;
}

int selectCandidate(
    void*,
    const LocalAIOSCandidateV1*,
    uint64_t,
    uint64_t*)
{
    return 1;
}

void destroyPlugin(void*) {}

const LocalAIOSPluginApiV1 api = {
    LOCALAIOS_PLUGIN_ABI_VERSION,
    sizeof(LocalAIOSPluginApiV1) - 1,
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
