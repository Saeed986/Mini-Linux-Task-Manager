#include "monitoring/SystemMonitor.h"

#include <QCoreApplication>
#include <QSignalSpy>
#include <QThread>
#include <QtTest/QTest>

class SystemMonitorTests final : public QObject {
    Q_OBJECT
private slots:
    void emitsRepeatedSnapshotsAndStopsCleanly();
};

void SystemMonitorTests::emitsRepeatedSnapshotsAndStopsCleanly()
{
    qRegisterMetaType<taskmanager::MonitoringSnapshot>();
    QThread thread;
    auto *monitor = new taskmanager::SystemMonitor(25);
    monitor->moveToThread(&thread);
    connect(&thread, &QThread::finished, monitor, &QObject::deleteLater);
    // QThread itself lives in the test thread. A direct, thread-safe quit call
    // prevents waiting on the test thread to deliver a queued shutdown event.
    connect(monitor, &taskmanager::SystemMonitor::stopped, &thread, &QThread::quit,
        Qt::DirectConnection);
    QSignalSpy snapshots(monitor, &taskmanager::SystemMonitor::snapshotReady);
    QSignalSpy started(monitor, &taskmanager::SystemMonitor::started);
    QSignalSpy stopped(monitor, &taskmanager::SystemMonitor::stopped);

    thread.start();
    QVERIFY(QMetaObject::invokeMethod(monitor, "start", Qt::QueuedConnection));
    QVERIFY(started.wait(1000));
    QTRY_VERIFY_WITH_TIMEOUT(snapshots.count() >= 2, 2000);
    const auto snapshot = qvariant_cast<taskmanager::MonitoringSnapshot>(snapshots.last().at(0));
    QVERIFY(snapshot.complete);
    QVERIFY(snapshot.timestamp.isValid());
    QVERIFY(snapshot.systemStats.totalMemoryBytes > 0);
    QVERIFY(!snapshot.processes.empty());

    QVERIFY(QMetaObject::invokeMethod(monitor, "stop", Qt::QueuedConnection));
    QVERIFY(stopped.wait(1000));
    QVERIFY(thread.wait(1000));
}

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    SystemMonitorTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "test_system_monitor.moc"
