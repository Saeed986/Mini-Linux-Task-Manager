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
};

} // namespace taskmanager
