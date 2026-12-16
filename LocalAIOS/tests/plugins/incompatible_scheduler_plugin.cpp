#include "plugin/PluginApi.h"

namespace {

const LocalAIOSPluginApiV1 api = {
    LOCALAIOS_PLUGIN_ABI_VERSION + 1,
    sizeof(LocalAIOSPluginApiV1),
    nullptr,
    nullptr,
    nullptr
};

} // namespace

extern "C" LOCALAIOS_PLUGIN_EXPORT const LocalAIOSPluginApiV1*
localaios_get_scheduler_plugin_v1()
{
    return &api;
}
