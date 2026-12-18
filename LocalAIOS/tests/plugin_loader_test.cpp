#include "plugin/PluginLoader.h"
#include "core/SchedulerV2.h"
#include "core/Task.h"

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace {

int failures = 0;

class CoutCapture {
public:
    CoutCapture() : original(std::cout.rdbuf(output.rdbuf())) {}
    ~CoutCapture() { std::cout.rdbuf(original); }

    std::string str() const { return output.str(); }

private:
    std::ostringstream output;
    std::streambuf* original;
};

template <typename Action>
std::string captureOutput(Action action)
{
    CoutCapture capture;
    action();
    return capture.str();
}

void check(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

std::vector<SchedulerCandidate> candidates()
{
    return {
        SchedulerCandidate{1, 1, 2},
        SchedulerCandidate{2, 9, 20}
    };
}

void testSchedulerUsesPluginAndFallsBack(char** argv)
{
    SchedulerV2 pluginScheduler(SchedulerPolicy::AI_ADAPTIVE, argv[1]);
    check(pluginScheduler.policyName() == "AI_ADAPTIVE (plugin)",
          "SchedulerV2 should report an active runtime plugin");
    pluginScheduler.addTask(Task(1, "LowPriority", 1));
    pluginScheduler.addTask(Task(2, "HighPriority", 9));
    const std::string pluginOutput = captureOutput([&]() {
        pluginScheduler.next();
    });
    check(pluginOutput.find("Running: HighPriority") != std::string::npos,
          "SchedulerV2 should dispatch the candidate selected by the plugin");
    check(pluginScheduler.policyName() == "AI_ADAPTIVE (plugin)",
          "a valid plugin should remain active after selection");

    SchedulerV2 fallbackScheduler(SchedulerPolicy::AI_ADAPTIVE, argv[3]);
    Task slower(3, "HigherVruntime", 1);
    slower.addVruntime(20);
    fallbackScheduler.addTask(slower);
    fallbackScheduler.addTask(Task(4, "LowerVruntime", 1));
    const std::string fallbackOutput = captureOutput([&]() {
        fallbackScheduler.next();
    });
    check(fallbackOutput.find("Running: LowerVruntime") != std::string::npos,
          "the plugin failure should choose the CFS-lite lowest-vruntime candidate");
    check(fallbackScheduler.policyName() == "CFS_LITE (plugin fallback)",
          "an invalid plugin result should expose the active CFS-lite fallback");
}

void testPluginInstanceIsDestroyedOnLoaderDestruction(const char* libraryPath)
{
#if defined(_WIN32)
    HMODULE observer = LoadLibraryA(libraryPath);
    check(observer != nullptr, "lifecycle fixture should be independently observable");
    if (observer == nullptr)
        return;
    using DestroyCount = uint64_t (*)();
    const auto getDestroyCount = reinterpret_cast<DestroyCount>(
        GetProcAddress(observer, "localaios_test_destroy_count"));
#else
    void* observer = dlopen(libraryPath, RTLD_NOW | RTLD_LOCAL);
    check(observer != nullptr, "lifecycle fixture should be independently observable");
    if (observer == nullptr)
        return;
    using DestroyCount = uint64_t (*)();
    const auto getDestroyCount = reinterpret_cast<DestroyCount>(
        dlsym(observer, "localaios_test_destroy_count"));
#endif

    check(getDestroyCount != nullptr,
          "lifecycle fixture should expose its destroy callback count");
    if (getDestroyCount != nullptr)
    {
        const uint64_t before = getDestroyCount();
        {
            PluginLoader loader(libraryPath);
            check(loader.isLoaded(), "lifecycle fixture should load successfully");
        }
        check(getDestroyCount() == before + 1,
              "loader destruction should destroy the plugin instance exactly once");
    }

#if defined(_WIN32)
    FreeLibrary(observer);
#else
    dlclose(observer);
#endif
}

void checkCfsFallback(PluginLoader& loader, const std::string& message)
{
    const auto selected = loader.select(candidates());
    check(selected && *selected == 0, message);
}

void testSelectionCallbackFailureFallsBack(const char* libraryPath,
                                          const std::string& failure)
{
    PluginLoader loader(libraryPath);
    check(loader.isLoaded(), failure + " plugin should load before selection");

    checkCfsFallback(loader, failure + " should select through CFS-lite");
    check(!loader.isLoaded(), failure + " should disable the plugin");
    checkCfsFallback(loader, failure + " should keep using CFS-lite afterward");
    check(!loader.isLoaded(), failure + " should remain disabled afterward");
}

} // namespace

int main(int argc, char** argv)
{
    check(argc == 11, "plugin test requires nine plugin paths and a missing path");
    if (argc != 11)
        return EXIT_FAILURE;

    testSchedulerUsesPluginAndFallsBack(argv);
    testPluginInstanceIsDestroyedOnLoaderDestruction(argv[1]);

    {
        PluginLoader loader(argv[1]);
        check(loader.isLoaded(), "valid plugin should load");
        const auto selected = loader.select(candidates());
        check(selected && *selected == 1,
              "valid plugin should select the highest-priority candidate");
        check(!loader.select({}), "empty candidate lists should return no selection");
        check(loader.isLoaded(), "empty candidate lists should not disable the plugin");
    }

    {
        PluginLoader loader(argv[2]);
        check(!loader.isLoaded(), "incompatible ABI version should be rejected");
        check(!loader.failureReason().empty(), "ABI rejection should expose a reason");
        checkCfsFallback(loader, "ABI rejection should fall back to CFS-lite");
    }

    {
        PluginLoader loader(argv[3]);
        check(loader.isLoaded(), "plugin with a valid ABI should load before selection");
        checkCfsFallback(loader, "an out-of-range result should fall back to CFS-lite");
        check(!loader.isLoaded(), "an invalid selection should disable the plugin");
        checkCfsFallback(loader, "disabled plugins should keep using CFS-lite");
    }

    {
        PluginLoader loader(argv[4]);
        check(!loader.isLoaded(), "missing plugin entry point should be rejected");
        checkCfsFallback(loader, "missing entry point should fall back to CFS-lite");
    }

    {
        PluginLoader loader(argv[5]);
        check(!loader.isLoaded(), "failed plugin initialization should be rejected");
        checkCfsFallback(loader, "initialization failure should fall back to CFS-lite");
    }

    {
        PluginLoader loader(argv[10]);
        check(!loader.isLoaded(), "missing plugin library should be rejected");
        checkCfsFallback(loader, "missing plugin library should fall back to CFS-lite");
    }

    {
        PluginLoader loader(argv[6]);
        check(!loader.isLoaded(), "an undersized plugin API descriptor should be rejected");
        checkCfsFallback(loader, "an undersized API descriptor should fall back to CFS-lite");
    }

    {
        PluginLoader loader(argv[7]);
        check(!loader.isLoaded(), "missing required callbacks should be rejected");
        checkCfsFallback(loader, "missing callbacks should fall back to CFS-lite");
    }

    testSelectionCallbackFailureFallsBack(argv[8], "nonzero callback status");
    testSelectionCallbackFailureFallsBack(argv[9], "thrown callback exception");

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
