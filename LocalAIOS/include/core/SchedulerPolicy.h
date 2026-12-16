#ifndef SCHEDULER_POLICY_H
#define SCHEDULER_POLICY_H

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

enum class SchedulerPolicy {
    FIFO,
    PRIORITY,
    ROUND_ROBIN,
    AI_ADAPTIVE,
    CFS_LITE
};

inline std::string policyToString(SchedulerPolicy policy) {
    switch (policy) {
        case SchedulerPolicy::FIFO: return "FIFO";
        case SchedulerPolicy::PRIORITY: return "PRIORITY";
        case SchedulerPolicy::ROUND_ROBIN: return "ROUND_ROBIN";
        case SchedulerPolicy::AI_ADAPTIVE: return "AI_ADAPTIVE";
        case SchedulerPolicy::CFS_LITE: return "CFS_LITE";
        default: return "UNKNOWN";
    }
}

struct SchedulerCandidate {
    int pid;
    int priority;
    long vruntime;
};

class ISchedulerSelectionPolicy {
public:
    virtual std::optional<std::size_t> select(
        const std::vector<SchedulerCandidate>& candidates) const = 0;
    virtual ~ISchedulerSelectionPolicy() = default;
};

std::unique_ptr<const ISchedulerSelectionPolicy> makeSchedulerSelectionPolicy(
    SchedulerPolicy policy);
std::unique_ptr<const ISchedulerSelectionPolicy> makeSchedulerSelectionPolicy(
    SchedulerPolicy policy,
    const std::string& pluginPath);

#endif
