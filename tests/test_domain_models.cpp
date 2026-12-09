#include "domain/ProcessInfo.h"
#include "domain/SystemStats.h"

#include <QtTest/QTest>

class DomainModelTests final : public QObject {
    Q_OBJECT

private slots:
    void processIdentityIncludesStartTime();
    void cpuTimesTotalsIncludeAllProcStatCounters();
    void systemStatsDefaultsToAnUninitializedCpuSample();
};

void DomainModelTests::processIdentityIncludesStartTime()
{
    taskmanager::ProcessInfo first;
    first.processId = 42;
    first.startTimeTicks = 1000;

    taskmanager::ProcessInfo reusedPid;
    reusedPid.processId = 42;
    reusedPid.startTimeTicks = 2000;

    QCOMPARE(first.processId, reusedPid.processId);
    QVERIFY(first.startTimeTicks != reusedPid.startTimeTicks);
}

void DomainModelTests::cpuTimesTotalsIncludeAllProcStatCounters()
{
    const taskmanager::CpuTimes times {1, 2, 3, 4, 5, 6, 7, 8};

    QCOMPARE(times.total(), std::uint64_t {36});
    QCOMPARE(times.idleTotal(), std::uint64_t {9});
}

void DomainModelTests::systemStatsDefaultsToAnUninitializedCpuSample()
{
    const taskmanager::SystemStats stats;

    QVERIFY(!stats.hasPreviousCpuSample);
    QCOMPARE(stats.overallCpuUsagePercent, 0.0);
    QVERIFY(stats.logicalCpuTimes.empty());
}

QTEST_APPLESS_MAIN(DomainModelTests)

#include "test_domain_models.moc"
