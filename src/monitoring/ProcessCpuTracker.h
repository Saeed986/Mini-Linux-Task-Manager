#pragma once

#include "domain/ProcessInfo.h"
#include "domain/SystemStats.h"

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

namespace taskmanager {

class ProcessCpuTracker final {
public:
    // Updates ProcessInfo::cpuUsagePercent in place. Values are a process's
    // share of total machine CPU capacity (0..100%), not a per-core percent.
    void update(std::vector<ProcessInfo> &processes, const CpuTimes &systemCpuTimes);

private:
    struct ProcessIdentity {
        int processId;
        std::uint64_t startTimeTicks;

        bool operator==(const ProcessIdentity &other) const noexcept
        {
            return processId == other.processId && startTimeTicks == other.startTimeTicks;
        }
    };

    struct ProcessIdentityHash {
        std::size_t operator()(const ProcessIdentity &identity) const noexcept;
    };

    std::optional<CpuTimes> previousSystemCpuTimes_;
    std::unordered_map<ProcessIdentity, std::uint64_t, ProcessIdentityHash> previousProcessCpuTimes_;
};

} // namespace taskmanager
