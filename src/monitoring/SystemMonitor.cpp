#include "monitoring/SystemMonitor.h"

#include "monitoring/ProcReader.h"
#include "monitoring/SystemStatsCalculator.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QTimer>

namespace taskmanager {

SystemMonitor::SystemMonitor(int intervalMilliseconds, QObject *parent)
    : QObject(parent)
    , intervalMilliseconds_(qMax(1, intervalMilliseconds))
{
}

void SystemMonitor::start()
{
    if (timer_ != nullptr) {
        return;
    }
    timer_ = new QTimer(this);
    timer_->setInterval(intervalMilliseconds_);
    connect(timer_, &QTimer::timeout, this, &SystemMonitor::collectSnapshot);
    timer_->start();
    emit started();
    collectSnapshot();
}

void SystemMonitor::stop()
{
    if (timer_ == nullptr) {
        return;
    }
    timer_->stop();
    timer_->deleteLater();
    timer_ = nullptr;
    emit stopped();
}

void SystemMonitor::setIntervalMilliseconds(int intervalMilliseconds)
{
    intervalMilliseconds_ = qMax(1, intervalMilliseconds);
    if (timer_ != nullptr) {
        timer_->setInterval(intervalMilliseconds_);
    }
}

void SystemMonitor::collectSnapshot()
{
    QElapsedTimer elapsed;
    elapsed.start();
    MonitoringSnapshot snapshot;
    snapshot.timestamp = QDateTime::currentDateTimeUtc();

    CpuStatsSnapshot cpu;
    MemoryInfo memory;
    std::string error;
    if (!ProcReader::readCpuStats(cpu, error)) {
        snapshot.status = QString::fromStdString(error);
        emit monitoringError(snapshot.status);
    } else if (!ProcReader::readMemoryInfo(memory, error)) {
        snapshot.status = QString::fromStdString(error);
        emit monitoringError(snapshot.status);
    } else {
        const auto cpuUsage = SystemStatsCalculator::calculateCpuUsage(
            previousSystemCpuTimes_ ? &*previousSystemCpuTimes_ : nullptr, cpu.aggregate);
        const auto memoryUsage = SystemStatsCalculator::calculateMemoryUsage(memory);
        snapshot.systemStats.hasPreviousCpuSample = cpuUsage.hasValue;
        snapshot.systemStats.aggregateCpuTimes = cpu.aggregate;
        snapshot.systemStats.logicalCpuTimes = cpu.logicalCpus;
        snapshot.systemStats.overallCpuUsagePercent = cpuUsage.utilizationPercent;
        snapshot.systemStats.totalMemoryBytes = memory.totalBytes;
        snapshot.systemStats.availableMemoryBytes = memory.availableBytes;
        snapshot.systemStats.usedMemoryBytes = memoryUsage.usedBytes;
        snapshot.systemStats.memoryUtilizationPercent = memoryUsage.utilizationPercent;
        snapshot.systemStats.totalSwapBytes = memory.swapTotalBytes;
        snapshot.systemStats.freeSwapBytes = memory.swapFreeBytes;
        snapshot.systemStats.usedSwapBytes = memoryUsage.usedSwapBytes;
        snapshot.systemStats.swapUtilizationPercent = memoryUsage.swapUtilizationPercent;
        snapshot.processes = collector_.collect();
        processCpuTracker_.update(snapshot.processes, cpu.aggregate);
        previousSystemCpuTimes_ = cpu.aggregate;
        snapshot.complete = true;
    }
    snapshot.collectionDurationMilliseconds = elapsed.elapsed();
    emit snapshotReady(std::move(snapshot));
}

} // namespace taskmanager
