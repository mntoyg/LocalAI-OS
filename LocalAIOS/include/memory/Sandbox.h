#pragma once

#include <cstddef>
#include <map>
#include <string>

/*
    Sandbox - per-task memory isolation. Two jobs:

      1. quota accounting, so one task cannot eat the whole pool
      2. ownership verdicts, so a task cannot touch another task's memory

    Like Allocator it does no locking; MemoryManager holds the mutex.
*/

enum class AccessResult
{
    OK,
    UNMAPPED,       // address is not inside any allocated block
    OUT_OF_BOUNDS,  // range runs past the end of the owning block
    FOREIGN         // block belongs to another task
};

std::string accessResultToString(AccessResult r);

class Sandbox
{
public:
    // pid 0 is the kernel: exempt from quotas and allowed to touch anything.
    static constexpr int kKernelPid = 0;

    explicit Sandbox(std::size_t defaultQuota);

    void        setQuota(int pid, std::size_t bytes);
    std::size_t quotaOf(int pid) const;
    std::size_t usedBy(int pid) const;
    std::size_t defaultQuota() const;

    // Fills reason when it returns false.
    bool canAllocate(int pid, std::size_t size, std::string& reason) const;

    void onAllocated(int pid, std::size_t size);
    void onReleased(int pid, std::size_t size);
    void forget(int pid);

    AccessResult checkAccess(int pid, int ownerPid) const;

    const std::map<int, std::size_t>& usage() const;

private:
    std::size_t                defaultQuotaBytes;
    std::map<int, std::size_t> quotas;   // pid -> override quota
    std::map<int, std::size_t> used;     // pid -> bytes currently held
};
