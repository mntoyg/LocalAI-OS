#include "kernel/Syscall.h"
#include "core/Kernel.h"

int Syscall::handle(Kernel& kernel, int number, long arg1, long arg2, long arg3)
{
    switch (number)
    {
        case SYS_PS:
            kernel.ps();
            break;

        case SYS_KILL:
            kernel.kill((int)arg1);
            break;

        case SYS_SLEEP:
            kernel.sleepTask((int)arg1, (int)arg2);
            break;

        case SYS_WAKE:
            kernel.wakeTask((int)arg1);
            break;

        case SYS_TOP:
            kernel.top();
            break;

        case SYS_ALLOC:
            kernel.allocate((int)arg1, (std::size_t)arg2);
            break;

        case SYS_FREE:
            kernel.releaseMemory((int)arg1, (std::size_t)arg2);
            break;

        case SYS_MEMINFO:
            kernel.memReport();
            break;

        case SYS_MEMMAP:
            kernel.memMap();
            break;

        case SYS_TOUCH:
            kernel.touch((int)arg1, (std::size_t)arg2, (std::size_t)arg3);
            break;

        case SYS_QUOTA:
            kernel.setQuota((int)arg1, (std::size_t)arg2);
            break;

        default:
            return -1;
    }

    return 0;
}
