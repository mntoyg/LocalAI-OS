#pragma once
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <memory>
#include "Task.h"
#include "SchedulerPolicy.h"

class SchedulerV2 {
private:
    // Demo run: 10 ticks at 800 ms, then the scheduler stops itself.
    static constexpr int kMaxTicks = 10;
    static constexpr int kTickMs   = 800;

    // guards tasks / runningIndex / tickCounter (touched by CLI + scheduler thread)
    mutable std::mutex mtx;
    // Serializes scheduler worker creation, joining, and lifecycle transitions.
    std::mutex lifecycleMutex;

    std::vector<Task> tasks;
    int runningIndex;
    int tickCounter;
    SchedulerPolicy configuredPolicy;

    std::atomic<bool> running;
    std::thread schedulerThread;
    std::unique_ptr<const ISchedulerSelectionPolicy> selectionPolicy;

    // ---- helpers: caller must already hold mtx ----
    void selectNextLocked();
    void tickAllLocked();
    void preemptCurrentLocked();

public:
    SchedulerV2();
    explicit SchedulerV2(SchedulerPolicy policy);
    SchedulerV2(SchedulerPolicy policy, const std::string& pluginPath);
    ~SchedulerV2();

    void start();
    void stop();

    // เพิ่ม task เข้า scheduler
    void addTask(const Task& t);

    // ps
    void showTasks() const;
    void showTasks(const std::string& keyword) const;

    int taskCount() const;

    // true while pid exists and has not been terminated
    bool hasTask(int pid) const;

    // CFS-lite scheduler (ใช้ vruntime)
    void next();
    void tick();

    bool sleepTask(int pid, int ticks);
    bool wakeTask(int pid);

    // kill
    bool killTask(int pid);
    bool killTaskForce(int pid);

    bool isRunning() const;
    std::string policyName() const;

    // top
    void top() const;
};
