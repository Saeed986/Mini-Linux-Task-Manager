#include "monitoring/ProcessCpuTracker.h"

#include <algorithm>
#include <limits>

namespace taskmanager {
namespace {

bool systemCountersDecreased(const CpuTimes &previous, const CpuTimes &current) noexcept
{
    return current.user < previous.user || current.nice < previous.nice
        || current.system < previous.system || current.idle < previous.idle
        || current.ioWait < previous.ioWait || current.irq < previous.irq
        || current.softIrq < previous.softIrq || current.steal < previous.steal;
}

} // namespace

std::size_t ProcessCpuTracker::ProcessIdentityHash::operator()(const ProcessIdentity &identity) const noexcept
{
    return std::hash<int> {}(identity.processId) ^ (std::hash<std::uint64_t> {}(identity.startTimeTicks) << 1U);
}

void ProcessCpuTracker::update(std::vector<ProcessInfo> &processes, const CpuTimes &systemCpuTimes)
{
    const bool canCalculate = previousSystemCpuTimes_.has_value()
        && !systemCountersDecreased(*previousSystemCpuTimes_, systemCpuTimes)
        && systemCpuTimes.total() > previousSystemCpuTimes_->total();
    const std::uint64_t systemDelta = canCalculate
        ? systemCpuTimes.total() - previousSystemCpuTimes_->total()
        : 0;

    std::unordered_map<ProcessIdentity, std::uint64_t, ProcessIdentityHash> nextSnapshots;
    nextSnapshots.reserve(processes.size());
    for (ProcessInfo &process : processes) {
        process.cpuUsagePercent = 0.0;
        const ProcessIdentity identity {process.processId, process.startTimeTicks};
        const auto previous = previousProcessCpuTimes_.find(identity);
        if (canCalculate && previous != previousProcessCpuTimes_.end()
            && process.cpuTimeTicks >= previous->second) {
            const std::uint64_t processDelta = process.cpuTimeTicks - previous->second;
            process.cpuUsagePercent = std::clamp(100.0 * static_cast<double>(processDelta)
                / static_cast<double>(systemDelta), 0.0, 100.0);
        }
        nextSnapshots.emplace(identity, process.cpuTimeTicks);
    }

    previousSystemCpuTimes_ = systemCpuTimes;
    previousProcessCpuTimes_ = std::move(nextSnapshots);
}

} // namespace taskmanager
