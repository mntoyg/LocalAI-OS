#include "Kernel/Syscall.h"
#include "core/Kernel.h"

int Syscall::handle(Kernel& kernel, int number, int arg1, int arg2) 
{
    switch (number)
    {
        case SYS_PS:
            kernel.ps();
            break;
            
        case SYS_KILL:
            kernel.kill(arg1);
            break;
            
        case SYS_SLEEP:
            kernel.sleepTask(arg1, arg2);
            break;
            
        case SYS_WAKE:
            kernel.wakeTask(arg1);
            break;
        
        case SYS_TOP:
            kernel.top();
            break;

        default:
            return -1;
    } 

    return 0;
}