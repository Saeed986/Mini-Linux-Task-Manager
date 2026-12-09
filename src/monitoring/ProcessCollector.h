#pragma once

#include "domain/ProcessInfo.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace taskmanager {

// Enumerates accessible process snapshots. A process that disappears or cannot
// be inspected is skipped; collection continues with the remaining entries.
class ProcessCollector final {
public:
    using UserNameResolver = std::function<std::optional<std::string>(std::uint32_t)>;

    explicit ProcessCollector(UserNameResolver resolver = {});
    [[nodiscard]] std::vector<ProcessInfo> collect(const std::string &procRoot = "/proc");

private:
    [[nodiscard]] std::string resolveUserName(std::uint32_t userId);
    [[nodiscard]] std::optional<std::string> lookupUserName(std::uint32_t userId) const;
    std::unordered_map<std::uint32_t, std::string> userNames_;
    UserNameResolver resolver_;
};

} // namespace taskmanager
