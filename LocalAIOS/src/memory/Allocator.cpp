#include "memory/Allocator.h"

/* =========================
   Strategy helpers
   ========================= */

std::string strategyToString(AllocStrategy s)
{
    switch (s)
    {
        case AllocStrategy::FIRST_FIT: return "FIRST_FIT";
        case AllocStrategy::BEST_FIT:  return "BEST_FIT";
        case AllocStrategy::WORST_FIT: return "WORST_FIT";
    }

    return "UNKNOWN";
}

bool parseStrategy(const std::string& text, AllocStrategy& out)
{
    if (text == "first" || text == "first_fit" || text == "FIRST_FIT")
    {
        out = AllocStrategy::FIRST_FIT;
        return true;
    }

    if (text == "best" || text == "best_fit" || text == "BEST_FIT")
    {
        out = AllocStrategy::BEST_FIT;
        return true;
    }

    if (text == "worst" || text == "worst_fit" || text == "WORST_FIT")
    {
        out = AllocStrategy::WORST_FIT;
        return true;
    }

    return false;
}

/* =========================
   Construction
   ========================= */

Allocator::Allocator(std::size_t totalBytes, AllocStrategy s)
    : total(alignUp(totalBytes)),
      strategy(s)
{
    pool.push_back(MemoryBlock{ 0, total, false, kNoOwner });
}

std::size_t Allocator::alignUp(std::size_t size)
{
    return (size + kAlignment - 1) / kAlignment * kAlignment;
}

/* =========================
   Allocation
   ========================= */

// Picks the index of the free block the current strategy prefers, or -1.
int Allocator::findFreeBlock(std::size_t size) const
{
    int chosen = -1;

    for (std::size_t i = 0; i < pool.size(); ++i)
    {
        const MemoryBlock& b = pool[i];

        if (b.used || b.size < size)
            continue;

        // The first match already wins, no need to scan the rest.
        if (strategy == AllocStrategy::FIRST_FIT)
            return (int)i;

        if (chosen == -1)
        {
            chosen = (int)i;
            continue;
        }

        const std::size_t best = pool[(std::size_t)chosen].size;

        switch (strategy)
        {
            case AllocStrategy::FIRST_FIT:
                break;

            case AllocStrategy::BEST_FIT:
                if (b.size < best)
                    chosen = (int)i;
                break;

            case AllocStrategy::WORST_FIT:
                if (b.size > best)
                    chosen = (int)i;
                break;
        }
    }

    return chosen;
}

std::size_t Allocator::allocate(int pid, std::size_t size)
{
    if (size == 0)
        return kInvalidAddress;

    const std::size_t want = alignUp(size);

    const int index = findFreeBlock(want);

    if (index == -1)
        return kInvalidAddress;

    const std::size_t i = (std::size_t)index;

    const std::size_t base      = pool[i].base;
    const std::size_t leftover  = pool[i].size - want;

    pool[i].size     = want;
    pool[i].used     = true;
    pool[i].ownerPid = pid;

    // Split the tail off into a new free block when anything is left over.
    if (leftover > 0)
    {
        MemoryBlock tail{ base + want, leftover, false, kNoOwner };
        pool.insert(pool.begin() + (long)i + 1, tail);
    }

    return base;
}

/* =========================
   Release
   ========================= */

bool Allocator::release(std::size_t base, int pid)
{
    for (auto& b : pool)
    {
        if (b.base != base)
            continue;

        if (!b.used || b.ownerPid != pid)
            return false;

        b.used     = false;
        b.ownerPid = kNoOwner;

        coalesce();
        return true;
    }

    return false;
}

std::size_t Allocator::releaseAll(int pid)
{
    std::size_t reclaimed = 0;

    for (auto& b : pool)
    {
        if (b.used && b.ownerPid == pid)
        {
            reclaimed += b.size;
            b.used     = false;
            b.ownerPid = kNoOwner;
        }
    }

    if (reclaimed > 0)
        coalesce();

    return reclaimed;
}

// Merges neighbouring free blocks so a freed region can be reused whole.
void Allocator::coalesce()
{
    for (std::size_t i = 0; i + 1 < pool.size(); )
    {
        if (!pool[i].used && !pool[i + 1].used)
        {
            pool[i].size += pool[i + 1].size;
            pool.erase(pool.begin() + (long)i + 1);
        }
        else
        {
            ++i;
        }
    }
}

/* =========================
   Queries
   ========================= */

void Allocator::setStrategy(AllocStrategy s)
{
    strategy = s;
}

AllocStrategy Allocator::getStrategy() const
{
    return strategy;
}

std::size_t Allocator::totalBytes() const
{
    return total;
}

std::size_t Allocator::usedBytes() const
{
    std::size_t used = 0;

    for (const auto& b : pool)
        if (b.used)
            used += b.size;

    return used;
}

std::size_t Allocator::freeBytes() const
{
    return total - usedBytes();
}

std::size_t Allocator::largestFreeBlock() const
{
    std::size_t largest = 0;

    for (const auto& b : pool)
        if (!b.used && b.size > largest)
            largest = b.size;

    return largest;
}

std::size_t Allocator::blockCount() const
{
    return pool.size();
}

double Allocator::fragmentation() const
{
    const std::size_t freeTotal = freeBytes();

    if (freeTotal == 0)
        return 0.0;

    const double largest = (double)largestFreeBlock();

    return 1.0 - largest / (double)freeTotal;
}

const MemoryBlock* Allocator::blockAt(std::size_t addr) const
{
    for (const auto& b : pool)
        if (addr >= b.base && addr < b.base + b.size)
            return &b;

    return nullptr;
}

const std::vector<MemoryBlock>& Allocator::blocks() const
{
    return pool;
}
