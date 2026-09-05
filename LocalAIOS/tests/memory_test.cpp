// Assert-based tests for the memory subsystem. No framework: build the
// memory_test target and run it, non-zero exit means something broke.

#include "memory/Allocator.h"
#include "memory/MemoryManager.h"
#include "memory/Sandbox.h"

#include <iostream>
#include <string>

namespace
{
    int failures = 0;
    int checks   = 0;

    void check(bool condition, const std::string& what)
    {
        ++checks;

        if (!condition)
        {
            ++failures;
            std::cout << "  FAIL: " << what << "\n";
        }
    }

    void section(const std::string& name)
    {
        std::cout << "[ " << name << " ]\n";
    }

    // Pool laid out so the three fit strategies each prefer a different hole:
    //   [0, 128)    free   128 B
    //   [128, 384)  used
    //   [384, 448)  free    64 B   <- exact fit for a 64 B request
    //   [448, 704)  used
    //   [704, 1024) free   320 B   <- largest
    Allocator makeHoledPool(AllocStrategy strategy)
    {
        Allocator a(1024, strategy);

        const std::size_t b1 = a.allocate(1, 128);
        a.allocate(1, 256);
        const std::size_t b3 = a.allocate(1, 64);
        a.allocate(1, 256);

        a.release(b1, 1);
        a.release(b3, 1);

        return a;
    }
}

