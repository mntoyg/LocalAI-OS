#ifndef TASK_H
#define TASK_H

#include <string>

enum class TaskState {
    READY,
    RUNNING,
    SLEEPING,
    TERMINATED
};

class Task {
private:
    int pid;
    std::string name;
    int priority;
    TaskState state;

    long vruntime;
    long runtimeTicks;
    int sleepTicks;

public:
    Task(int p, const std::string& n, int pr);

    // ===== getters =====
    int getPid() const;
    const std::string& getName() const;
    int getPriority() const;
    TaskState getState() const;
    long getVruntime() const;
    long getRuntime() const;
    int getSleepTicks() const;

    // ===== setters / modifiers =====
    void setState(TaskState s);
    void addVruntime(long v);
    void addRuntime(long ticks);
    void setSleepTicks(int ticks);

    // ===== lifecycle =====
    void tick();
    void execute();
};

#endif
