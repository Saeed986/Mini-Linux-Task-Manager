#include "gui/MainWindow.h"
#include "monitoring/SystemMonitor.h"
#include "processes/ProcessActionWorker.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMetaType>
#include <QThread>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);

    qRegisterMetaType<taskmanager::MonitoringSnapshot>();
    qRegisterMetaType<taskmanager::ProcessInfo>();
    qRegisterMetaType<taskmanager::ProcessOperationResult>();

    taskmanager::MainWindow mainWindow;

    // System monitoring worker.
    QThread monitorThread;
    auto *monitor = new taskmanager::SystemMonitor;
    monitor->moveToThread(&monitorThread);

    QObject::connect(
        &monitorThread, &QThread::started,
        monitor, &taskmanager::SystemMonitor::start);

    QObject::connect(
        &monitorThread, &QThread::finished,
        monitor, &QObject::deleteLater);

    QObject::connect(
        monitor, &taskmanager::SystemMonitor::snapshotReady,
        &mainWindow, &taskmanager::MainWindow::applySnapshot,
        Qt::QueuedConnection);

    QObject::connect(
        monitor, &taskmanager::SystemMonitor::monitoringError,
        &mainWindow, &taskmanager::MainWindow::handleMonitoringError,
        Qt::QueuedConnection);

    QObject::connect(
        &mainWindow, &taskmanager::MainWindow::monitoringPauseRequested,
        monitor, &taskmanager::SystemMonitor::stop,
        Qt::QueuedConnection);

    QObject::connect(
        &mainWindow, &taskmanager::MainWindow::monitoringResumeRequested,
        monitor, &taskmanager::SystemMonitor::start,
        Qt::QueuedConnection);

    QObject::connect(
        &mainWindow, &taskmanager::MainWindow::monitoringIntervalRequested,
        monitor, &taskmanager::SystemMonitor::setIntervalMilliseconds,
        Qt::QueuedConnection);

    // Independent process-action worker.
    QThread actionThread;
    auto *actionWorker = new taskmanager::ProcessActionWorker;
    actionWorker->moveToThread(&actionThread);

    QObject::connect(
        &actionThread, &QThread::finished,
        actionWorker, &QObject::deleteLater);

    QObject::connect(
        &mainWindow, &taskmanager::MainWindow::terminateProcessRequested,
        actionWorker, &taskmanager::ProcessActionWorker::terminate,
        Qt::QueuedConnection);

    QObject::connect(
        &mainWindow, &taskmanager::MainWindow::forceKillProcessRequested,
        actionWorker, &taskmanager::ProcessActionWorker::forceKill,
        Qt::QueuedConnection);

    QObject::connect(
        &mainWindow, &taskmanager::MainWindow::niceProcessRequested,
        actionWorker, &taskmanager::ProcessActionWorker::setNice,
        Qt::QueuedConnection);

    QObject::connect(
        actionWorker, &taskmanager::ProcessActionWorker::operationFinished,
        &mainWindow, &taskmanager::MainWindow::handleProcessOperationFinished,
        Qt::QueuedConnection);

    // Safe shutdown.
    QObject::connect(
        &application, &QCoreApplication::aboutToQuit,
        monitor, &taskmanager::SystemMonitor::stop,
        Qt::BlockingQueuedConnection);

    QObject::connect(
        &application, &QCoreApplication::aboutToQuit,
        &monitorThread, &QThread::quit);

    QObject::connect(
        &application, &QCoreApplication::aboutToQuit,
        &actionThread, &QThread::quit);

    QObject::connect(
        &application, &QCoreApplication::aboutToQuit,
        [&monitorThread, &actionThread]() {
            monitorThread.wait();
            actionThread.wait();
        });

    monitorThread.start();
    actionThread.start();

    mainWindow.show();

    return application.exec();
}
