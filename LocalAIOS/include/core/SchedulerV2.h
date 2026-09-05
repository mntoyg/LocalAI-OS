#pragma once
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include "Task.h"

class SchedulerV2 {
private:
    std::vector<Task> tasks;
    int runningIndex; 
    int tickCounter;

    std::atomic<bool> runnning;
    std::thread schedulerThread;
    std::thread worker;
    std::thread workerThread;
    std::mutex mtx;
    std::mutex coutMutex;

    void schedulerLoop();

public:
    SchedulerV2();
    ~SchedulerV2();

    void start();
    void stop();

    // เพิ่ม task เข้า scheduler
    void addTask(const Task& t);

    // ps
    void showTasks() const;
    void showTasks(const std::string& keyword) const;

    int taskCount() const { return tasks.size(); }
    void runNext();
    // CFS-lite scheduler (ใช้ vruntime)
    void next();
    void tick();

    bool sleepTask(int pid, int ticks);
    bool wakeTask(int pid);

    // kill
    bool killTask(int pid);
    bool killTaskForce(int pid);

    bool running();

    bool isRunning() const;

    // top
    void top() const;
};