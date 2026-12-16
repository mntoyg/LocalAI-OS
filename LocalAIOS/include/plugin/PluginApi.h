#ifndef LOCALAIOS_PLUGIN_API_H
#define LOCALAIOS_PLUGIN_API_H

#include <stdint.h>

#define LOCALAIOS_PLUGIN_ABI_VERSION 1U
#define LOCALAIOS_PLUGIN_ENTRYPOINT "localaios_get_scheduler_plugin_v1"

#if defined(_WIN32)
#define LOCALAIOS_PLUGIN_EXPORT __declspec(dllexport)
#else
#define LOCALAIOS_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LocalAIOSCandidateV1 {
    int32_t pid;
    int32_t priority;
    int64_t vruntime;
} LocalAIOSCandidateV1;

typedef struct LocalAIOSPluginHostV1 {
    uint32_t abi_version;
    uint32_t struct_size;
} LocalAIOSPluginHostV1;

typedef struct LocalAIOSPluginApiV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void* (*create)(const LocalAIOSPluginHostV1* host);
    int (*select)(
        void* instance,
        const LocalAIOSCandidateV1* candidates,
        uint64_t candidate_count,
        uint64_t* selected_index);
    void (*destroy)(void* instance);
} LocalAIOSPluginApiV1;

typedef const LocalAIOSPluginApiV1* (*LocalAIOSGetPluginApiV1)(void);

#ifdef __cplusplus
}
#endif

#endif
