#pragma once

#include <string>
#include <ctime>
#include "core/SchedulerV2.h"

class Kernel {
public:
    Kernel();
    ~Kernel();  // ✅ สำคัญมาก (แก้ error destructor)

    void boot();
    void showOSInfo() const;

    void startScheduler();
    void stopScheduler();
    bool schedulerRunning() const;

    void ps();
    void ps(const std::string& keyword);

    bool sleepTask(int pid, int ticks);
    bool wakeTask(int pid);

    void next();
    void kill(int pid);
    void kill9(int pid);
    void top();

    long getUptime() const;

private:
    SchedulerV2 scheduler;
    std::time_t bootTime;   // 🔥 ย้ายมา private
};