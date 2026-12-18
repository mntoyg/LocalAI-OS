#include "core/SchedulerV2.h"

#include <condition_variable>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>
#include <vector>

class CoutCapture {
private:
    std::ostringstream output;
    std::streambuf* original;

public:
    CoutCapture()
        : original(std::cout.rdbuf(output.rdbuf())) {}

    ~CoutCapture()
    {
        std::cout.rdbuf(original);
    }

    std::string str() const
    {
        return output.str();
    }
};

class SynchronizedStringBuffer : public std::streambuf {
private:
    mutable std::mutex mutex;
    std::string output;

protected:
    int_type overflow(int_type character) override
    {
        if (traits_type::eq_int_type(character, traits_type::eof()))
            return traits_type::not_eof(character);

        std::lock_guard<std::mutex> lock(mutex);
        output.push_back(traits_type::to_char_type(character));
        return character;
    }

    std::streamsize xsputn(const char* data, std::streamsize size) override
    {
        std::lock_guard<std::mutex> lock(mutex);
        output.append(data, static_cast<std::size_t>(size));
        return size;
    }

public:
    std::string str() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return output;
    }
};

class ConcurrentCoutCapture {
private:
    SynchronizedStringBuffer output;
    std::streambuf* original;

public:
    ConcurrentCoutCapture()
        : original(std::cout.rdbuf(&output)) {}

    ~ConcurrentCoutCapture()
    {
        std::cout.rdbuf(original);
    }

    std::string str() const
    {
        return output.str();
    }
};

class ThreadGate {
private:
    std::mutex mutex;
    std::condition_variable condition;
    std::size_t waiting = 0;
    const std::size_t participants;
    bool released = false;

public:
    explicit ThreadGate(std::size_t participantCount)
        : participants(participantCount) {}

    void wait()
    {
        std::unique_lock<std::mutex> lock(mutex);
        ++waiting;
        condition.notify_all();
        condition.wait(lock, [this]() { return released; });
    }

    void releaseWhenReady()
    {
        std::unique_lock<std::mutex> lock(mutex);
        condition.wait(lock, [this]() { return waiting == participants; });
        released = true;
        condition.notify_all();
    }
};

template <typename Action>
std::string captureOutput(Action action)
{
    CoutCapture capture;
    action();
    return capture.str();
}

void check(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testSelectsLowestVruntime()
{
    SchedulerV2 scheduler;

    Task higherVruntime(1, "Higher", 1);
    higherVruntime.addVruntime(6);
    Task lowerVruntime(2, "Lower", 1);
    lowerVruntime.addVruntime(2);

    scheduler.addTask(higherVruntime);
    scheduler.addTask(lowerVruntime);

    const std::string firstOutput = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });
    check(firstOutput.find("PID      : 2") != std::string::npos,
          "next() should select the READY task with the lowest vruntime");
    check(firstOutput.find("NAME     : Lower") != std::string::npos,
          "top() should report the task with the lowest vruntime");
}

void testNextSelectsLowerVruntimeAfterDispatch()
{
    SchedulerV2 scheduler;

    Task first(1, "A", 1);
    Task second(2, "B", 1);

    scheduler.addTask(first);
    scheduler.addTask(second);

    const std::string firstOutput = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });
    check(firstOutput.find("PID      : 1") != std::string::npos,
          "the first task should win the initial equal-vruntime tie");
    check(firstOutput.find("NAME     : A") != std::string::npos,
          "top() should report task A after the first dispatch");
    check(firstOutput.find("Running: A (vruntime=1)") != std::string::npos,
          "the first dispatch should increment task A's vruntime");

    const std::string secondOutput = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });
    check(secondOutput.find("PID      : 2") != std::string::npos,
          "the second dispatch should select task B with lower vruntime");
    check(secondOutput.find("NAME     : B") != std::string::npos,
          "top() should report task B after its lower-vruntime selection");
}

void testTiesUseCurrentVectorOrder()
{
    SchedulerV2 scheduler;

    Task firstInVector(20, "First", 1);
    firstInVector.addVruntime(4);
    Task secondInVector(10, "Second", 1);
    secondInVector.addVruntime(4);

    scheduler.addTask(firstInVector);
    scheduler.addTask(secondInVector);

    const std::string output = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });
    check(output.find("PID      : 20") != std::string::npos,
          "equal vruntime should keep the first task in vector order");
    check(output.find("NAME     : First") != std::string::npos,
          "top() should report the first task in vector order on a tie");
}

void testEmptySchedulerHasNoRunningTask()
{
    SchedulerV2 scheduler;

    const std::string output = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });
    check(output.find("No READY tasks") != std::string::npos,
          "an empty scheduler should report that no READY tasks exist");
    check(output.find("No running task") != std::string::npos,
          "an empty scheduler should report no running task");
    check(output.find("Running Task") == std::string::npos,
          "an empty scheduler should not report a running task");
}

void testNonReadyTasksAreNotSelected()
{
    SchedulerV2 scheduler;

    Task sleeping(1, "Sleeping", 1);
    sleeping.setState(TaskState::SLEEPING);
    Task terminated(2, "Terminated", 1);
    terminated.setState(TaskState::TERMINATED);
    scheduler.addTask(sleeping);
    scheduler.addTask(terminated);

    const std::string output = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });
    check(output.find("No READY tasks") != std::string::npos,
          "sleeping and terminated tasks should leave no READY task");
    check(output.find("No running task") != std::string::npos,
          "non-READY tasks should leave no running task");
    check(output.find("Running Task") == std::string::npos,
          "top() should not report a non-READY task as running");
    check(output.find("Running: Sleeping") == std::string::npos,
          "a sleeping task should not be selected");
    check(output.find("Running: Terminated") == std::string::npos,
          "a terminated task should not be selected");
}

