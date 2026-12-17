#include "core/SchedulerV2.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <streambuf>
#include <stdexcept>
#include <string>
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

void checkSelectedTask(SchedulerV2& scheduler,
                       int expectedPid,
                       const std::string& expectedName,
                       const std::string& message)
{
    const std::string output = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });

    check(output.find("PID      : " + std::to_string(expectedPid)) != std::string::npos,
          message + " (PID)");
    check(output.find("NAME     : " + expectedName) != std::string::npos,
          message + " (name)");
}

bool taskShowsState(const std::string& output,
                   const std::string& taskName,
                   const std::string& state)
{
    const std::size_t taskPosition = output.find(taskName);
    if (taskPosition == std::string::npos)
        return false;

    const std::size_t lineEnd = output.find('\n', taskPosition);
    const std::size_t statePosition = output.find(state, taskPosition);
    return statePosition != std::string::npos &&
           (lineEnd == std::string::npos || statePosition < lineEnd);
}

void testEnumOrdinalsRemainStable()
{
    check(static_cast<int>(SchedulerPolicy::FIFO) == 0,
          "FIFO ordinal should remain 0");
    check(static_cast<int>(SchedulerPolicy::PRIORITY) == 1,
          "PRIORITY ordinal should remain 1");
    check(static_cast<int>(SchedulerPolicy::ROUND_ROBIN) == 2,
          "ROUND_ROBIN ordinal should remain 2");
    check(static_cast<int>(SchedulerPolicy::AI_ADAPTIVE) == 3,
          "AI_ADAPTIVE ordinal should remain 3");
    check(static_cast<int>(SchedulerPolicy::CFS_LITE) == 4,
          "CFS_LITE should be appended after existing policy ordinals");
}

void testFifoUsesInsertionOrderAndCanReselectFirstTask()
{
    SchedulerV2 scheduler(SchedulerPolicy::FIFO);
    check(scheduler.policyName() == "FIFO",
          "policyName should report the selected in-process policy");
    scheduler.addTask(Task(1, "First", 1));
    scheduler.addTask(Task(2, "Second", 100));

    checkSelectedTask(scheduler, 1, "First",
                      "FIFO should select the earliest added READY task");
    checkSelectedTask(scheduler, 1, "First",
                      "FIFO should keep selecting the earliest READY task");
}

void testDefaultPolicyNamePreservesCfsLiteDisplay()
{
    SchedulerV2 scheduler;
    check(scheduler.policyName() == "CFS-lite",
          "the default policy display should remain CFS-lite");
}

void testPriorityUsesHighestValueAndInsertionOrderForTies()
{
    SchedulerV2 scheduler(SchedulerPolicy::PRIORITY);
    scheduler.addTask(Task(1, "Low", 1));
    scheduler.addTask(Task(2, "FirstHigh", 9));
    scheduler.addTask(Task(3, "SecondHigh", 9));

    checkSelectedTask(scheduler, 2, "FirstHigh",
                      "PRIORITY should select the highest numeric priority and keep the first tie");
}

void testPoliciesReturnNoSelectionForEmptyCandidates()
{
    const std::vector<SchedulerPolicy> policies = {
        SchedulerPolicy::CFS_LITE,
        SchedulerPolicy::FIFO,
        SchedulerPolicy::PRIORITY
    };

    for (SchedulerPolicy policy : policies)
    {
        SchedulerV2 scheduler(policy);
        const std::string output = captureOutput([&]() {
            scheduler.next();
            scheduler.top();
        });
        check(output.find("No READY tasks") != std::string::npos,
              policyToString(policy) + " should report an empty candidate set");
        check(output.find("No running task") != std::string::npos,
              policyToString(policy) + " should leave no running task");
    }
}

void testCfsLiteKeepsLongMaxVruntimeSchedulable()
{
    SchedulerV2 scheduler;
    Task maximumVruntime(1, "MaximumVruntime", 1);
    maximumVruntime.addVruntime(std::numeric_limits<long>::max());
    scheduler.addTask(maximumVruntime);

    const std::string output = captureOutput([&]() {
        scheduler.next();
        scheduler.top();
    });
    check(output.find("PID      : 1") != std::string::npos,
          "CFS-lite should keep a LONG_MAX vruntime task schedulable");
    check(output.find("NAME     : MaximumVruntime") != std::string::npos,
          "top() should report the LONG_MAX vruntime task");
    check(output.find("vruntime=" + std::to_string(std::numeric_limits<long>::max())) !=
              std::string::npos,
          "dispatch should saturate vruntime at LONG_MAX instead of overflowing");
}

void testVruntimeAdditionSaturatesAtLongMin()
{
    Task minimumVruntime(1, "MinimumVruntime", 1);
    minimumVruntime.addVruntime(std::numeric_limits<long>::lowest());
    minimumVruntime.addVruntime(-1);

    check(minimumVruntime.getVruntime() == std::numeric_limits<long>::lowest(),
          "vruntime addition should saturate at LONG_MIN instead of underflowing");

    Task inRangeVruntime(2, "InRangeVruntime", 1);
    inRangeVruntime.addVruntime(7);
    inRangeVruntime.addVruntime(-3);
    check(inRangeVruntime.getVruntime() == 4,
          "in-range vruntime additions should preserve their arithmetic result");
}

