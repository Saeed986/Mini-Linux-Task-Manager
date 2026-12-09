#pragma once

#include <cstdint>
#include <vector>

namespace taskmanager {

// Linux CPU tick counters from one aggregate or logical-CPU line in /proc/stat.
struct CpuTimes {
    std::uint64_t user {0};
    std::uint64_t nice {0};
    std::uint64_t system {0};
    std::uint64_t idle {0};
    std::uint64_t ioWait {0};
    std::uint64_t irq {0};
    std::uint64_t softIrq {0};
    std::uint64_t steal {0};

    [[nodiscard]] std::uint64_t total() const noexcept
    {
        return user + nice + system + idle + ioWait + irq + softIrq + steal;
    }

    [[nodiscard]] std::uint64_t idleTotal() const noexcept
    {
        return idle + ioWait;
    }
};

// A raw system-wide CPU snapshot. The aggregate line represents all logical
// CPUs together; the individual entries are the cpu0, cpu1, ... lines.
struct CpuStatsSnapshot {
    CpuTimes aggregate;
    std::vector<CpuTimes> logicalCpus;
};

// Values parsed from /proc/meminfo. Linux reports these fields in kB; the
// parser converts them to bytes before storing them here.
struct MemoryInfo {
    std::uint64_t totalBytes {0};
    std::uint64_t availableBytes {0};
    std::uint64_t freeBytes {0};
    std::uint64_t buffersBytes {0};
    std::uint64_t cachedBytes {0};
    std::uint64_t swapTotalBytes {0};
    std::uint64_t swapFreeBytes {0};
};

struct MemoryUsage {
    std::uint64_t usedBytes {0};
    double utilizationPercent {0.0};
    std::uint64_t usedSwapBytes {0};
    double swapUtilizationPercent {0.0};
};

// A point-in-time machine-wide resource snapshot. The future monitor will
// compare successive CpuTimes samples, handle initial/reset samples, and emit
// one value per logical CPU as well as the aggregate figure.
struct SystemStats {
    bool hasPreviousCpuSample {false};
    CpuTimes aggregateCpuTimes;
    std::vector<CpuTimes> logicalCpuTimes;

    double overallCpuUsagePercent {0.0};
    std::vector<double> logicalCpuUsagePercent;

    std::uint64_t totalMemoryBytes {0};
    std::uint64_t availableMemoryBytes {0};
    std::uint64_t usedMemoryBytes {0};
    double memoryUtilizationPercent {0.0};
    std::uint64_t totalSwapBytes {0};
    std::uint64_t freeSwapBytes {0};
    std::uint64_t usedSwapBytes {0};
    double swapUtilizationPercent {0.0};
};

} // namespace taskmanager
