#pragma once

#include <cstddef>
#include <string>
#include <vector>

/*
    Allocator - the raw allocation algorithm over one linear pool of simulated
    memory. It knows nothing about tasks beyond the owner pid stored on each
    block, and it does no locking: MemoryManager owns the mutex.
*/

enum class AllocStrategy
{
    FIRST_FIT,
    BEST_FIT,
    WORST_FIT
};

std::string strategyToString(AllocStrategy s);
bool parseStrategy(const std::string& text, AllocStrategy& out);

struct MemoryBlock
{
    std::size_t base;
    std::size_t size;
    bool        used;
    int         ownerPid;   // kNoOwner while free
};

class Allocator
{
public:
    static constexpr std::size_t kInvalidAddress = static_cast<std::size_t>(-1);
    static constexpr std::size_t kAlignment      = 8;
    static constexpr int         kNoOwner        = -1;

    Allocator(std::size_t totalBytes, AllocStrategy strategy);

    // Rounds size up to kAlignment. Returns kInvalidAddress if nothing fits.
    std::size_t allocate(int pid, std::size_t size);

    // Frees the block starting exactly at base. Fails when base is not a block
    // start, the block is already free, or pid does not own it.
    bool release(std::size_t base, int pid);

    // Frees every block owned by pid. Returns the number of bytes reclaimed.
    std::size_t releaseAll(int pid);

    void          setStrategy(AllocStrategy s);
    AllocStrategy getStrategy() const;

    std::size_t totalBytes() const;
    std::size_t usedBytes() const;
    std::size_t freeBytes() const;
    std::size_t largestFreeBlock() const;
    std::size_t blockCount() const;

    // 0.0 when the free space is one contiguous run, approaching 1.0 as it
    // shatters into many small holes.
    double fragmentation() const;

    // Block containing addr, or nullptr when addr is outside the pool.
    const MemoryBlock* blockAt(std::size_t addr) const;

    const std::vector<MemoryBlock>& blocks() const;

    static std::size_t alignUp(std::size_t size);

private:
    std::vector<MemoryBlock> pool;
    std::size_t              total;
    AllocStrategy            strategy;

    int  findFreeBlock(std::size_t size) const;
    void coalesce();
};