int main()
{
    /* ---------- alignment ---------- */
    section("alignment");
    {
        Allocator a(1024, AllocStrategy::FIRST_FIT);

        const std::size_t base = a.allocate(1, 5);

        check(base == 0, "first allocation starts at 0");
        check(a.usedBytes() == 8, "5 B request is rounded up to the 8 B alignment");
        check(Allocator::alignUp(1) == 8, "alignUp(1) == 8");
        check(Allocator::alignUp(8) == 8, "alignUp(8) stays 8");
        check(Allocator::alignUp(9) == 16, "alignUp(9) == 16");
    }

    /* ---------- fit strategies ---------- */
    section("fit strategies");
    {
        Allocator first = makeHoledPool(AllocStrategy::FIRST_FIT);
        check(first.allocate(2, 64) == 0, "first fit takes the first hole that fits");

        Allocator best = makeHoledPool(AllocStrategy::BEST_FIT);
        check(best.allocate(2, 64) == 384, "best fit takes the tightest hole");

        Allocator worst = makeHoledPool(AllocStrategy::WORST_FIT);
        check(worst.allocate(2, 64) == 704, "worst fit takes the largest hole");
    }

    /* ---------- coalescing ---------- */
    section("coalescing");
    {
        Allocator a(1024, AllocStrategy::FIRST_FIT);

        const std::size_t b1 = a.allocate(1, 128);
        const std::size_t b2 = a.allocate(1, 128);
        a.allocate(1, 128);

        a.release(b1, 1);
        check(a.allocate(2, 256) == 384, "a 256 B request does not fit in a 128 B hole");

        a.release(384, 2);
        a.release(b2, 1);

        check(a.allocate(2, 256) == 0, "two adjacent freed blocks merge into one usable hole");
    }

    /* ---------- ownership on release ---------- */
    section("ownership");
    {
        Allocator a(1024, AllocStrategy::FIRST_FIT);

        const std::size_t base = a.allocate(1, 128);

        check(!a.release(base, 2), "another task cannot free a block it does not own");
        check(!a.release(base + 8, 1), "release only accepts the exact block start");
        check(a.release(base, 1), "the owner can free its own block");
        check(!a.release(base, 1), "a block cannot be freed twice");
    }

    /* ---------- releaseAll and exhaustion ---------- */
    section("releaseAll and exhaustion");
    {
        Allocator a(256, AllocStrategy::FIRST_FIT);

        a.allocate(1, 64);
        a.allocate(2, 64);
        a.allocate(1, 64);

        check(a.releaseAll(1) == 128, "releaseAll reclaims every block owned by the task");
        check(a.usedBytes() == 64, "the other task keeps its block");

        Allocator small(128, AllocStrategy::FIRST_FIT);
        small.allocate(1, 100);

        check(small.allocate(1, 64) == Allocator::kInvalidAddress,
              "an allocation that does not fit returns kInvalidAddress");
    }

    /* ---------- fragmentation metric ---------- */
    section("fragmentation");
    {
        Allocator fresh(1024, AllocStrategy::FIRST_FIT);
        check(fresh.fragmentation() == 0.0, "an untouched pool is not fragmented");

        Allocator holed = makeHoledPool(AllocStrategy::FIRST_FIT);
        check(holed.fragmentation() > 0.0, "scattered holes report fragmentation");
        check(holed.fragmentation() < 1.0, "fragmentation stays below 1.0");
    }

    /* ---------- sandbox quotas ---------- */
    section("quotas");
    {
        MemoryManager mm(1024, 256);
        std::string reason;

        check(mm.allocate(1, 200, reason) != Allocator::kInvalidAddress,
              "an allocation inside the quota succeeds");

        check(mm.allocate(1, 100, reason) == Allocator::kInvalidAddress,
              "an allocation past the quota is refused");
        check(reason.find("quota") != std::string::npos,
              "the refusal explains that the quota was hit");

        check(mm.usedBy(1) == 200, "a refused allocation is not charged to the task");

        mm.setQuota(1, 512);
        check(mm.allocate(1, 100, reason) != Allocator::kInvalidAddress,
              "raising the quota lets the same request through");

        check(mm.allocate(Sandbox::kKernelPid, 512, reason) != Allocator::kInvalidAddress,
              "the kernel is exempt from quotas");
    }

    /* ---------- sandboxed access ---------- */
    section("sandboxed access");
    {
        MemoryManager mm(1024, 1024);
        std::string reason;

        const std::size_t base = mm.allocate(1, 128, reason);

        check(mm.access(1, base, 128) == AccessResult::OK,
              "the owner may touch its whole block");
        check(mm.access(1, base, 129) == AccessResult::OUT_OF_BOUNDS,
              "reading past the end of the block is out of bounds");
        check(mm.access(2, base, 8) == AccessResult::FOREIGN,
              "another task is denied");
        check(mm.access(Sandbox::kKernelPid, base, 8) == AccessResult::OK,
              "the kernel may touch any mapped block");
        check(mm.access(1, 900, 8) == AccessResult::UNMAPPED,
              "an address in free space is unmapped");
        check(mm.access(1, 4096, 8) == AccessResult::UNMAPPED,
              "an address past the pool is unmapped");
    }

    /* ---------- manager level cleanup ---------- */
    section("cleanup");
    {
        MemoryManager mm(1024, 1024);
        std::string reason;

        mm.allocate(7, 128, reason);
        mm.allocate(7, 64, reason);

        check(mm.usedBy(7) == 192, "usage tracks both allocations");
        check(mm.releaseAll(7) == 192, "releaseAll reports the bytes reclaimed");
        check(mm.usedBy(7) == 0, "usage is cleared once the task is gone");
        check(mm.stats().used == 0, "the pool is empty again");
        check(mm.stats().blocks == 1, "the pool collapses back to a single free block");
    }

    /* ---------- release accounting ---------- */
    section("release accounting");
    {
        MemoryManager mm(1024, 1024);
        std::string reason;

        const std::size_t base = mm.allocate(3, 128, reason);

        check(!mm.release(4, base, reason), "a task cannot free another task's block");
        check(reason.find("owned by task 3") != std::string::npos,
              "the refusal names the real owner");
        check(mm.usedBy(3) == 128, "a refused free leaves the accounting alone");

        check(mm.release(3, base, reason), "the owner can free its block");
        check(mm.usedBy(3) == 0, "freeing gives the quota back");

        check(!mm.release(3, base, reason), "freeing twice is refused");
    }

    std::cout << "\n" << (checks - failures) << "/" << checks << " checks passed\n";

    if (failures > 0)
    {
        std::cout << failures << " FAILED\n";
        return 1;
    }

    std::cout << "all good\n";
    return 0;
}
