#pragma once
#include <QMetaType>

#include <cstdint>
#include <string>

namespace taskmanager {

// A point-in-time view of one Linux process. Values are populated by the
// monitoring layer in a later milestone.
struct ProcessInfo {
    int processId {-1};
    int parentProcessId {-1};
    std::uint64_t startTimeTicks {0};

    std::string name;
    std::string user;
    char state {'?'};

    // Fields 14 and 15 from /proc/[pid]/stat. They are retained separately as
    // well as combined to support identity-safe interval calculations.
    std::uint64_t userCpuTimeTicks {0};
    std::uint64_t systemCpuTimeTicks {0};
    std::uint64_t cpuTimeTicks {0};
    double cpuUsagePercent {0.0};

    std::uint64_t residentMemoryBytes {0};
    int niceValue {0};
};

} // namespace taskmanager

Q_DECLARE_METATYPE(taskmanager::ProcessInfo)
