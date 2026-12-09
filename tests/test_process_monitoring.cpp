#include "monitoring/ProcReader.h"
#include "monitoring/ProcessCollector.h"
#include "monitoring/ProcessCpuTracker.h"

#include <QTemporaryDir>
#include <QtTest/QTest>

#include <filesystem>
#include <fstream>

namespace {

constexpr auto ProcessStatFixture = "123 (worker (IO) thread) R 0 0 0 0 0 0 0 0 0 0 11 12 0 0 0 -5 0 0 999\n";
constexpr auto ProcessStatusFixture = "Name:\tworker\nUid:\t1001\t1001\t1001\t1001\nVmRSS:\t42 kB\n";

taskmanager::ProcessInfo process(int pid, std::uint64_t startTime, std::uint64_t cpuTime)
{
    taskmanager::ProcessInfo info;
    info.processId = pid;
    info.startTimeTicks = startTime;
    info.cpuTimeTicks = cpuTime;
    return info;
}

} // namespace

class ProcessMonitoringTests final : public QObject {
    Q_OBJECT

private slots:
    void parsesStatWithSpacesAndParentheses();
    void rejectsMalformedProcessFiles();
    void skipsIncompleteDisappearingProcessAndUsesUidFallback();
    void calculatesProcessCpuWithIdentitySafety();
    void handlesFirstObservationAndCounterResets();
    void collectsLiveProcesses();
};

void ProcessMonitoringTests::parsesStatWithSpacesAndParentheses()
{
    taskmanager::ProcessStatData stat;
    taskmanager::ProcessStatusData status;
    std::string error;

    QVERIFY(taskmanager::ProcReader::parseProcessStat(ProcessStatFixture, stat, error));
    QCOMPARE(stat.processId, 123);
    QCOMPARE(QString::fromStdString(stat.name), QString("worker (IO) thread"));
    QCOMPARE(stat.state, 'R');
    QCOMPARE(stat.userCpuTimeTicks, std::uint64_t {11});
    QCOMPARE(stat.systemCpuTimeTicks, std::uint64_t {12});
    QCOMPARE(stat.niceValue, -5);
    QCOMPARE(stat.startTimeTicks, std::uint64_t {999});

    QVERIFY(taskmanager::ProcReader::parseProcessStatus(ProcessStatusFixture, status, error));
    QCOMPARE(status.userId, std::uint32_t {1001});
    QCOMPARE(status.residentMemoryBytes, std::uint64_t {42 * 1024});
}

void ProcessMonitoringTests::rejectsMalformedProcessFiles()
{
    taskmanager::ProcessStatData stat;
    taskmanager::ProcessStatusData status;
    std::string error;

    QVERIFY(!taskmanager::ProcReader::parseProcessStat("123 (missing fields) S 0\n", stat, error));
    QVERIFY(!taskmanager::ProcReader::parseProcessStat("123 (bad) S 0 0 0 0 0 0 0 0 0 0 0 x 1 0 0 0 0 0 0 1\n", stat, error));
    QVERIFY(!taskmanager::ProcReader::parseProcessStatus("Uid:\t1000\n", status, error));
    QVERIFY(!taskmanager::ProcReader::parseProcessStatus("Uid:\tx\nVmRSS:\t1 kB\n", status, error));
}

void ProcessMonitoringTests::skipsIncompleteDisappearingProcessAndUsesUidFallback()
{
    QTemporaryDir temporaryProc;
    QVERIFY(temporaryProc.isValid());
    const std::filesystem::path processPath = std::filesystem::path(temporaryProc.path().toStdString()) / "123";
    std::filesystem::create_directory(processPath);
    {
        std::ofstream statFile(processPath / "stat");
        statFile << ProcessStatFixture;
    }

    taskmanager::ProcessCollector missingStatusCollector;
    QVERIFY(missingStatusCollector.collect(temporaryProc.path().toStdString()).empty());

    {
        std::ofstream statusFile(processPath / "status");
        statusFile << ProcessStatusFixture;
    }
    taskmanager::ProcessCollector fallbackCollector(
        [](std::uint32_t) -> std::optional<std::string> { return std::nullopt; });
    const auto processes = fallbackCollector.collect(temporaryProc.path().toStdString());
    QCOMPARE(processes.size(), std::size_t {1});
    QCOMPARE(QString::fromStdString(processes.front().user), QString("1001"));
    QCOMPARE(processes.front().residentMemoryBytes, std::uint64_t {42 * 1024});
}

void ProcessMonitoringTests::calculatesProcessCpuWithIdentitySafety()
{
    taskmanager::ProcessCpuTracker tracker;
    std::vector<taskmanager::ProcessInfo> processes {process(77, 100, 10)};
    tracker.update(processes, taskmanager::CpuTimes {100, 0, 0, 900, 0, 0, 0, 0});
    QCOMPARE(processes.front().cpuUsagePercent, 0.0);

    processes.front().cpuTimeTicks = 30;
    tracker.update(processes, taskmanager::CpuTimes {120, 0, 0, 980, 0, 0, 0, 0});
    QCOMPARE(processes.front().cpuUsagePercent, 20.0);

    processes = {process(77, 200, 500)}; // Same PID, new start time: PID reuse.
    tracker.update(processes, taskmanager::CpuTimes {140, 0, 0, 1060, 0, 0, 0, 0});
    QCOMPARE(processes.front().cpuUsagePercent, 0.0);
}

void ProcessMonitoringTests::handlesFirstObservationAndCounterResets()
{
    taskmanager::ProcessCpuTracker tracker;
    std::vector<taskmanager::ProcessInfo> processes {process(88, 50, 30)};
    tracker.update(processes, taskmanager::CpuTimes {100, 0, 0, 900, 0, 0, 0, 0});

    processes.front().cpuTimeTicks = 20;
    tracker.update(processes, taskmanager::CpuTimes {120, 0, 0, 980, 0, 0, 0, 0});
    QCOMPARE(processes.front().cpuUsagePercent, 0.0);

    processes.front().cpuTimeTicks = 40;
    tracker.update(processes, taskmanager::CpuTimes {10, 0, 0, 90, 0, 0, 0, 0});
    QCOMPARE(processes.front().cpuUsagePercent, 0.0);
}

void ProcessMonitoringTests::collectsLiveProcesses()
{
    taskmanager::ProcessCollector collector;
    const auto processes = collector.collect();
    QVERIFY(!processes.empty());
    for (const auto &processInfo : processes) {
        QVERIFY(processInfo.processId > 0);
        QVERIFY(!processInfo.name.empty());
        QVERIFY(processInfo.startTimeTicks > 0);
        QVERIFY(!processInfo.user.empty());
    }
}

QTEST_APPLESS_MAIN(ProcessMonitoringTests)

#include "test_process_monitoring.moc"
