#include "processes/ProcessController.h"
#include <QtTest/QTest>
#include <unistd.h>
class ProcessControllerTests final : public QObject {
    Q_OBJECT
private slots:
    void rejectsProtectedAndInvalidIdentities();
};

void ProcessControllerTests::rejectsProtectedAndInvalidIdentities()
{
    taskmanager::ProcessController controller;
    taskmanager::ProcessInfo process;
    process.processId = 1;
    process.startTimeTicks = 1;
    QVERIFY(!controller.terminate(process).success);
    process.processId = getpid();
    QVERIFY(!controller.forceKill(process).success);
    process.processId = 999999;
    QVERIFY(!controller.setNice(process, 0).success);
    QVERIFY(!controller.setNice(process, 20).success);
}
QTEST_APPLESS_MAIN(ProcessControllerTests)
#include "test_process_controller.moc"
