#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <vector>
#include <memory>
#include "core/Task.h"
#include "core/SchedulerPolicy.h"

class Scheduler {
private:
    std::vector<std::shared_ptr<Task>> tasks;
    SchedulerPolicy policy;

public:
    Scheduler();

    void setPolicy(SchedulerPolicy p);
    void submitTask(std::shared_ptr<Task> task);

    void runOnce();
    void printPolicy() const;
};

#endif
