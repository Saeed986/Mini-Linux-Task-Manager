#include "gui/ProcessFilterProxy.h"
#include "gui/ProcessTableModel.h"

#include <QtTest/QTest>

namespace {

taskmanager::ProcessInfo makeProcess(
    int pid,
    const std::string &name,
    const std::string &user,
    char state,
    double cpu,
    std::uint64_t rssBytes,
    int nice)
{
    taskmanager::ProcessInfo info;
    info.processId = pid;
    info.startTimeTicks = 100;
    info.name = name;
    info.user = user;
    info.state = state;
    info.cpuUsagePercent = cpu;
    info.residentMemoryBytes = rssBytes;
    info.niceValue = nice;
    return info;
}

} // namespace

class GuiModelTests final : public QObject {
    Q_OBJECT

private slots:
    void exposesAllSevenColumnsAndTooltips();
    void filtersByProcessNameAndPid();
    void sortsNumericallyAndAlphabeticallyInBothDirections();
};

void GuiModelTests::exposesAllSevenColumnsAndTooltips()
{
    taskmanager::ProcessTableModel model;
    QCOMPARE(model.columnCount(), int(taskmanager::ProcessTableModel::Count));
    QCOMPARE(model.columnCount(), 7);

    model.setProcesses({
        makeProcess(42, "systemd", "root", 'S', 1.25, 2048ULL * 1024ULL, -5),
    });

    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0, taskmanager::ProcessTableModel::Pid), Qt::DisplayRole).toInt(), 42);
    QCOMPARE(model.data(model.index(0, taskmanager::ProcessTableModel::Name), Qt::DisplayRole).toString(),
        QStringLiteral("systemd"));
    QCOMPARE(model.data(model.index(0, taskmanager::ProcessTableModel::User), Qt::DisplayRole).toString(),
        QStringLiteral("root"));
    QCOMPARE(model.data(model.index(0, taskmanager::ProcessTableModel::State), Qt::DisplayRole).toString(),
        QStringLiteral("S"));
    QVERIFY(model.data(model.index(0, taskmanager::ProcessTableModel::State), Qt::ToolTipRole)
                .toString()
                .contains(QStringLiteral("Sleeping")));
    QCOMPARE(model.data(model.index(0, taskmanager::ProcessTableModel::Nice), Qt::DisplayRole).toInt(), -5);
    QCOMPARE(model.data(model.index(0, taskmanager::ProcessTableModel::Nice), Qt::UserRole).toInt(), -5);
}

void GuiModelTests::filtersByProcessNameAndPid()
{
    taskmanager::ProcessTableModel model;
    model.setProcesses({
        makeProcess(101, "AlphaApp", "alice", 'R', 12.0, 1024, 0),
        makeProcess(2024, "beta-daemon", "root", 'S', 1.0, 2048, 0),
        makeProcess(303, "alpha-helper", "alice", 'S', 2.0, 4096, 0),
    });

    taskmanager::ProcessFilterProxy proxy;
    proxy.setSourceModel(&model);

    QCOMPARE(proxy.rowCount(), 3);

    proxy.setSearchText(QStringLiteral("alpha"));
    QCOMPARE(proxy.rowCount(), 2);

    proxy.setSearchText(QStringLiteral("2024"));
    QCOMPARE(proxy.rowCount(), 1);
    QCOMPARE(proxy.index(0, taskmanager::ProcessTableModel::Name).data().toString(),
        QStringLiteral("beta-daemon"));

    proxy.setSearchText(QString());
    QCOMPARE(proxy.rowCount(), 3);
}

void GuiModelTests::sortsNumericallyAndAlphabeticallyInBothDirections()
{
    taskmanager::ProcessTableModel model;
    model.setProcesses({
        makeProcess(9, "zeta", "bob", 'S', 2.5, 500, 10),
        makeProcess(100, "Alpha", "alice", 'R', 25.0, 5000, -10),
        makeProcess(20, "middle", "root", 'I', 10.0, 1000, 0),
    });

    taskmanager::ProcessFilterProxy proxy;
    proxy.setSourceModel(&model);

    // PID numeric (9 < 20 < 100, not lexicographical "100" < "20" < "9")
    proxy.sort(taskmanager::ProcessTableModel::Pid, Qt::AscendingOrder);
    QCOMPARE(proxy.index(0, taskmanager::ProcessTableModel::Pid).data().toInt(), 9);
    QCOMPARE(proxy.index(1, taskmanager::ProcessTableModel::Pid).data().toInt(), 20);
    QCOMPARE(proxy.index(2, taskmanager::ProcessTableModel::Pid).data().toInt(), 100);

    proxy.sort(taskmanager::ProcessTableModel::Pid, Qt::DescendingOrder);
    QCOMPARE(proxy.index(0, taskmanager::ProcessTableModel::Pid).data().toInt(), 100);
    QCOMPARE(proxy.index(2, taskmanager::ProcessTableModel::Pid).data().toInt(), 9);

    // CPU % numeric
    proxy.sort(taskmanager::ProcessTableModel::Cpu, Qt::DescendingOrder);
    QCOMPARE(proxy.index(0, taskmanager::ProcessTableModel::Pid).data().toInt(), 100);
    QCOMPARE(proxy.index(1, taskmanager::ProcessTableModel::Pid).data().toInt(), 20);
    QCOMPARE(proxy.index(2, taskmanager::ProcessTableModel::Pid).data().toInt(), 9);

    // Signed Nice numeric (-10 < 0 < 10)
    proxy.sort(taskmanager::ProcessTableModel::Nice, Qt::AscendingOrder);
    QCOMPARE(proxy.index(0, taskmanager::ProcessTableModel::Nice).data().toInt(), -10);
    QCOMPARE(proxy.index(1, taskmanager::ProcessTableModel::Nice).data().toInt(), 0);
    QCOMPARE(proxy.index(2, taskmanager::ProcessTableModel::Nice).data().toInt(), 10);

    // Name case-insensitive alphabetical (Alpha < middle < zeta)
    proxy.sort(taskmanager::ProcessTableModel::Name, Qt::AscendingOrder);
    QCOMPARE(proxy.index(0, taskmanager::ProcessTableModel::Name).data().toString(), QStringLiteral("Alpha"));
    QCOMPARE(proxy.index(1, taskmanager::ProcessTableModel::Name).data().toString(), QStringLiteral("middle"));
    QCOMPARE(proxy.index(2, taskmanager::ProcessTableModel::Name).data().toString(), QStringLiteral("zeta"));
}

QTEST_APPLESS_MAIN(GuiModelTests)

#include "test_gui_models.moc"

