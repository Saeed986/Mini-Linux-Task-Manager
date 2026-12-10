#include <QApplication>
#include <QMainWindow>
#include <QTableView>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QThread>
#include "gui/ProcessTableModel.h"
#include "gui/ProcessFilterProxy.h"
#include "monitoring/SystemMonitor.h"

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);

    QMainWindow mainWindow; auto *central=new QWidget; auto *layout=new QVBoxLayout(central); auto *search=new QLineEdit; search->setPlaceholderText("Search name or PID"); auto *model=new taskmanager::ProcessTableModel(central); auto *proxy=new taskmanager::ProcessFilterProxy; proxy->setSourceModel(model); auto *table=new QTableView; table->setModel(proxy); table->setSortingEnabled(true); table->setAlternatingRowColors(true); layout->addWidget(search); layout->addWidget(table); mainWindow.setCentralWidget(central); QObject::connect(search,&QLineEdit::textChanged,proxy,&taskmanager::ProcessFilterProxy::setSearchText); QThread worker; auto *monitor=new taskmanager::SystemMonitor; monitor->moveToThread(&worker); QObject::connect(&worker,&QThread::started,monitor,&taskmanager::SystemMonitor::start); QObject::connect(monitor,&taskmanager::SystemMonitor::snapshotReady,&mainWindow,[model](const taskmanager::MonitoringSnapshot&s){model->setProcesses(s.processes);}); QObject::connect(&application,&QCoreApplication::aboutToQuit,monitor,&taskmanager::SystemMonitor::stop,Qt::BlockingQueuedConnection); QObject::connect(&application,&QCoreApplication::aboutToQuit,&worker,&QThread::quit); QObject::connect(&application,&QCoreApplication::aboutToQuit,[&worker]{worker.wait();}); worker.start();
    mainWindow.setWindowTitle("Linux Mini Task Manager");
    mainWindow.resize(960, 640);
    mainWindow.show();

    return application.exec();
}