void testSequentialSchedulerLifecycle()
{
    SchedulerV2 scheduler;
    ConcurrentCoutCapture output;

    check(!scheduler.isRunning(),
          "a new scheduler should begin stopped");

    scheduler.start();
    check(scheduler.isRunning(),
          "start() should transition a stopped scheduler to running");

    scheduler.start();
    check(scheduler.isRunning(),
          "a sequential duplicate start should leave the scheduler running");
    check(output.str().find("Scheduler is already running") != std::string::npos,
          "a sequential duplicate start should report that it was ignored");

    scheduler.stop();
    check(!scheduler.isRunning(),
          "stop() should transition a running scheduler to stopped");

    scheduler.stop();
    check(!scheduler.isRunning(),
          "a repeated stop should leave the scheduler stopped");

    scheduler.start();
    check(scheduler.isRunning(),
          "a stopped scheduler should be startable again");

    scheduler.stop();
    check(!scheduler.isRunning(),
          "the restarted scheduler should stop cleanly");
}

void testStoppingStoppedSchedulerPreservesManualDispatch()
{
    SchedulerV2 scheduler;
    scheduler.addTask(Task(1, "Manual", 1));
    scheduler.next();

    const std::string output = captureOutput([&]() {
        scheduler.stop();
        scheduler.top();
    });
    check(output.find("NAME     : Manual") != std::string::npos &&
              output.find("STATE    : RUNNING") != std::string::npos,
          "stop on a scheduler without a worker should preserve manual dispatch");
}

void testDestroyingRunningSchedulerJoinsWorker()
{
    {
        SchedulerV2 scheduler;
        scheduler.start();
        check(scheduler.isRunning(),
              "the scheduler should be running before destruction");
    }
}

std::size_t countOccurrences(const std::string& text,
                             const std::string& needle)
{
    std::size_t count = 0;
    std::size_t position = 0;
    while ((position = text.find(needle, position)) != std::string::npos)
    {
        ++count;
        position += needle.size();
    }
    return count;
}

void testConcurrentStartsCreateOneWorker()
{
    constexpr std::size_t callerCount = 12;
    constexpr int repetitions = 8;

    ConcurrentCoutCapture output;
    for (int repetition = 0; repetition < repetitions; ++repetition)
    {
        SchedulerV2 scheduler;
        ThreadGate startGate(callerCount);
        std::vector<std::thread> starters;
        starters.reserve(callerCount);

        for (std::size_t i = 0; i < callerCount; ++i)
        {
            starters.emplace_back([&scheduler, &startGate]() {
                startGate.wait();
                scheduler.start();
            });
        }

        startGate.releaseWhenReady();
        for (std::thread& starter : starters)
            starter.join();

        check(scheduler.isRunning(),
              "concurrent starts should leave one scheduler worker running");

        ThreadGate stopGate(callerCount);
        std::vector<std::thread> stoppers;
        stoppers.reserve(callerCount);
        for (std::size_t i = 0; i < callerCount; ++i)
        {
            stoppers.emplace_back([&scheduler, &stopGate]() {
                stopGate.wait();
                scheduler.stop();
            });
        }
        stopGate.releaseWhenReady();
        for (std::thread& stopper : stoppers)
            stopper.join();

        check(!scheduler.isRunning(),
              "concurrent stops should leave the scheduler stopped");
    }

    check(countOccurrences(output.str(), "[Scheduler] Finished execution") ==
              repetitions,
          "concurrent starts should create exactly one worker per scheduler");
}

void testConcurrentStartAndStopCallsSerialize()
{
    constexpr std::size_t callerCount = 12;
    constexpr std::size_t startCallers = callerCount / 2;
    constexpr int repetitions = 4;

    for (int repetition = 0; repetition < repetitions; ++repetition)
    {
        SchedulerV2 scheduler;
        scheduler.start();

        ThreadGate gate(callerCount);
        std::vector<std::thread> callers;
        callers.reserve(callerCount);
        for (std::size_t i = 0; i < callerCount; ++i)
        {
            callers.emplace_back([&scheduler, &gate, i, startCallers]() {
                gate.wait();
                if (i < startCallers)
                    scheduler.start();
                else
                    scheduler.stop();
            });
        }

        gate.releaseWhenReady();
        for (std::thread& caller : callers)
            caller.join();

        scheduler.stop();
        check(!scheduler.isRunning(),
              "serialized concurrent start and stop calls should be stoppable");
    }
}

int main()
{
    testSelectsLowestVruntime();
    testNextSelectsLowerVruntimeAfterDispatch();
    testTiesUseCurrentVectorOrder();
    testEmptySchedulerHasNoRunningTask();
    testNonReadyTasksAreNotSelected();
    testSequentialSchedulerLifecycle();
    testStoppingStoppedSchedulerPreservesManualDispatch();
    testDestroyingRunningSchedulerJoinsWorker();
    testConcurrentStartsCreateOneWorker();
    testConcurrentStartAndStopCallsSerialize();
    return 0;
}
