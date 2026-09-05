#include "core/SchedulerV2.h"
#include "utils/Console.h"
#include "utils/Logger.h"

#include <iostream>
#include <limits>
#include <iomanip>
#include <thread>
#include <chrono>

SchedulerV2::SchedulerV2()
    : runningIndex(-1),
      runnning(false),
      tickCounter(0) {}

SchedulerV2::~SchedulerV2()
{
    runnning = false;

    if (schedulerThread.joinable())
        schedulerThread.join();
}

bool SchedulerV2::isRunning() const
{
    return runnning.load();
}

void SchedulerV2::start()
{
    if (runnning.load())
    {
        std::lock_guard<std::mutex> lock(gConsoleMutex);
        std::cout << "[Kernel] Scheduler is already running.\n";
        return;
    }

    runnning = true;
    tickCounter = 0;

    schedulerThread = std::thread([this]()
    {
        while (runnning.load())
        {
            {
                std::lock_guard<std::mutex> lock(gConsoleMutex);
                std::cout << "\n[Scheduler] Tick "
                          << tickCounter
                          << "\n";
            }

            next();
            tick();

            tickCounter++;

            if (tickCounter >= 10)
            {
                runnning = false;
                break;
            }

            std::this_thread::sleep_for(
                std::chrono::milliseconds(800)
            );
        }

        {
            std::lock_guard<std::mutex> lock(gConsoleMutex);

            std::cout << "\n[Scheduler] Finished execution\n";
            std::cout << "LocalAIOS > " << std::flush;
        }
    });
}

void SchedulerV2::stop()
{
    if (!runnning.load())
        return;

    runnning = false;

    if (schedulerThread.joinable())
        schedulerThread.join();
}

void SchedulerV2::addTask(const Task& t)
{
    tasks.push_back(t);
}

void SchedulerV2::showTasks() const
{
    showTasks("");
}

void SchedulerV2::showTasks(const std::string& keyword) const
{
    std::lock_guard<std::mutex> lock(gConsoleMutex);

    std::cout << "PID   NAME           PRIORITY   STATE     CPU%   RUNTIME\n";
    std::cout << "---------------------------------------------------------\n";

    long totalRuntime = 0;

    for (const auto& t : tasks)
        totalRuntime += t.getRuntime();

    for (const auto& t : tasks)
    {
        if (!keyword.empty() &&
            t.getName().find(keyword) == std::string::npos)
            continue;

        std::string state;

        switch (t.getState())
        {
            case TaskState::READY: state = "READY"; break;
            case TaskState::RUNNING: state = "RUNNING"; break;
            case TaskState::SLEEPING: state = "SLEEPING"; break;
            case TaskState::TERMINATED: state = "TERMINATED"; break;
        }

        double cpu = 0.0;

        if (totalRuntime > 0)
            cpu = (double)t.getRuntime() * 100.0 / totalRuntime;

        std::cout
        << std::left
        << std::setw(5)  << t.getPid()
        << std::setw(15) << t.getName()
        << std::setw(10) << t.getPriority()
        << std::setw(12) << state
        << std::setw(6)  << std::fixed << std::setprecision(1) << cpu
        << t.getRuntime()
        << "\n";
    }
}

void SchedulerV2::next()
{
    int selected = -1;
    long minVruntime = std::numeric_limits<long>::max();

    for (size_t i = 0; i < tasks.size(); i++)
    {
        if (tasks[i].getState() == TaskState::READY &&
            tasks[i].getVruntime() < minVruntime)
        {
            minVruntime = tasks[i].getVruntime();
            selected = (int)i;
        }
    }

    if (selected == -1)
    {
        std::lock_guard<std::mutex> lock(gConsoleMutex);
        std::cout << "[Scheduler] No READY tasks\n";
        return;
    }

    runningIndex = selected;

    tasks[selected].setState(TaskState::RUNNING);

    {
        std::lock_guard<std::mutex> lock(gConsoleMutex);

        std::cout
        << "[Scheduler] Running: "
        << tasks[selected].getName()
        << " (vruntime="
        << tasks[selected].getVruntime()
        << ")\n";
    }

    tasks[selected].addRuntime(1);
    tasks[selected].addVruntime(1);

    tasks[selected].setState(TaskState::READY);

    runningIndex = -1;
}

void SchedulerV2::tick()
{
    for (auto& t : tasks)
        t.tick();
}

bool SchedulerV2::sleepTask(int pid, int ticks)
{
    for (auto& t : tasks)
    {
        if (t.getPid() == pid &&
            t.getState() != TaskState::TERMINATED)
        {
            t.setState(TaskState::SLEEPING);
            t.setSleepTicks(ticks);

            std::lock_guard<std::mutex> lock(gConsoleMutex);

            std::cout
            << "[Scheduler] Task "
            << pid
            << " sleeping for "
            << ticks
            << " ticks\n";

            return true;
        }
    }

    return false;
}

bool SchedulerV2::wakeTask(int pid)
{
    for (auto& t : tasks)
    {
        if (t.getPid() == pid &&
            t.getState() == TaskState::SLEEPING)
        {
            t.setState(TaskState::READY);
            t.setSleepTicks(0);


            std::lock_guard<std::mutex> lock(gConsoleMutex);

            std::cout
            << "[Scheduler] Task "
            << pid
            << " awakened\n";

            return true;
        }
    }

    return false;
}

bool SchedulerV2::killTask(int pid)
{
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].getPid() == pid &&
            tasks[i].getState() != TaskState::TERMINATED)
        {
            tasks[i].setState(TaskState::TERMINATED);

            if ((int)i == runningIndex)
                runningIndex = -1;

            return true;
        }
    }

    return false;
}

bool SchedulerV2::killTaskForce(int pid)
{
    return killTask(pid);
}

void SchedulerV2::top() const
{
    std::lock_guard<std::mutex> lock(gConsoleMutex);

    if (runningIndex == -1)
    {
        std::cout << "[top] No running task\n";
        return;
    }

    const Task& t = tasks[runningIndex];

    std::cout << "Running Task\n";
    std::cout << "------------\n";
    std::cout << "PID      : " << t.getPid() << "\n";
    std::cout << "NAME     : " << t.getName() << "\n";
    std::cout << "PRIORITY : " << t.getPriority() << "\n";
    std::cout << "STATE    : RUNNING\n";
}