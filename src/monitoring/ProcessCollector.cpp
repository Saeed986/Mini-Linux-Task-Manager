#include "monitoring/ProcessCollector.h"

#include "monitoring/ProcReader.h"

#include <filesystem>
#include <limits>
#include <pwd.h>
#include <string_view>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

namespace taskmanager {
namespace {

bool isProcessDirectoryName(const std::string &name)
{
    if (name.empty()) {
        return false;
    }
    for (const char character : name) {
        if (character < '0' || character > '9') {
            return false;
        }
    }
    return true;
}

} // namespace

ProcessCollector::ProcessCollector(UserNameResolver resolver)
    : resolver_(std::move(resolver))
{
}

std::vector<ProcessInfo> ProcessCollector::collect(const std::string &procRoot)
{
    std::vector<ProcessInfo> processes;
    std::error_code error;
    std::filesystem::directory_iterator iterator(procRoot, error);
    const std::filesystem::directory_iterator end;
    while (!error && iterator != end) {
        const std::filesystem::directory_entry entry = *iterator;
        iterator.increment(error);

        const std::string processId = entry.path().filename().string();
        if (!isProcessDirectoryName(processId)) {
            continue;
        }

        ProcessStatData stat;
        ProcessStatusData status;
        std::string readError;
        const std::string basePath = procRoot + "/" + processId;
        if (!ProcReader::readProcessStat(stat, readError, basePath + "/stat")
            || !ProcReader::readProcessStatus(status, readError, basePath + "/status")) {
            continue;
        }

        ProcessInfo info;
        info.processId = stat.processId;
        info.parentProcessId = stat.parentProcessId;
        info.name = std::move(stat.name);
        info.state = stat.state;
        info.user = resolveUserName(status.userId);
        info.userCpuTimeTicks = stat.userCpuTimeTicks;
        info.systemCpuTimeTicks = stat.systemCpuTimeTicks;
        if (stat.userCpuTimeTicks > std::numeric_limits<std::uint64_t>::max() - stat.systemCpuTimeTicks) {
            continue;
        }
        info.cpuTimeTicks = stat.userCpuTimeTicks + stat.systemCpuTimeTicks;
        info.residentMemoryBytes = status.residentMemoryBytes;
        info.niceValue = stat.niceValue;
        info.startTimeTicks = stat.startTimeTicks;
        processes.push_back(std::move(info));
    }
    return processes;
}

std::string ProcessCollector::resolveUserName(std::uint32_t userId)
{
    const auto cached = userNames_.find(userId);
    if (cached != userNames_.end()) {
        return cached->second;
    }

    const auto resolved = lookupUserName(userId);
    const std::string name = resolved.has_value() ? *resolved : std::to_string(userId);
    userNames_.emplace(userId, name);
    return name;
}

std::optional<std::string> ProcessCollector::lookupUserName(std::uint32_t userId) const
{
    if (resolver_) {
        return resolver_(userId);
    }

    const long suggestedSize = sysconf(_SC_GETPW_R_SIZE_MAX);
    std::vector<char> buffer(static_cast<std::size_t>(suggestedSize > 0 ? suggestedSize : 16384));
    passwd entry {};
    passwd *result = nullptr;
    const int lookupResult = getpwuid_r(static_cast<uid_t>(userId), &entry, buffer.data(), buffer.size(), &result);
    if (lookupResult != 0 || result == nullptr || result->pw_name == nullptr) {
        return std::nullopt;
    }
    return std::string(result->pw_name);
}

} // namespace taskmanager
