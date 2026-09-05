#ifndef SCHEDULER_POLICY_H
#define SCHEDULER_POLICY_H

#include <string>

enum class SchedulerPolicy {
    FIFO,
    PRIORITY,
    ROUND_ROBIN,
    AI_ADAPTIVE
};

inline std::string policyToString(SchedulerPolicy policy) {
    switch (policy) {
        case SchedulerPolicy::FIFO: return "FIFO";
        case SchedulerPolicy::PRIORITY: return "PRIORITY";
        case SchedulerPolicy::ROUND_ROBIN: return "ROUND_ROBIN";
        case SchedulerPolicy::AI_ADAPTIVE: return "AI_ADAPTIVE";
        default: return "UNKNOWN";
    }
}

#endif
