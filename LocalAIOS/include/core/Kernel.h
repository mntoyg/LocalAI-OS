#pragma once

#include <string>
#include <ctime>
#include "core/SchedulerV2.h"
#include "memory/MemoryManager.h"

class Kernel {
public:
    Kernel();
    explicit Kernel(SchedulerPolicy policy);
    Kernel(SchedulerPolicy policy, const std::string& schedulerPluginPath);
    explicit Kernel(const std::string& schedulerPluginPath);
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

    // ===== memory =====
    void memReport() const;
    void memMap() const;
    void allocate(int pid, std::size_t size);
    void releaseMemory(int pid, std::size_t addr);
    void touch(int pid, std::size_t addr, std::size_t size);
    void setQuota(int pid, std::size_t bytes);
    bool setMemStrategy(const std::string& name);

private:
    void initialize();

    SchedulerV2   scheduler;
    MemoryManager memory;
    std::time_t bootTime;   // 🔥 ย้ายมา private
};
