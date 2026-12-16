#include "core/SchedulerPolicy.h"
#include "plugin/PluginLoader.h"

#include <stdexcept>

namespace {

class CfsLiteSelectionPolicy final : public ISchedulerSelectionPolicy {
public:
    std::optional<std::size_t> select(
        const std::vector<SchedulerCandidate>& candidates) const override
    {
        if (candidates.empty())
            return std::nullopt;

        std::size_t selected = 0;
        for (std::size_t i = 1; i < candidates.size(); ++i)
        {
            if (candidates[i].vruntime < candidates[selected].vruntime)
                selected = i;
        }

        return selected;
    }
};

class FifoSelectionPolicy final : public ISchedulerSelectionPolicy {
public:
    std::optional<std::size_t> select(
        const std::vector<SchedulerCandidate>& candidates) const override
    {
        if (candidates.empty())
            return std::nullopt;

        return 0;
    }
};

class PrioritySelectionPolicy final : public ISchedulerSelectionPolicy {
public:
    std::optional<std::size_t> select(
        const std::vector<SchedulerCandidate>& candidates) const override
    {
        if (candidates.empty())
            return std::nullopt;

        std::size_t selected = 0;
        for (std::size_t i = 1; i < candidates.size(); ++i)
        {
            if (candidates[i].priority > candidates[selected].priority)
                selected = i;
        }

        return selected;
    }
};

} // namespace

std::unique_ptr<const ISchedulerSelectionPolicy> makeSchedulerSelectionPolicy(
    SchedulerPolicy policy)
{
    switch (policy)
    {
        case SchedulerPolicy::CFS_LITE:
            return std::make_unique<CfsLiteSelectionPolicy>();
        case SchedulerPolicy::FIFO:
            return std::make_unique<FifoSelectionPolicy>();
        case SchedulerPolicy::PRIORITY:
            return std::make_unique<PrioritySelectionPolicy>();
        case SchedulerPolicy::ROUND_ROBIN:
        case SchedulerPolicy::AI_ADAPTIVE:
        default:
            throw std::invalid_argument(
                "Unsupported scheduler policy: " + policyToString(policy));
    }
}

std::unique_ptr<const ISchedulerSelectionPolicy> makeSchedulerSelectionPolicy(
    SchedulerPolicy policy,
    const std::string& pluginPath)
{
    if (policy != SchedulerPolicy::AI_ADAPTIVE)
        throw std::invalid_argument(
            "A plugin path is only valid for AI_ADAPTIVE scheduler policy");

    return std::make_unique<PluginLoader>(pluginPath);
}
