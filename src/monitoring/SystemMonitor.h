#pragma once

#include "domain/MonitoringSnapshot.h"
#include "monitoring/ProcessCollector.h"
#include "monitoring/ProcessCpuTracker.h"

#include <QObject>

#include <optional>

class QTimer;

namespace taskmanager {

class SystemMonitor final : public QObject {
    Q_OBJECT
public:
    explicit SystemMonitor(int intervalMilliseconds = 1000, QObject *parent = nullptr);

public slots:
    void start();
    void stop();
    void setIntervalMilliseconds(int intervalMilliseconds);

signals:
    void snapshotReady(taskmanager::MonitoringSnapshot snapshot);
    void monitoringError(QString message);
    void started();
    void stopped();

private slots:
    void collectSnapshot();

private:
    int intervalMilliseconds_;
    QTimer *timer_ {nullptr};
    ProcessCollector collector_;
    ProcessCpuTracker processCpuTracker_;
    std::optional<CpuTimes> previousSystemCpuTimes_;
};

} // namespace taskmanager
