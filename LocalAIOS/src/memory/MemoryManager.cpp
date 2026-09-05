#include "memory/MemoryManager.h"
#include "utils/Console.h"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
    std::string hex(std::size_t v)
    {
        std::ostringstream oss;
        oss << "0x" << std::hex << std::setw(6) << std::setfill('0') << v;
        return oss.str();
    }
}

MemoryManager::MemoryManager(std::size_t poolBytes,
                             std::size_t defaultQuota,
                             AllocStrategy strategy)
    : allocator(poolBytes, strategy),
      sandbox(defaultQuota) {}

/* =========================
   Allocation
   ========================= */

std::size_t MemoryManager::allocate(int pid, std::size_t size, std::string& reason)
{
    std::lock_guard<std::mutex> lock(mtx);

    if (size == 0)
    {
        reason = "size must be greater than 0";
        return Allocator::kInvalidAddress;
    }

    // Quota is charged on the aligned size, which is what actually leaves the
    // pool.
    const std::size_t want = Allocator::alignUp(size);

    if (!sandbox.canAllocate(pid, want, reason))
        return Allocator::kInvalidAddress;

    const std::size_t base = allocator.allocate(pid, want);

    if (base == Allocator::kInvalidAddress)
    {
        reason = "out of memory (largest free block is " +
                 std::to_string(allocator.largestFreeBlock()) + " B)";
        return Allocator::kInvalidAddress;
    }

    sandbox.onAllocated(pid, want);

    return base;
}

bool MemoryManager::release(int pid, std::size_t base, std::string& reason)
{
    std::lock_guard<std::mutex> lock(mtx);

    const MemoryBlock* block = allocator.blockAt(base);

    if (block == nullptr || block->base != base)
    {
        reason = "no block starts at that address";
        return false;
    }

    if (!block->used)
    {
        reason = "block is already free";
        return false;
    }

    if (block->ownerPid != pid && pid != Sandbox::kKernelPid)
    {
        reason = "block is owned by task " + std::to_string(block->ownerPid);
        return false;
    }

    const int         owner = block->ownerPid;
    const std::size_t size  = block->size;

    if (!allocator.release(base, owner))
    {
        reason = "allocator refused the release";
        return false;
    }

    sandbox.onReleased(owner, size);

    return true;
}

std::size_t MemoryManager::releaseAll(int pid)
{
    std::lock_guard<std::mutex> lock(mtx);

    const std::size_t reclaimed = allocator.releaseAll(pid);

    sandbox.forget(pid);

    return reclaimed;
}

/* =========================
   Sandboxed access
   ========================= */

AccessResult MemoryManager::access(int pid, std::size_t addr, std::size_t size) const
{
    std::lock_guard<std::mutex> lock(mtx);

    const MemoryBlock* block = allocator.blockAt(addr);

    if (block == nullptr || !block->used)
        return AccessResult::UNMAPPED;

    const AccessResult verdict = sandbox.checkAccess(pid, block->ownerPid);

    if (verdict != AccessResult::OK)
        return verdict;

    if (size == 0 || addr + size > block->base + block->size)
        return AccessResult::OUT_OF_BOUNDS;

    return AccessResult::OK;
}

/* =========================
   Configuration
   ========================= */

void MemoryManager::setStrategy(AllocStrategy s)
{
    std::lock_guard<std::mutex> lock(mtx);
    allocator.setStrategy(s);
}

AllocStrategy MemoryManager::getStrategy() const
{
    std::lock_guard<std::mutex> lock(mtx);
    return allocator.getStrategy();
}

void MemoryManager::setQuota(int pid, std::size_t bytes)
{
    std::lock_guard<std::mutex> lock(mtx);
    sandbox.setQuota(pid, bytes);
}

std::size_t MemoryManager::quotaOf(int pid) const
{
    std::lock_guard<std::mutex> lock(mtx);
    return sandbox.quotaOf(pid);
}

std::size_t MemoryManager::usedBy(int pid) const
{
    std::lock_guard<std::mutex> lock(mtx);
    return sandbox.usedBy(pid);
}

MemoryStats MemoryManager::stats() const
{
    std::lock_guard<std::mutex> lock(mtx);

    MemoryStats s{};
    s.total         = allocator.totalBytes();
    s.used          = allocator.usedBytes();
    s.free          = allocator.freeBytes();
    s.largestFree   = allocator.largestFreeBlock();
    s.blocks        = allocator.blockCount();
    s.fragmentation = allocator.fragmentation();

    return s;
}

/* =========================
   Reporting
   ========================= */

void MemoryManager::report() const
{
    std::lock_guard<std::mutex> lock(mtx);
    std::lock_guard<std::mutex> consoleLock(gConsoleMutex);

    const std::size_t total = allocator.totalBytes();
    const std::size_t used  = allocator.usedBytes();

    const double percent = total == 0
        ? 0.0
        : (double)used * 100.0 / (double)total;

    std::cout << "Memory\n";
    std::cout << "------\n";
    std::cout << "Total     : " << total << " B\n";
    std::cout << "Used      : " << used << " B ("
              << std::fixed << std::setprecision(1) << percent << "%)\n";
    std::cout << "Free      : " << allocator.freeBytes() << " B\n";
    std::cout << "Largest   : " << allocator.largestFreeBlock() << " B\n";
    std::cout << "Blocks    : " << allocator.blockCount() << "\n";
    std::cout << "Fragment  : "
              << std::fixed << std::setprecision(2)
              << allocator.fragmentation() << "\n";
    std::cout << "Strategy  : " << strategyToString(allocator.getStrategy()) << "\n";

    const auto& usage = sandbox.usage();

    if (usage.empty())
        return;

    std::cout << "\nPer task\n";
    std::cout << "PID   USED       QUOTA\n";
    std::cout << "-------------------------\n";

    for (const auto& entry : usage)
    {
        std::cout << std::left
                  << std::setw(6)  << entry.first
                  << std::setw(11) << (std::to_string(entry.second) + " B")
                  << (std::to_string(sandbox.quotaOf(entry.first)) + " B")
                  << "\n";
    }
}

void MemoryManager::dumpMap() const
{
    std::lock_guard<std::mutex> lock(mtx);
    std::lock_guard<std::mutex> consoleLock(gConsoleMutex);

    std::cout << "BASE      END       SIZE       STATE   OWNER\n";
    std::cout << "-------------------------------------------\n";

    for (const auto& b : allocator.blocks())
    {
        std::cout << std::left
                  << std::setw(10) << hex(b.base)
                  << std::setw(10) << hex(b.base + b.size)
                  << std::setw(11) << (std::to_string(b.size) + " B")
                  << std::setw(8)  << (b.used ? "USED" : "FREE");

        if (b.used)
            std::cout << b.ownerPid;
        else
            std::cout << "-";

        std::cout << "\n";
    }
}
