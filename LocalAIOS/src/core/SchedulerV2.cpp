#include "core/SchedulerV2.h"
#include "plugin/PluginLoader.h"
#include "utils/Console.h"

#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <thread>
#include <chrono>

// Lock order is lifecycleMutex -> mtx -> gConsoleMutex. Never acquire in reverse.

SchedulerV2::SchedulerV2()
    : runningIndex(-1),
      tickCounter(0),
      configuredPolicy(SchedulerPolicy::CFS_LITE),
      running(false),
      selectionPolicy(makeSchedulerSelectionPolicy(SchedulerPolicy::CFS_LITE)) {}

SchedulerV2::SchedulerV2(SchedulerPolicy policy)
    : runningIndex(-1),
      tickCounter(0),
      configuredPolicy(policy),
      running(false),
      selectionPolicy(makeSchedulerSelectionPolicy(policy)) {}

SchedulerV2::SchedulerV2(SchedulerPolicy policy, const std::string& pluginPath)
    : runningIndex(-1),
      tickCounter(0),
      configuredPolicy(policy),
      running(false),
      selectionPolicy(makeSchedulerSelectionPolicy(policy, pluginPath)) {}

SchedulerV2::~SchedulerV2()
{
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMutex);
    running = false;

    if (schedulerThread.joinable())
        schedulerThread.join();
}

bool SchedulerV2::isRunning() const
{
    return running.load();
}

std::string SchedulerV2::policyName() const
{
    std::lock_guard<std::mutex> lock(mtx);
    if (configuredPolicy == SchedulerPolicy::CFS_LITE)
        return "CFS-lite";

    if (configuredPolicy == SchedulerPolicy::AI_ADAPTIVE)
    {
        const auto* plugin = dynamic_cast<const PluginLoader*>(selectionPolicy.get());
        if (plugin != nullptr)
            return plugin->isLoaded() ? "AI_ADAPTIVE (plugin)"
                                      : "CFS_LITE (plugin fallback)";
    }
    return policyToString(configuredPolicy);
}

