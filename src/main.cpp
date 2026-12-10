#include "gui/MainWindow.h"
#include "monitoring/SystemMonitor.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMetaType>
#include <QThread>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    qRegisterMetaType<taskmanager::MonitoringSnapshot>();

    taskmanager::MainWindow mainWindow;

    QThread workerThread;
    auto *monitor = new taskmanager::SystemMonitor;
    monitor->moveToThread(&workerThread);

    QObject::connect(&workerThread, &QThread::started, monitor, &taskmanager::SystemMonitor::start);
    QObject::connect(&workerThread, &QThread::finished, monitor, &QObject::deleteLater);

    QObject::connect(
        monitor,
        &taskmanager::SystemMonitor::snapshotReady,
        &mainWindow,
        &taskmanager::MainWindow::applySnapshot,
        Qt::QueuedConnection);
    QObject::connect(
        monitor,
        &taskmanager::SystemMonitor::monitoringError,
        &mainWindow,
        &taskmanager::MainWindow::handleMonitoringError,
        Qt::QueuedConnection);

    QObject::connect(
        &mainWindow,
        &taskmanager::MainWindow::monitoringPauseRequested,
        monitor,
        &taskmanager::SystemMonitor::stop,
        Qt::QueuedConnection);
    QObject::connect(
        &mainWindow,
        &taskmanager::MainWindow::monitoringResumeRequested,
        monitor,
        &taskmanager::SystemMonitor::start,
        Qt::QueuedConnection);
    QObject::connect(
        &mainWindow,
        &taskmanager::MainWindow::monitoringIntervalRequested,
        monitor,
        &taskmanager::SystemMonitor::setIntervalMilliseconds,
        Qt::QueuedConnection);

    QObject::connect(
        &application,
        &QCoreApplication::aboutToQuit,
        monitor,
        &taskmanager::SystemMonitor::stop,
        Qt::BlockingQueuedConnection);
    QObject::connect(&application, &QCoreApplication::aboutToQuit, &workerThread, &QThread::quit);
    QObject::connect(&application, &QCoreApplication::aboutToQuit, [&workerThread]() {
        workerThread.wait();
    });

    workerThread.start();
    mainWindow.show();

    return application.exec();
}
