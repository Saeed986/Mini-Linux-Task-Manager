#pragma once

#include "domain/SystemStats.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace taskmanager {

struct ProcessStatData {
    int processId {-1};
    int parentProcessId {-1};
    std::string name;
    char state {'?'};
    std::uint64_t userCpuTimeTicks {0};
    std::uint64_t systemCpuTimeTicks {0};
    int niceValue {0};
    std::uint64_t startTimeTicks {0};
};

struct ProcessStatusData {
    std::uint32_t userId {0};
    std::uint64_t residentMemoryBytes {0};
};

// Reads Linux procfs text files and converts them to raw counters only. Metric
// calculation belongs to SystemStatsCalculator.
class ProcReader final {
public:
    [[nodiscard]] static bool readCpuStats(CpuStatsSnapshot &output, std::string &error,
        const std::string &path = "/proc/stat");
    [[nodiscard]] static bool readMemoryInfo(MemoryInfo &output, std::string &error,
        const std::string &path = "/proc/meminfo");
    [[nodiscard]] static bool readProcessStat(ProcessStatData &output, std::string &error,
        const std::string &path);
    [[nodiscard]] static bool readProcessStatus(ProcessStatusData &output, std::string &error,
        const std::string &path);

    [[nodiscard]] static bool parseCpuStats(std::string_view content, CpuStatsSnapshot &output,
        std::string &error);
    [[nodiscard]] static bool parseMemoryInfo(std::string_view content, MemoryInfo &output,
        std::string &error);
    [[nodiscard]] static bool parseProcessStat(std::string_view content, ProcessStatData &output,
        std::string &error);
    [[nodiscard]] static bool parseProcessStatus(std::string_view content, ProcessStatusData &output,
        std::string &error);
};

} // namespace taskmanager
