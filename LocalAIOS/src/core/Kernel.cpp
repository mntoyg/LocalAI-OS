 #include "core/Kernel.h"
#include "core/Task.h"
#include "utils/Logger.h"
#include <iostream>
#include <ctime>

/* =========================
   Constructor
   ========================= */
Kernel::Kernel() {
    std::cout << "System booting...\n";

    bootTime = std::time(nullptr);

    scheduler.addTask(Task(1, "AIAnalyzer", 1));
    scheduler.addTask(Task(2, "VisionModule", 2));
    scheduler.addTask(Task(3, "Logger", 3));

    std::cout << "System Ready.\n";
}

/* =========================
   Destructor (SAFE & SILENT)
   ========================= */
Kernel::~Kernel() {
    // Destructor must NEVER print
    if (scheduler.isRunning()) {
        scheduler.stop();
    }
}

/* =========================
   State Check
   ========================= */
bool Kernel::schedulerRunning() const {
    return scheduler.isRunning();
}

/* =========================
   Boot Logger Mode
   ========================= */
void Kernel::boot() {
    Logger::getInstance().info("System booting...");
    Logger::getInstance().info("System Ready.");
}

/* =========================
   Uptime
   ========================= */
long Kernel::getUptime() const {
    return std::time(nullptr) - bootTime;
}

/* =========================
   Task Control
   ========================= */
bool Kernel::sleepTask(int pid, int ticks) {
    return scheduler.sleepTask(pid, ticks);
}

bool Kernel::wakeTask(int pid) {
    return scheduler.wakeTask(pid);
}

void Kernel::kill(int pid) {
    if (scheduler.killTask(pid)) {
        std::cout << "[Kernel] Task " << pid << " killed\n";
    } else {
        std::cout << "[Kernel] Task not found\n";
    }
}

void Kernel::kill9(int pid) {
    if (scheduler.killTaskForce(pid)) {
        std::cout << "[Kernel] Task " << pid << " force killed\n";
    } else {
        std::cout << "[Kernel] Task not found\n";
    }
}

/* =========================
   Process View
   ========================= */
void Kernel::ps() {
    scheduler.showTasks();
}

void Kernel::ps(const std::string& keyword) {
    scheduler.showTasks(keyword);
}

void Kernel::top() {
    scheduler.top();
}

/* =========================
   Scheduler Control
   ========================= */
void Kernel::startScheduler() {
    if (scheduler.isRunning()) {
        std::cout << "[Kernel] Scheduler already running.\n";
        return;
    }

    std::cout << "[Kernel] Starting preemptive scheduler...\n";
    scheduler.start();
}

void Kernel::stopScheduler() {
    if (!scheduler.isRunning()) {
        std::cout << "[Kernel] Scheduler already stopped.\n";
        return;
    }

    std::cout << "[Kernel] Stopping scheduler...\n";
    scheduler.stop();
    std::cout << "[Kernel] Scheduler stopped.\n";
}

void Kernel::next() {
    scheduler.next();
}

/* =========================
   OS Info
   ========================= */
void Kernel::showOSInfo() const {
    std::cout << "LocalAIOS Kernel v0.1\n";
    std::cout << "Scheduler : CFS-lite\n";
    std::cout << "Tasks     : " << scheduler.taskCount() << "\n";
    std::cout << "Status    : "
              << (scheduler.isRunning() ? "RUNNING" : "STOPPED")
              << "\n";
}