#include "monitoring/SystemStatsCalculator.h"

#include <algorithm>

namespace taskmanager {
namespace {

bool counterDecreased(const CpuTimes &previous, const CpuTimes &current) noexcept
{
    return current.user < previous.user || current.nice < previous.nice
        || current.system < previous.system || current.idle < previous.idle
        || current.ioWait < previous.ioWait || current.irq < previous.irq
        || current.softIrq < previous.softIrq || current.steal < previous.steal;
}

} // namespace

CpuUsageResult SystemStatsCalculator::calculateCpuUsage(const CpuTimes *previous,
    const CpuTimes &current) noexcept
{
    if (previous == nullptr) {
        return {};
    }
    if (counterDecreased(*previous, current)) {
        CpuUsageResult result;
        result.counterResetDetected = true;
        return result;
    }

    const std::uint64_t totalDelta = current.total() - previous->total();
    const std::uint64_t idleDelta = current.idleTotal() - previous->idleTotal();
    if (totalDelta == 0 || idleDelta > totalDelta) {
        return {};
    }

    const double usage = 100.0 * static_cast<double>(totalDelta - idleDelta)
        / static_cast<double>(totalDelta);
    CpuUsageResult result;
    result.hasValue = true;
    result.utilizationPercent = std::clamp(usage, 0.0, 100.0);
    return result;
}

MemoryUsage SystemStatsCalculator::calculateMemoryUsage(const MemoryInfo &memory) noexcept
{
    MemoryUsage usage;
    usage.usedBytes = memory.totalBytes > memory.availableBytes
        ? memory.totalBytes - memory.availableBytes
        : 0;
    usage.utilizationPercent = memory.totalBytes == 0
        ? 0.0
        : 100.0 * static_cast<double>(usage.usedBytes) / static_cast<double>(memory.totalBytes);

    usage.usedSwapBytes = memory.swapTotalBytes > memory.swapFreeBytes
        ? memory.swapTotalBytes - memory.swapFreeBytes
        : 0;
    usage.swapUtilizationPercent = memory.swapTotalBytes == 0
        ? 0.0
        : 100.0 * static_cast<double>(usage.usedSwapBytes) / static_cast<double>(memory.swapTotalBytes);
    return usage;
}

} // namespace taskmanager
