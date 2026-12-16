#include "plugin/PluginApi.h"

#include <new>

namespace {

uint64_t destroyCount = 0;

void* createPlugin(const LocalAIOSPluginHostV1*)
{
    return new (std::nothrow) int(1);
}

int selectCandidate(
    void*,
    const LocalAIOSCandidateV1* candidates,
    uint64_t count,
    uint64_t* selectedIndex)
{
    if (candidates == nullptr || selectedIndex == nullptr || count == 0)
        return 1;

    uint64_t selected = 0;
    for (uint64_t i = 1; i < count; ++i)
    {
        if (candidates[i].priority > candidates[selected].priority)
            selected = i;
    }
    *selectedIndex = selected;
    return 0;
}

void destroyPlugin(void* instance)
{
    delete static_cast<int*>(instance);
    ++destroyCount;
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

extern "C" LOCALAIOS_PLUGIN_EXPORT uint64_t
localaios_test_destroy_count()
{
    return destroyCount;
}
