#pragma once

#include "domain/SystemStats.h"

#include <string>
#include <string_view>

namespace taskmanager {

// Reads Linux procfs text files and converts them to raw counters only. Metric
// calculation belongs to SystemStatsCalculator.
class ProcReader final {
public:
    [[nodiscard]] static bool readCpuStats(CpuStatsSnapshot &output, std::string &error,
        const std::string &path = "/proc/stat");
    [[nodiscard]] static bool readMemoryInfo(MemoryInfo &output, std::string &error,
        const std::string &path = "/proc/meminfo");

    [[nodiscard]] static bool parseCpuStats(std::string_view content, CpuStatsSnapshot &output,
        std::string &error);
    [[nodiscard]] static bool parseMemoryInfo(std::string_view content, MemoryInfo &output,
        std::string &error);
};

} // namespace taskmanager
