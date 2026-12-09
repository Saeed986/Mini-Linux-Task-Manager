#pragma once

#include <cstdint>
#include <string>

namespace taskmanager {

// A point-in-time view of one Linux process. Values are populated by the
// monitoring layer in a later milestone.
struct ProcessInfo {
    int processId {-1};
    std::uint64_t startTimeTicks {0};

    std::string name;
    std::string user;
    char state {'?'};

    // Raw CPU ticks are retained so later samples can calculate CPU usage
    // correctly across arbitrary intervals and detect counter resets.
    std::uint64_t cpuTimeTicks {0};
    double cpuUsagePercent {0.0};

    std::uint64_t residentMemoryBytes {0};
    int niceValue {0};
};

} // namespace taskmanager
