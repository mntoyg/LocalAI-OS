#include "plugin/PluginLoader.h"

#include "plugin/PluginApi.h"
#include "utils/Console.h"

#include <iostream>
#include <filesystem>
#include <limits>
#include <mutex>
#include <utility>

static_assert(sizeof(int) == sizeof(int32_t), "Plugin ABI requires 32-bit int fields");
static_assert(sizeof(long) <= sizeof(int64_t), "Plugin ABI supports vruntime up to 64 bits");

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

struct PluginLoader::Impl {
    explicit Impl(const std::string& libraryPath)
    {
        open(libraryPath);
    }

    ~Impl()
    {
        if (instance != nullptr && api != nullptr && api->destroy != nullptr)
        {
            try
            {
                api->destroy(instance);
            }
            catch (...)
            {
                report("plugin destroy callback threw an exception");
            }
        }

        close();
    }

    bool isActive() const
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        return active;
    }

    std::string error() const
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        return failure;
    }

    std::optional<std::size_t> select(
        const std::vector<SchedulerCandidate>& candidates)
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (candidates.empty())
            return std::nullopt;

        if (!active || api == nullptr || instance == nullptr)
            return std::nullopt;

        std::vector<LocalAIOSCandidateV1> pluginCandidates;
        pluginCandidates.reserve(candidates.size());
        for (const SchedulerCandidate& candidate : candidates)
        {
            pluginCandidates.push_back({
                static_cast<int32_t>(candidate.pid),
                static_cast<int32_t>(candidate.priority),
                static_cast<int64_t>(candidate.vruntime)
            });
        }

        uint64_t selectedIndex = std::numeric_limits<uint64_t>::max();
        int result = -1;
        try
        {
            result = api->select(
                instance,
                pluginCandidates.data(),
                static_cast<uint64_t>(pluginCandidates.size()),
                &selectedIndex);
        }
        catch (...)
        {
            disable("plugin selection callback threw an exception");
            return std::nullopt;
        }

        if (result != 0)
        {
            disable("plugin selection callback returned an error");
            return std::nullopt;
        }

        if (selectedIndex >= candidates.size())
        {
            disable("plugin selected a candidate index outside the READY set");
            return std::nullopt;
        }

        return static_cast<std::size_t>(selectedIndex);
    }

private:
    void open(const std::string& libraryPath)
    {
        if (!openLibrary(libraryPath))
        {
            const std::string detail = loadError.empty() ? libraryError() : loadError;
            setFailure("unable to load plugin library " + libraryPath + ": " + detail);
            return;
        }

        void* rawEntryPoint = findSymbol(LOCALAIOS_PLUGIN_ENTRYPOINT);
        if (rawEntryPoint == nullptr)
        {
            setFailure("plugin entry point is missing: " + libraryError());
            close();
            return;
        }

        const auto getApi = reinterpret_cast<LocalAIOSGetPluginApiV1>(rawEntryPoint);
        const LocalAIOSPluginApiV1* loadedApi = nullptr;
        try
        {
            loadedApi = getApi();
        }
        catch (...)
        {
            setFailure("plugin entry point threw an exception");
            close();
            return;
        }

        if (loadedApi == nullptr)
        {
            setFailure("plugin entry point returned no API descriptor");
            close();
            return;
        }

        if (loadedApi->abi_version != LOCALAIOS_PLUGIN_ABI_VERSION)
        {
            setFailure("plugin ABI version is incompatible");
            close();
            return;
        }

        if (loadedApi->struct_size < sizeof(LocalAIOSPluginApiV1))
        {
            setFailure("plugin API descriptor is smaller than ABI version 1");
            close();
            return;
        }

        if (loadedApi->create == nullptr ||
            loadedApi->select == nullptr ||
            loadedApi->destroy == nullptr)
        {
            setFailure("plugin API descriptor is missing a required callback");
            close();
            return;
        }

        const LocalAIOSPluginHostV1 host = {
            LOCALAIOS_PLUGIN_ABI_VERSION,
            static_cast<uint32_t>(sizeof(LocalAIOSPluginHostV1))
        };
        api = loadedApi;
        try
        {
            instance = api->create(&host);
        }
        catch (...)
        {
            setFailure("plugin initialization threw an exception");
            api = nullptr;
            close();
            return;
        }

        if (instance == nullptr)
        {
            setFailure("plugin initialization failed");
            api = nullptr;
            close();
            return;
        }

        active = true;
    }

    void disable(const std::string& reason)
    {
        active = false;
        setFailure(reason);
    }

    void setFailure(const std::string& reason)
    {
        failure = reason;
        report(reason);
    }

    static void report(const std::string& message)
    {
        std::lock_guard<std::mutex> lock(gConsoleMutex);
        std::cerr << "[Plugin] " << message << '\n';
    }

    bool openLibrary(const std::string& libraryPath)
    {
        std::error_code pathError;
        const std::filesystem::path absolutePath =
            std::filesystem::absolute(libraryPath, pathError);
        if (pathError)
        {
            loadError = "unable to resolve plugin path: " + pathError.message();
            return false;
        }

#if defined(_WIN32)
        const std::string nativePath = absolutePath.string();
        handle = LoadLibraryExA(
            nativePath.c_str(),
            nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        return handle != nullptr;
#else
        const std::string nativePath = absolutePath.string();
        handle = dlopen(nativePath.c_str(), RTLD_NOW | RTLD_LOCAL);
        return handle != nullptr;
#endif
    }

    void* findSymbol(const char* symbolName) const
    {
#if defined(_WIN32)
        return reinterpret_cast<void*>(GetProcAddress(handle, symbolName));
#else
        return dlsym(handle, symbolName);
#endif
    }

    std::string libraryError() const
    {
#if defined(_WIN32)
        return "Windows loader error " + std::to_string(GetLastError());
#else
        const char* error = dlerror();
        return error == nullptr ? "unknown dynamic loader error" : error;
#endif
    }

    void close()
    {
#if defined(_WIN32)
        if (handle != nullptr)
        {
            FreeLibrary(handle);
            handle = nullptr;
        }
#else
        if (handle != nullptr)
        {
            dlclose(handle);
            handle = nullptr;
        }
#endif
    }

#if defined(_WIN32)
    HMODULE handle = nullptr;
#else
    void* handle = nullptr;
#endif
    const LocalAIOSPluginApiV1* api = nullptr;
    void* instance = nullptr;
    bool active = false;
    std::string failure;
    std::string loadError;
    mutable std::mutex stateMutex;
};

PluginLoader::PluginLoader(const std::string& libraryPath)
    : impl(std::make_unique<Impl>(libraryPath)),
      fallbackPolicy(makeSchedulerSelectionPolicy(SchedulerPolicy::CFS_LITE))
{
}

PluginLoader::~PluginLoader() = default;

std::optional<std::size_t> PluginLoader::select(
    const std::vector<SchedulerCandidate>& candidates) const
{
    const std::optional<std::size_t> selected = impl->select(candidates);
    if (selected || candidates.empty() || impl->isActive())
        return selected;

    return fallbackPolicy->select(candidates);
}

bool PluginLoader::isLoaded() const
{
    return impl->isActive();
}

std::string PluginLoader::failureReason() const
{
    return impl->error();
}
