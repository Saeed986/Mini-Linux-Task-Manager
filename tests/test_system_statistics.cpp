#include "monitoring/ProcReader.h"
#include "monitoring/SystemStatsCalculator.h"

#include <QtTest/QTest>

namespace {

constexpr auto CpuFixture = R"(cpu  100 20 30 400 10 5 6 7
cpu0 50 10 15 200 5 2 3 4
cpu1 50 10 15 200 5 3 3 3
intr 1
)";

constexpr auto MemoryFixture = R"(MemTotal:       1000 kB
MemFree:         100 kB
MemAvailable:    400 kB
Buffers:          50 kB
Cached:          200 kB
SwapTotal:       300 kB
SwapFree:        120 kB
)";

} // namespace

class SystemStatisticsTests final : public QObject {
    Q_OBJECT

private slots:
    void parsesCpuCountersAndLogicalCpus();
    void rejectsMissingOrMalformedCpuCounters();
    void calculatesCpuUsageAcrossAnInterval();
    void handlesInitialZeroAndResetCpuSamples();
    void parsesAndCalculatesMemoryUsage();
    void rejectsMissingOrMalformedMemory();
    void handlesZeroMemoryAndSwapTotals();
    void readsLiveProcfs();
};

void SystemStatisticsTests::parsesCpuCountersAndLogicalCpus()
{
    taskmanager::CpuStatsSnapshot stats;
    std::string error;

    QVERIFY(taskmanager::ProcReader::parseCpuStats(CpuFixture, stats, error));
    QCOMPARE(stats.aggregate.user, std::uint64_t {100});
    QCOMPARE(stats.aggregate.steal, std::uint64_t {7});
    QCOMPARE(stats.logicalCpus.size(), std::size_t {2});
}

void SystemStatisticsTests::rejectsMissingOrMalformedCpuCounters()
{
    taskmanager::CpuStatsSnapshot stats;
    std::string error;

    QVERIFY(!taskmanager::ProcReader::parseCpuStats("cpu 1 2 3\n", stats, error));
    QVERIFY(!error.empty());
    QVERIFY(!taskmanager::ProcReader::parseCpuStats("cpu 1 2 x 4 5 6 7 8\n", stats, error));
}

void SystemStatisticsTests::calculatesCpuUsageAcrossAnInterval()
{
    const taskmanager::CpuTimes previous {100, 0, 100, 700, 0, 0, 0, 0};
    const taskmanager::CpuTimes current {150, 0, 150, 750, 0, 0, 0, 0};

    const auto result = taskmanager::SystemStatsCalculator::calculateCpuUsage(&previous, current);
    QVERIFY(result.hasValue);
    QVERIFY(!result.counterResetDetected);
    QVERIFY(qAbs(result.utilizationPercent - (100.0 / 1.5)) < 0.001);
}

void SystemStatisticsTests::handlesInitialZeroAndResetCpuSamples()
{
    const taskmanager::CpuTimes sample {10, 0, 10, 80, 0, 0, 0, 0};
    const auto initial = taskmanager::SystemStatsCalculator::calculateCpuUsage(nullptr, sample);
    QVERIFY(!initial.hasValue);

    const auto zeroDelta = taskmanager::SystemStatsCalculator::calculateCpuUsage(&sample, sample);
    QVERIFY(!zeroDelta.hasValue);
    QVERIFY(!zeroDelta.counterResetDetected);

    const taskmanager::CpuTimes reset {9, 0, 10, 80, 0, 0, 0, 0};
    const auto counterReset = taskmanager::SystemStatsCalculator::calculateCpuUsage(&sample, reset);
    QVERIFY(!counterReset.hasValue);
    QVERIFY(counterReset.counterResetDetected);
}

void SystemStatisticsTests::parsesAndCalculatesMemoryUsage()
{
    taskmanager::MemoryInfo memory;
    std::string error;
    QVERIFY(taskmanager::ProcReader::parseMemoryInfo(MemoryFixture, memory, error));
    QCOMPARE(memory.totalBytes, std::uint64_t {1000 * 1024});
    QCOMPARE(memory.cachedBytes, std::uint64_t {200 * 1024});

    const auto usage = taskmanager::SystemStatsCalculator::calculateMemoryUsage(memory);
    QCOMPARE(usage.usedBytes, std::uint64_t {600 * 1024});
    QCOMPARE(usage.utilizationPercent, 60.0);
    QCOMPARE(usage.usedSwapBytes, std::uint64_t {180 * 1024});
    QCOMPARE(usage.swapUtilizationPercent, 60.0);
}

void SystemStatisticsTests::rejectsMissingOrMalformedMemory()
{
    taskmanager::MemoryInfo memory;
    std::string error;
    QVERIFY(!taskmanager::ProcReader::parseMemoryInfo("MemTotal: 10 kB\n", memory, error));
    QVERIFY(!taskmanager::ProcReader::parseMemoryInfo(
        "MemTotal: x kB\nMemAvailable: 1 kB\nMemFree: 1 kB\nBuffers: 1 kB\nCached: 1 kB\n"
        "SwapTotal: 1 kB\nSwapFree: 1 kB\n", memory, error));
}

void SystemStatisticsTests::handlesZeroMemoryAndSwapTotals()
{
    const taskmanager::MemoryInfo memory {};
    const auto usage = taskmanager::SystemStatsCalculator::calculateMemoryUsage(memory);

    QCOMPARE(usage.usedBytes, std::uint64_t {0});
    QCOMPARE(usage.utilizationPercent, 0.0);
    QCOMPARE(usage.usedSwapBytes, std::uint64_t {0});
    QCOMPARE(usage.swapUtilizationPercent, 0.0);
}

void SystemStatisticsTests::readsLiveProcfs()
{
    taskmanager::CpuStatsSnapshot cpu;
    taskmanager::MemoryInfo memory;
    std::string error;

    QVERIFY2(taskmanager::ProcReader::readCpuStats(cpu, error), error.c_str());
    QVERIFY(cpu.aggregate.total() > 0);
    QTest::qSleep(100);

    taskmanager::CpuStatsSnapshot nextCpu;
    QVERIFY2(taskmanager::ProcReader::readCpuStats(nextCpu, error), error.c_str());
    const auto cpuUsage = taskmanager::SystemStatsCalculator::calculateCpuUsage(
        &cpu.aggregate, nextCpu.aggregate);
    QVERIFY(!cpuUsage.counterResetDetected);
    if (cpuUsage.hasValue) {
        QVERIFY(cpuUsage.utilizationPercent >= 0.0);
        QVERIFY(cpuUsage.utilizationPercent <= 100.0);
    }

    QVERIFY2(taskmanager::ProcReader::readMemoryInfo(memory, error), error.c_str());
    QVERIFY(memory.totalBytes > 0);

    const auto usage = taskmanager::SystemStatsCalculator::calculateMemoryUsage(memory);
    QVERIFY(usage.utilizationPercent >= 0.0);
    QVERIFY(usage.utilizationPercent <= 100.0);
}

QTEST_APPLESS_MAIN(SystemStatisticsTests)

#include "test_system_statistics.moc"
