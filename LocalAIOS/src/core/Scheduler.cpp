#include "core/Scheduler.h"
#include <iostream>
#include <memory>

Scheduler::Scheduler()
    : policy(SchedulerPolicy::FIFO) {}

void Scheduler::setPolicy(SchedulerPolicy p) {
    policy = p;
}

void Scheduler::submitTask(std::shared_ptr<Task> task) {
    tasks.push_back(task);
}

void Scheduler::runOnce() {
    if (tasks.empty()) {
        std::cout << "[Scheduler] No tasks to run\n";
        return;
    }

    auto task = tasks.front();
    tasks.erase(tasks.begin());

    std::cout << "[Scheduler] Running task: "
              << task->getName()
              << " | Policy: "
              << policyToString(policy)
              << "\n";

    task->execute();
}

void Scheduler::printPolicy() const {
    std::cout << "[Scheduler] Current Policy: "
              << policyToString(policy)
              << "\n";
}
