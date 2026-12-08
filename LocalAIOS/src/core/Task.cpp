#include "core/Task.h"
#include <iostream>
#include <limits>

Task::Task(int p, const std::string& n , int pr) 
    : pid(p),
      name(n),
      priority(pr),
      state(TaskState::READY),
      vruntime(0),
      runtimeTicks(0),
      sleepTicks(0) {}


int Task::getPid() const {
    return pid;
}

const std::string& Task::getName() const {
    return name;
}

int Task::getPriority() const {
    return priority;
}

TaskState Task::getState() const {
    return state;
}

long Task::getVruntime() const {
    return vruntime;
}

void Task::setSleepTicks(int ticks) {
    sleepTicks = ticks;
    if (ticks > 0) {
        state = TaskState::SLEEPING;
    }
}

int Task::getSleepTicks() const {
    return sleepTicks;
}

void Task::tick() {
    if (state == TaskState::SLEEPING && sleepTicks > 0) {
        sleepTicks--;
        if (sleepTicks == 0) {
            state = TaskState::READY;
        }
    }
}

void Task::setState(TaskState s) {
    state = s;
}

void Task::addVruntime(long v) {
    const long maxVruntime = std::numeric_limits<long>::max();
    const long minVruntime = std::numeric_limits<long>::lowest();

    if (v > 0 && vruntime > maxVruntime - v) {
        vruntime = maxVruntime;
    } else if (v < 0 && vruntime < minVruntime - v) {
        vruntime = minVruntime;
    } else {
        vruntime += v;
    }
}

void Task::execute() {
    std::cout << "[Task] Executing: "
              << name
              << " (vruntime=" << vruntime << ")\n";
}
 
void Task::addRuntime(long ticks) {
    runtimeTicks += ticks;
}

long Task::getRuntime() const {
    return runtimeTicks;
}
