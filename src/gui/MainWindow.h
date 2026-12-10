#pragma once

#include "domain/MonitoringSnapshot.h"
#include "gui/NavigationSidebar.h"
#include "processes/ProcessController.h"

#include <QMainWindow>
#include <QLabel>

class QAction;
class QLineEdit;
class QStackedWidget;
class QTableView;
class QToolButton;

namespace taskmanager {

class ProcessFilterProxy;
class ProcessTableModel;
class PerformanceWidget;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    void applySnapshot(const taskmanager::MonitoringSnapshot &snapshot);
    void handleMonitoringError(const QString &message);
    void handleProcessOperationFinished(taskmanager::ProcessOperationResult result);

signals:
    void monitoringPauseRequested();
    void monitoringResumeRequested();
    void monitoringIntervalRequested(int intervalMilliseconds);
    void terminateProcessRequested(taskmanager::ProcessInfo process);
    void forceKillProcessRequested(taskmanager::ProcessInfo process);
    void niceProcessRequested(taskmanager::ProcessInfo process, int niceValue);

private:
    void setupUi();
    void setupProcessesPage();
    void setupPlaceholderPages();
    void applyFluentStyleSheet();
    void updateSectionHeader(NavigationSection section);
    void updateProcessCountLabel();
    void updateIntervalCheckmarks(int intervalMilliseconds);
    void setMonitoringPaused(bool paused);
    void showProcessMenu(const QPoint &position);
    void updateDetails();
    QWidget *createPlaceholderPage(NavigationSection section, const QString &title, const QString &description);

    NavigationSidebar *sidebar_ {nullptr};
    QToolButton *menuToggleButton_ {nullptr};
    QLineEdit *searchInput_ {nullptr};
    QLabel *headerSummaryLabel_ {nullptr};

    QLabel *pageTitleLabel_ {nullptr};
    QLabel *processCountLabel_ {nullptr};
    QWidget *commandActionsContainer_ {nullptr};
    QToolButton *pauseResumeButton_ {nullptr};
    QToolButton *speedButton_ {nullptr};
    QToolButton *optionsButton_ {nullptr};
    QAction *highSpeedAction_ {nullptr};
    QAction *normalSpeedAction_ {nullptr};
    QAction *lowSpeedAction_ {nullptr};

    QStackedWidget *contentStack_ {nullptr};
    QTableView *processTable_ {nullptr};
    ProcessTableModel *processModel_ {nullptr};
    ProcessFilterProxy *processProxy_ {nullptr};
    PerformanceWidget *performanceWidget_ {nullptr};
    QLabel *detailsLabel_ {nullptr};

    QLabel *footerStatusLabel_ {nullptr};
    QLabel *footerMetricsLabel_ {nullptr};

    bool monitoringPaused_ {false};
    bool hasReceivedSnapshot_ {false};
};

} // namespace taskmanager
