#pragma once

enum SyscallNumber
{
    SYS_PS = 1,
    SYS_KILL,
    SYS_SLEEP,
    SYS_WAKE,
    SYS_TOP 
};

class Kernel;

class Syscall
{
public:
    static int handle(Kernel& kernel, int number, int arg1 = 0, int arg2 = 0);
};