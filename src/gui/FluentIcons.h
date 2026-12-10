#pragma once

#include <QColor>
#include <QIcon>

namespace taskmanager {

enum class FluentIconKind {
    Processes,
    Performance,
    AppHistory,
    StartupApps,
    Users,
    Details,
    Services,
    Settings,
    Menu,
    Search,
    Pause,
    Play,
    Refresh,
    Speed,
    ProcessDefault
};

[[nodiscard]] QIcon createFluentIcon(
    FluentIconKind kind,
    const QColor &color = QColor(QStringLiteral("#3B3B3B")),
    int logicalSize = 18);

} // namespace taskmanager

