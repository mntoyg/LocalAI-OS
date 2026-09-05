#pragma once

#include <cstddef>
#include <mutex>
#include <string>

#include "memory/Allocator.h"
#include "memory/Sandbox.h"

/*
    MemoryManager - the kernel-facing memory subsystem. Owns the allocator and
    the sandbox and is the only layer that locks, because the CLI thread and the
    scheduler thread both reach it.

    Lock order in this subsystem: mtx -> gConsoleMutex. Never the reverse.
*/

struct MemoryStats
{
    std::size_t total;
    std::size_t used;
    std::size_t free;
    std::size_t largestFree;
    std::size_t blocks;
    double      fragmentation;
};

class MemoryManager
{
public:
    static constexpr std::size_t kDefaultPoolBytes  = 64 * 1024;
    static constexpr std::size_t kDefaultQuotaBytes = 16 * 1024;

    MemoryManager(std::size_t poolBytes    = kDefaultPoolBytes,
                  std::size_t defaultQuota = kDefaultQuotaBytes,
                  AllocStrategy strategy   = AllocStrategy::FIRST_FIT);

    // Returns Allocator::kInvalidAddress on failure and fills reason.
    std::size_t allocate(int pid, std::size_t size, std::string& reason);

    bool        release(int pid, std::size_t base, std::string& reason);
    std::size_t releaseAll(int pid);

    // Simulated read/write of size bytes at addr on behalf of pid.
    AccessResult access(int pid, std::size_t addr, std::size_t size) const;

    void          setStrategy(AllocStrategy s);
    AllocStrategy getStrategy() const;

    void        setQuota(int pid, std::size_t bytes);
    std::size_t quotaOf(int pid) const;
    std::size_t usedBy(int pid) const;

    MemoryStats stats() const;

    // Console output; both take gConsoleMutex internally.
    void report() const;
    void dumpMap() const;

private:
    mutable std::mutex mtx;

    Allocator allocator;
    Sandbox   sandbox;
};
