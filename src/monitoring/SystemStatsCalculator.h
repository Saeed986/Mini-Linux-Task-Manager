#pragma once

#include "domain/SystemStats.h"

namespace taskmanager {

struct CpuUsageResult {
    bool hasValue {false};
    bool counterResetDetected {false};
    double utilizationPercent {0.0};
};

// Pure metric calculations over already-parsed /proc data.
class SystemStatsCalculator final {
public:
    // A null previous sample represents initialization. Aggregate utilization
    // is normalized to 0..100% across the machine, not 0..N*100%.
    [[nodiscard]] static CpuUsageResult calculateCpuUsage(const CpuTimes *previous,
        const CpuTimes &current) noexcept;
    [[nodiscard]] static MemoryUsage calculateMemoryUsage(const MemoryInfo &memory) noexcept;
};

} // namespace taskmanager
