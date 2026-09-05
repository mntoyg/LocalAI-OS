#include "AdaptivePriorityAI.h"
#include "../../include/core/Task.h"
#include <chrono>
#include <iostream>

const char* AdaptivePriorityAI::name() const { 
    return "AdaptivePriorityAI";
}


void AdaptivePriorityAI::analyze(std::vector<std::shared_ptr<Task>>& queue) {
    auto now = std::chrono::steady_clock::now();

    for (auto& task : queue) {
        auto wait = std::chrono::duration_cast<std::chrono::seconds>(
            now - task->getEnqueueTime()).count();

        if (wait > 3) {
            task->boostPriority(1);
            std::cout << "[AI] Boost priority: "
                      << task->getName() << "\n";
        }
    }
}