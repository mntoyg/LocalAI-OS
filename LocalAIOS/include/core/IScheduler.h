#pragma once
#include "Task.h"

class IScheduler { 
public: 
    virtual void addTask(const Task& task) = 0;
    virtual void tick() = 0;
    virtual void showTasks() = 0;
    virtual ~IScheduler() = default;
};