void testPoliciesReceiveOnlyReadyCandidates()
{
    const std::vector<SchedulerPolicy> policies = {
        SchedulerPolicy::CFS_LITE,
        SchedulerPolicy::FIFO,
        SchedulerPolicy::PRIORITY
    };

    for (SchedulerPolicy policy : policies)
    {
        SchedulerV2 scheduler(policy);
        Task sleeping(1, "SleepingHigh", 1000);
        sleeping.setState(TaskState::SLEEPING);
        Task terminated(2, "TerminatedHigh", 2000);
        terminated.setState(TaskState::TERMINATED);
        scheduler.addTask(sleeping);
        scheduler.addTask(terminated);
        scheduler.addTask(Task(3, "OnlyReady", -10));

        checkSelectedTask(scheduler, 3, "OnlyReady",
                          policyToString(policy) + " should select only from READY candidates");
    }
}

void testUnsupportedPoliciesFailClosed()
{
    const std::vector<SchedulerPolicy> policies = {
        SchedulerPolicy::ROUND_ROBIN,
        SchedulerPolicy::AI_ADAPTIVE
    };

    for (SchedulerPolicy policy : policies)
    {
        bool rejected = false;
        std::string error;
        try
        {
            SchedulerV2 scheduler(policy);
        }
        catch (const std::invalid_argument& exception)
        {
            rejected = true;
            error = exception.what();
        }

        check(rejected, "unsupported policies should throw during scheduler construction");
        check(error.find("Unsupported scheduler policy") != std::string::npos,
              "unsupported policies should provide a clear error");
    }
}

void testSleepWakeKillAndTickControlsRemainAvailable()
{
    SchedulerV2 scheduler(SchedulerPolicy::FIFO);
    scheduler.addTask(Task(1, "Controlled", 1));
    scheduler.addTask(Task(2, "Remaining", 1));

    check(scheduler.sleepTask(1, 2), "sleepTask should find a valid PID");
    check(!scheduler.sleepTask(99, 2), "sleepTask should reject an invalid PID");
    scheduler.tick();

    std::string output = captureOutput([&]() {
        scheduler.showTasks();
    });
    check(taskShowsState(output, "Controlled", "SLEEPING"),
          "a sleeping task should remain asleep before its countdown expires");

    scheduler.tick();
    output = captureOutput([&]() {
        scheduler.showTasks();
    });
    check(taskShowsState(output, "Controlled", "READY"),
          "tick should wake a task when its sleep countdown reaches zero");

    check(!scheduler.wakeTask(1), "wakeTask should reject a task that is already READY");
    check(!scheduler.wakeTask(99), "wakeTask should reject an invalid PID");
    check(scheduler.sleepTask(1, 2), "a READY task should be sleepable again");
    check(scheduler.wakeTask(1), "wakeTask should make a sleeping task READY");
    checkSelectedTask(scheduler, 1, "Controlled",
                      "FIFO should retain insertion order after the first task sleeps and wakes");
    check(scheduler.killTask(99) == false, "killTask should reject an invalid PID");
    check(scheduler.killTask(1), "killTask should terminate a valid task");
    check(!scheduler.hasTask(1), "a terminated task should not be reported as present");
    check(!scheduler.killTask(1), "killTask should reject an already terminated task");

    checkSelectedTask(scheduler, 2, "Remaining",
                      "the scheduler should continue selecting remaining tasks after kill");
}

void testSleepTaskRequiresAtLeastOneTick()
{
    SchedulerV2 scheduler(SchedulerPolicy::FIFO);
    scheduler.addTask(Task(1, "SleepBoundary", 1));

    check(!scheduler.sleepTask(1, 0),
          "sleepTask should reject a zero-tick duration");
    check(!scheduler.sleepTask(1, -1),
          "sleepTask should reject a negative duration");

    std::string output = captureOutput([&]() {
        scheduler.showTasks();
    });
    check(taskShowsState(output, "SleepBoundary", "READY"),
          "rejected sleep durations should leave a READY task unchanged");

    check(scheduler.sleepTask(1, 1),
          "sleepTask should accept the one-tick minimum");
    scheduler.tick();
    output = captureOutput([&]() {
        scheduler.showTasks();
    });
    check(taskShowsState(output, "SleepBoundary", "READY"),
          "a one-tick sleep should wake after one scheduler tick");
}

int main()
{
    testEnumOrdinalsRemainStable();
    testDefaultPolicyNamePreservesCfsLiteDisplay();
    testFifoUsesInsertionOrderAndCanReselectFirstTask();
    testPriorityUsesHighestValueAndInsertionOrderForTies();
    testPoliciesReturnNoSelectionForEmptyCandidates();
    testCfsLiteKeepsLongMaxVruntimeSchedulable();
    testVruntimeAdditionSaturatesAtLongMin();
    testPoliciesReceiveOnlyReadyCandidates();
    testUnsupportedPoliciesFailClosed();
    testSleepTaskRequiresAtLeastOneTick();
    testSleepWakeKillAndTickControlsRemainAvailable();
    return 0;
}
