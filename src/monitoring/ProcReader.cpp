#include "monitoring/ProcReader.h"

#include <charconv>
#include <fstream>
#include <limits>
#include <sstream>

namespace taskmanager {
namespace {

constexpr std::uint64_t BytesPerKilobyte = 1024;

bool parseUnsigned(std::string_view text, std::uint64_t &value)
{
    if (text.empty()) {
        return false;
    }

    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc {} && result.ptr == text.data() + text.size();
}

bool parseCpuLine(std::istringstream &line, CpuTimes &times)
{
    return static_cast<bool>(line >> times.user >> times.nice >> times.system >> times.idle
        >> times.ioWait >> times.irq >> times.softIrq >> times.steal);
}

bool isLogicalCpuLabel(const std::string &label)
{
    if (label.size() <= 3 || label.compare(0, 3, "cpu") != 0) {
        return false;
    }

    for (std::size_t index = 3; index < label.size(); ++index) {
        if (label[index] < '0' || label[index] > '9') {
            return false;
        }
    }
    return true;
}

bool readTextFile(const std::string &path, std::string &content, std::string &error)
{
    std::ifstream input(path);
    if (!input) {
        error = "Unable to open " + path;
        return false;
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (input.bad()) {
        error = "Unable to read " + path;
        return false;
    }

    content = buffer.str();
    return true;
}

bool kilobytesToBytes(std::uint64_t kilobytes, std::uint64_t &bytes)
{
    if (kilobytes > std::numeric_limits<std::uint64_t>::max() / BytesPerKilobyte) {
        return false;
    }
    bytes = kilobytes * BytesPerKilobyte;
    return true;
}

} // namespace

bool ProcReader::readCpuStats(CpuStatsSnapshot &output, std::string &error, const std::string &path)
{
    std::string content;
    return readTextFile(path, content, error) && parseCpuStats(content, output, error);
}

bool ProcReader::readMemoryInfo(MemoryInfo &output, std::string &error, const std::string &path)
{
    std::string content;
    return readTextFile(path, content, error) && parseMemoryInfo(content, output, error);
}

bool ProcReader::parseCpuStats(std::string_view content, CpuStatsSnapshot &output, std::string &error)
{
    CpuStatsSnapshot parsed;
    bool foundAggregate = false;
    std::istringstream input {std::string(content)};
    std::string rawLine;

    while (std::getline(input, rawLine)) {
        std::istringstream line(rawLine);
        std::string label;
        if (!(line >> label)) {
            continue;
        }

        if (label == "cpu") {
            if (foundAggregate || !parseCpuLine(line, parsed.aggregate)) {
                error = "Malformed aggregate CPU counters";
                return false;
            }
            foundAggregate = true;
        } else if (isLogicalCpuLabel(label)) {
            CpuTimes logicalCpu;
            if (!parseCpuLine(line, logicalCpu)) {
                error = "Malformed logical CPU counters";
                return false;
            }
            parsed.logicalCpus.push_back(logicalCpu);
        }
    }

    if (!foundAggregate) {
        error = "Missing aggregate CPU counters";
        return false;
    }

    output = std::move(parsed);
    error.clear();
    return true;
}

bool ProcReader::parseMemoryInfo(std::string_view content, MemoryInfo &output, std::string &error)
{
    MemoryInfo parsed;
    bool hasTotal = false;
    bool hasAvailable = false;
    bool hasFree = false;
    bool hasBuffers = false;
    bool hasCached = false;
    bool hasSwapTotal = false;
    bool hasSwapFree = false;

    std::istringstream input {std::string(content)};
    std::string rawLine;
    while (std::getline(input, rawLine)) {
        std::istringstream line(rawLine);
        std::string key;
        std::string valueText;
        std::string unit;
        if (!(line >> key >> valueText >> unit)) {
            continue;
        }

        std::uint64_t valueInKilobytes = 0;
        if (!parseUnsigned(valueText, valueInKilobytes)) {
            error = "Malformed memory value for " + key;
            return false;
        }
        if (unit != "kB") {
            error = "Unexpected memory unit for " + key;
            return false;
        }

        std::uint64_t valueInBytes = 0;
        if (!kilobytesToBytes(valueInKilobytes, valueInBytes)) {
            error = "Memory value overflows bytes for " + key;
            return false;
        }

        if (key == "MemTotal:") {
            parsed.totalBytes = valueInBytes;
            hasTotal = true;
        } else if (key == "MemAvailable:") {
            parsed.availableBytes = valueInBytes;
            hasAvailable = true;
        } else if (key == "MemFree:") {
            parsed.freeBytes = valueInBytes;
            hasFree = true;
        } else if (key == "Buffers:") {
            parsed.buffersBytes = valueInBytes;
            hasBuffers = true;
        } else if (key == "Cached:") {
            parsed.cachedBytes = valueInBytes;
            hasCached = true;
        } else if (key == "SwapTotal:") {
            parsed.swapTotalBytes = valueInBytes;
            hasSwapTotal = true;
        } else if (key == "SwapFree:") {
            parsed.swapFreeBytes = valueInBytes;
            hasSwapFree = true;
        }
    }

    if (!hasTotal || !hasAvailable || !hasFree || !hasBuffers || !hasCached || !hasSwapTotal || !hasSwapFree) {
        error = "Missing required /proc/meminfo field";
        return false;
    }

    output = parsed;
    error.clear();
    return true;
}

} // namespace taskmanager