void SchedulerV2::start()
{
    std::unique_lock<std::mutex> lifecycleLock(lifecycleMutex);

    if (running.load())
    {
        lifecycleLock.unlock();
        std::lock_guard<std::mutex> lock(gConsoleMutex);
        std::cout << "[Kernel] Scheduler is already running.\n";
        return;
    }

    // A previous run may have stopped itself after kMaxTicks and left the
    // thread joinable. Assigning over a joinable thread calls std::terminate.
    if (schedulerThread.joinable())
        schedulerThread.join();

    {
        std::lock_guard<std::mutex> lock(mtx);
        tickCounter = 0;
    }

    running = true;

    schedulerThread = std::thread([this]()
    {
        while (running.load())
        {
            bool finished = false;

            {
                std::lock_guard<std::mutex> lock(mtx);

                {
                    std::lock_guard<std::mutex> consoleLock(gConsoleMutex);
                    std::cout << "\n[Scheduler] Tick "
                              << tickCounter
                              << "\n";
                }

                selectNextLocked();
                tickAllLocked();

                tickCounter++;

                if (tickCounter >= kMaxTicks)
                {
                    preemptCurrentLocked();
                    finished = true;
                }
            }

            if (finished)
            {
                running = false;
                break;
            }

            std::this_thread::sleep_for(
                std::chrono::milliseconds(kTickMs)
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
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMutex);
    const bool wasRunning = running.exchange(false);

    // Must not hold mtx here: the scheduler thread needs it to finish its tick.
    if (schedulerThread.joinable())
        schedulerThread.join();

    if (!wasRunning)
        return;

    std::lock_guard<std::mutex> lock(mtx);
    preemptCurrentLocked();
}

void SchedulerV2::addTask(const Task& t)
{
    std::lock_guard<std::mutex> lock(mtx);
    tasks.push_back(t);
}

int SchedulerV2::taskCount() const
{
    std::lock_guard<std::mutex> lock(mtx);
    return (int)tasks.size();
}

bool SchedulerV2::hasTask(int pid) const
{
    std::lock_guard<std::mutex> lock(mtx);

    for (const auto& t : tasks)
        if (t.getPid() == pid && t.getState() != TaskState::TERMINATED)
            return true;

    return false;
}

void SchedulerV2::showTasks() const
{
    showTasks("");
}

void SchedulerV2::showTasks(const std::string& keyword) const
{
    std::lock_guard<std::mutex> lock(mtx);
    std::lock_guard<std::mutex> consoleLock(gConsoleMutex);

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
            cpu = (double)t.getRuntime() * 100.0 / (double)totalRuntime;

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
    std::lock_guard<std::mutex> lock(mtx);
    selectNextLocked();
}

void SchedulerV2::tick()
{
    std::lock_guard<std::mutex> lock(mtx);
    tickAllLocked();
}

/* =========================
   Locked helpers
   ========================= */

// The selected task stays RUNNING until something preempts it, so that top
// has a task to report while the scheduler thread is ticking.
void SchedulerV2::preemptCurrentLocked()
{
    if (runningIndex >= 0 &&
        runningIndex < (int)tasks.size() &&
        tasks[runningIndex].getState() == TaskState::RUNNING)
    {
        tasks[runningIndex].setState(TaskState::READY);
    }

    runningIndex = -1;
}

void SchedulerV2::selectNextLocked()
{
    preemptCurrentLocked();

    std::vector<SchedulerCandidate> candidates;
    std::vector<std::size_t> taskIndices;
    candidates.reserve(tasks.size());
    taskIndices.reserve(tasks.size());

    for (size_t i = 0; i < tasks.size(); i++)
    {
        if (tasks[i].getState() == TaskState::READY)
        {
            candidates.push_back({
                tasks[i].getPid(),
                tasks[i].getPriority(),
                tasks[i].getVruntime()
            });
            taskIndices.push_back(i);
        }
    }

    const std::optional<std::size_t> selectedCandidate =
        selectionPolicy->select(candidates);
    if (!selectedCandidate)
    {
        std::lock_guard<std::mutex> consoleLock(gConsoleMutex);
        std::cout << "[Scheduler] No READY tasks\n";
        return;
    }

    if (*selectedCandidate >= taskIndices.size())
        throw std::logic_error("Scheduler policy returned an invalid candidate index");

    const std::size_t selected = taskIndices[*selectedCandidate];
    runningIndex = static_cast<int>(selected);

    tasks[selected].setState(TaskState::RUNNING);
    tasks[selected].addRuntime(1);
    tasks[selected].addVruntime(1);

    {
        std::lock_guard<std::mutex> consoleLock(gConsoleMutex);

        std::cout
        << "[Scheduler] Running: "
        << tasks[selected].getName()
        << " (vruntime="
        << tasks[selected].getVruntime()
        << ")\n";
    }
}

void SchedulerV2::tickAllLocked()
{
    for (auto& t : tasks)
        t.tick();
}

/* =========================
   Task control
   ========================= */

bool SchedulerV2::sleepTask(int pid, int ticks)
{
    if (ticks < 1)
        return false;

    std::lock_guard<std::mutex> lock(mtx);

    for (size_t i = 0; i < tasks.size(); ++i)
    {
        Task& t = tasks[i];

        if (t.getPid() == pid &&
            t.getState() != TaskState::TERMINATED)
        {
            t.setState(TaskState::SLEEPING);
            t.setSleepTicks(ticks);

            if ((int)i == runningIndex)
                runningIndex = -1;

            std::lock_guard<std::mutex> consoleLock(gConsoleMutex);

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
    std::lock_guard<std::mutex> lock(mtx);

    for (auto& t : tasks)
    {
        if (t.getPid() == pid &&
            t.getState() == TaskState::SLEEPING)
        {
            t.setSleepTicks(0);
            t.setState(TaskState::READY);

            std::lock_guard<std::mutex> consoleLock(gConsoleMutex);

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
    std::lock_guard<std::mutex> lock(mtx);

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
    std::lock_guard<std::mutex> lock(mtx);
    std::lock_guard<std::mutex> consoleLock(gConsoleMutex);

    if (runningIndex < 0 || runningIndex >= (int)tasks.size())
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
