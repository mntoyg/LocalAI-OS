#include "plugin/PluginApi.h"

#include <new>

namespace {

int pluginInstance = 0;

void* createPlugin(const LocalAIOSPluginHostV1* host)
{
    if (host == nullptr ||
        host->abi_version != LOCALAIOS_PLUGIN_ABI_VERSION ||
        host->struct_size < sizeof(LocalAIOSPluginHostV1))
        return nullptr;

    return &pluginInstance;
}

int selectCandidate(
    void*,
    const LocalAIOSCandidateV1* candidates,
    uint64_t candidateCount,
    uint64_t* selectedIndex)
{
    if (candidates == nullptr || selectedIndex == nullptr || candidateCount == 0)
        return 1;

    uint64_t selected = 0;
    for (uint64_t index = 1; index < candidateCount; ++index)
    {
        if (candidates[index].priority > candidates[selected].priority)
            selected = index;
    }

    *selectedIndex = selected;
    return 0;
}

void destroyPlugin(void*)
{
}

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
