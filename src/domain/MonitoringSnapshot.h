#pragma once

#include "domain/ProcessInfo.h"
#include "domain/SystemStats.h"

#include <QDateTime>
#include <QString>

#include <vector>

namespace taskmanager {

struct MonitoringSnapshot {
    SystemStats systemStats;
    std::vector<ProcessInfo> processes;
    QDateTime timestamp;
    qint64 collectionDurationMilliseconds {0};
    QString status;
    bool complete {false};
};

} // namespace taskmanager

Q_DECLARE_METATYPE(taskmanager::MonitoringSnapshot)
