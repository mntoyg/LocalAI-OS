#pragma once

#include <cstddef>

enum SyscallNumber
{
    SYS_PS = 1,
    SYS_KILL,
    SYS_SLEEP,
    SYS_WAKE,
    SYS_TOP,

    // memory
    SYS_ALLOC,
    SYS_FREE,
    SYS_MEMINFO,
    SYS_MEMMAP,
    SYS_TOUCH,
    SYS_QUOTA
};

class Kernel;

class Syscall
{
public:
    // Arguments are long so an address fits alongside a pid or a byte count.
    static int handle(Kernel& kernel,
                      int number,
                      long arg1 = 0,
                      long arg2 = 0,
                      long arg3 = 0);
};
