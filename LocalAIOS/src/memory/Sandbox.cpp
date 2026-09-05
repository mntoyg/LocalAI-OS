#include "memory/Sandbox.h"

std::string accessResultToString(AccessResult r)
{
    switch (r)
    {
        case AccessResult::OK:            return "OK";
        case AccessResult::UNMAPPED:      return "UNMAPPED";
        case AccessResult::OUT_OF_BOUNDS: return "OUT_OF_BOUNDS";
        case AccessResult::FOREIGN:       return "FOREIGN";
    }

    return "UNKNOWN";
}

Sandbox::Sandbox(std::size_t defaultQuota)
    : defaultQuotaBytes(defaultQuota) {}

void Sandbox::setQuota(int pid, std::size_t bytes)
{
    quotas[pid] = bytes;
}

std::size_t Sandbox::quotaOf(int pid) const
{
    const auto it = quotas.find(pid);

    return it == quotas.end() ? defaultQuotaBytes : it->second;
}

std::size_t Sandbox::usedBy(int pid) const
{
    const auto it = used.find(pid);

    return it == used.end() ? 0 : it->second;
}

std::size_t Sandbox::defaultQuota() const
{
    return defaultQuotaBytes;
}

bool Sandbox::canAllocate(int pid, std::size_t size, std::string& reason) const
{
    if (pid == kKernelPid)
        return true;

    const std::size_t quota = quotaOf(pid);
    const std::size_t held  = usedBy(pid);

    if (held + size > quota)
    {
        reason = "quota exceeded (holds " + std::to_string(held) +
                 " B, wants " + std::to_string(size) +
                 " B, quota " + std::to_string(quota) + " B)";
        return false;
    }

    return true;
}

void Sandbox::onAllocated(int pid, std::size_t size)
{
    used[pid] += size;
}

void Sandbox::onReleased(int pid, std::size_t size)
{
    std::size_t& held = used[pid];

    held = size >= held ? 0 : held - size;
}

void Sandbox::forget(int pid)
{
    used.erase(pid);
    quotas.erase(pid);
}

AccessResult Sandbox::checkAccess(int pid, int ownerPid) const
{
    if (pid == kKernelPid || pid == ownerPid)
        return AccessResult::OK;

    return AccessResult::FOREIGN;
}

const std::map<int, std::size_t>& Sandbox::usage() const
{
    return used;
}
