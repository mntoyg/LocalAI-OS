 #include "core/Kernel.h"
#include "core/Task.h"
#include "utils/Logger.h"
#include "utils/Console.h"
#include <iostream>
#include <ctime>
#include <string>

/* =========================
   Constructor
   ========================= */
Kernel::Kernel() : bootTime(0) {
    initialize();
}

Kernel::Kernel(SchedulerPolicy policy)
    : scheduler(policy), bootTime(0) {
    initialize();
}

Kernel::Kernel(SchedulerPolicy policy, const std::string& schedulerPluginPath)
    : scheduler(policy, schedulerPluginPath), bootTime(0) {
    initialize();
}

Kernel::Kernel(const std::string& schedulerPluginPath)
    : Kernel(SchedulerPolicy::AI_ADAPTIVE, schedulerPluginPath) {}

void Kernel::initialize() {
    std::cout << "System booting...\n";

    bootTime = std::time(nullptr);

    scheduler.addTask(Task(1, "AIAnalyzer", 1));
    scheduler.addTask(Task(2, "VisionModule", 2));
    scheduler.addTask(Task(3, "Logger", 3));

    // Give each boot task a working set so the memory map is not empty.
    std::string reason;
    memory.allocate(1, 4096, reason);
    memory.allocate(2, 8192, reason);
    memory.allocate(3, 1024, reason);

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
        const std::size_t reclaimed = memory.releaseAll(pid);

        std::cout << "[Kernel] Task " << pid << " killed";

        if (reclaimed > 0)
            std::cout << " (" << reclaimed << " B reclaimed)";

        std::cout << "\n";
    } else {
        std::cout << "[Kernel] Task not found\n";
    }
}

void Kernel::kill9(int pid) {
    if (scheduler.killTaskForce(pid)) {
        const std::size_t reclaimed = memory.releaseAll(pid);

        std::cout << "[Kernel] Task " << pid << " force killed";

        if (reclaimed > 0)
            std::cout << " (" << reclaimed << " B reclaimed)";

        std::cout << "\n";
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
    std::cout << "Scheduler : " << scheduler.policyName() << "\n";
    std::cout << "Tasks     : " << scheduler.taskCount() << "\n";
    std::cout << "Status    : "
              << (scheduler.isRunning() ? "RUNNING" : "STOPPED")
              << "\n";
}

/* =========================
   Memory
   ========================= */

void Kernel::memReport() const {
    memory.report();
}

void Kernel::memMap() const {
    memory.dumpMap();
}

void Kernel::allocate(int pid, std::size_t size) {
    if (pid != Sandbox::kKernelPid && !scheduler.hasTask(pid)) {
        std::lock_guard<std::mutex> lock(gConsoleMutex);
        std::cout << "[Memory] No such task: " << pid << "\n";
        return;
    }

    std::string reason;
    const std::size_t addr = memory.allocate(pid, size, reason);

    std::lock_guard<std::mutex> lock(gConsoleMutex);

    if (addr == Allocator::kInvalidAddress) {
        std::cout << "[Memory] alloc failed for task " << pid
                  << ": " << reason << "\n";
        return;
    }

    std::cout << "[Memory] Task " << pid
              << " got " << Allocator::alignUp(size)
              << " B at 0x" << std::hex << addr << std::dec << "\n";
}

void Kernel::releaseMemory(int pid, std::size_t addr) {
    std::string reason;
    const bool ok = memory.release(pid, addr, reason);

    std::lock_guard<std::mutex> lock(gConsoleMutex);

    if (!ok) {
        std::cout << "[Memory] free failed: " << reason << "\n";
        return;
    }

    std::cout << "[Memory] Task " << pid
              << " released 0x" << std::hex << addr << std::dec << "\n";
}

void Kernel::touch(int pid, std::size_t addr, std::size_t size) {
    const AccessResult result = memory.access(pid, addr, size);

    std::lock_guard<std::mutex> lock(gConsoleMutex);

    std::cout << "[Memory] task " << pid
              << " -> " << size << " B at 0x"
              << std::hex << addr << std::dec << " : ";

    if (result == AccessResult::OK)
        std::cout << "OK\n";
    else
        std::cout << "DENIED (" << accessResultToString(result) << ")\n";
}

void Kernel::setQuota(int pid, std::size_t bytes) {
    memory.setQuota(pid, bytes);

    std::lock_guard<std::mutex> lock(gConsoleMutex);
    std::cout << "[Memory] Task " << pid << " quota set to " << bytes << " B\n";
}

bool Kernel::setMemStrategy(const std::string& name) {
    AllocStrategy parsed;

    if (!parseStrategy(name, parsed))
        return false;

    memory.setStrategy(parsed);

    std::lock_guard<std::mutex> lock(gConsoleMutex);
    std::cout << "[Memory] Allocation strategy: "
              << strategyToString(parsed) << "\n";

    return true;
}
