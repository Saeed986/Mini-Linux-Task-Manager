#include "gui/MainWindow.h"

#include "gui/FluentIcons.h"
#include "gui/ProcessFilterProxy.h"
#include "gui/ProcessItemDelegate.h"
#include "gui/ProcessTableModel.h"
#include "gui/PerformanceWidget.h"
#include "processes/ProcessController.h"

#include <QAction>
#include <QCoreApplication>
#include <QActionGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QInputDialog>
#include <QScrollBar>
#include <QShortcut>
#include <QStackedWidget>
#include <QTableView>
#include <QToolButton>
#include <QVBoxLayout>

namespace taskmanager {
namespace {

QString sectionDisplayName(NavigationSection section)
{
    switch (section) {
    case NavigationSection::Processes:
        return QStringLiteral("Processes");
    case NavigationSection::Performance:
        return QStringLiteral("Performance");
    case NavigationSection::AppHistory:
        return QStringLiteral("App history");
    case NavigationSection::StartupApps:
        return QStringLiteral("Startup apps");
    case NavigationSection::Users:
        return QStringLiteral("Users");
    case NavigationSection::Details:
        return QStringLiteral("Details");
    case NavigationSection::Services:
        return QStringLiteral("Services");
    case NavigationSection::Settings:
        return QStringLiteral("Settings");
    }
    return QStringLiteral("Processes");
}

FluentIconKind sectionIconKind(NavigationSection section)
{
    switch (section) {
    case NavigationSection::Processes:
        return FluentIconKind::Processes;
    case NavigationSection::Performance:
        return FluentIconKind::Performance;
    case NavigationSection::AppHistory:
        return FluentIconKind::AppHistory;
    case NavigationSection::StartupApps:
        return FluentIconKind::StartupApps;
    case NavigationSection::Users:
        return FluentIconKind::Users;
    case NavigationSection::Details:
        return FluentIconKind::Details;
    case NavigationSection::Services:
        return FluentIconKind::Services;
    case NavigationSection::Settings:
        return FluentIconKind::Settings;
    }
    return FluentIconKind::Processes;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setObjectName(QStringLiteral("TaskManagerWindow"));
    setWindowTitle(QStringLiteral("Task Manager"));
    setWindowIcon(createFluentIcon(FluentIconKind::Processes, QColor(QStringLiteral("#0067C0")), 24));
    resize(1100, 700);
    setMinimumSize(820, 520);

    setupUi();
    applyFluentStyleSheet();
}

void MainWindow::setupUi()
{
    auto *rootWidget = new QWidget(this);
    rootWidget->setObjectName(QStringLiteral("RootContainer"));
    setCentralWidget(rootWidget);

    auto *rootLayout = new QVBoxLayout(rootWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Top Header Bar
    auto *headerBar = new QWidget(rootWidget);
    headerBar->setObjectName(QStringLiteral("HeaderBar"));
    headerBar->setFixedHeight(52);
    auto *headerLayout = new QHBoxLayout(headerBar);
    headerLayout->setContentsMargins(10, 8, 16, 8);
    headerLayout->setSpacing(10);

    menuToggleButton_ = new QToolButton(headerBar);
    menuToggleButton_->setObjectName(QStringLiteral("MenuToggleButton"));
    menuToggleButton_->setIcon(createFluentIcon(FluentIconKind::Menu, QColor(QStringLiteral("#242424")), 18));
    menuToggleButton_->setIconSize(QSize(18, 18));
    menuToggleButton_->setFixedSize(36, 36);
    menuToggleButton_->setCursor(Qt::PointingHandCursor);
    menuToggleButton_->setToolTip(QStringLiteral("Toggle navigation pane"));
    headerLayout->addWidget(menuToggleButton_);

    auto *appIconLabel = new QLabel(headerBar);
    appIconLabel->setPixmap(createFluentIcon(FluentIconKind::Processes, QColor(QStringLiteral("#0067C0")), 18).pixmap(18, 18));
    appIconLabel->setFixedSize(20, 20);
    headerLayout->addWidget(appIconLabel);

    auto *appTitleLabel = new QLabel(QStringLiteral("Task Manager"), headerBar);
    appTitleLabel->setObjectName(QStringLiteral("AppTitleLabel"));
    headerLayout->addWidget(appTitleLabel);

    headerLayout->addStretch(1);

    searchInput_ = new QLineEdit(headerBar);
    searchInput_->setObjectName(QStringLiteral("SearchEdit"));
    searchInput_->setPlaceholderText(QStringLiteral("Type a name or PID to search"));
    searchInput_->setClearButtonEnabled(true);
    searchInput_->setMinimumWidth(220);
    searchInput_->setMaximumWidth(400);
    searchInput_->setFixedHeight(32);
    searchInput_->addAction(
        createFluentIcon(FluentIconKind::Search, QColor(QStringLiteral("#5C5C5C")), 16),
        QLineEdit::LeadingPosition);
    headerLayout->addWidget(searchInput_, 2);

    headerLayout->addStretch(1);

    headerSummaryLabel_ = new QLabel(QStringLiteral("CPU --  ·  Memory --"), headerBar);
    headerSummaryLabel_->setObjectName(QStringLiteral("HeaderSummaryLabel"));
    headerSummaryLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    headerLayout->addWidget(headerSummaryLabel_);

    rootLayout->addWidget(headerBar);

    // Body: Left Navigation Sidebar + Right Content Surface
    auto *bodyWidget = new QWidget(rootWidget);
    auto *bodyLayout = new QHBoxLayout(bodyWidget);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);

    sidebar_ = new NavigationSidebar(bodyWidget);
    bodyLayout->addWidget(sidebar_);

    auto *contentSurface = new QFrame(bodyWidget);
    contentSurface->setObjectName(QStringLiteral("ContentSurface"));
    auto *surfaceLayout = new QVBoxLayout(contentSurface);
    surfaceLayout->setContentsMargins(0, 0, 0, 0);
    surfaceLayout->setSpacing(0);

    // Command Bar
    auto *commandBar = new QWidget(contentSurface);
    commandBar->setObjectName(QStringLiteral("CommandBar"));
    commandBar->setFixedHeight(48);
    auto *commandLayout = new QHBoxLayout(commandBar);
    commandLayout->setContentsMargins(18, 6, 16, 6);
    commandLayout->setSpacing(10);

    pageTitleLabel_ = new QLabel(QStringLiteral("Processes"), commandBar);
    pageTitleLabel_->setObjectName(QStringLiteral("PageTitleLabel"));
    commandLayout->addWidget(pageTitleLabel_);

    processCountLabel_ = new QLabel(QStringLiteral("Loading..."), commandBar);
    processCountLabel_->setObjectName(QStringLiteral("ProcessCountBadge"));
    commandLayout->addWidget(processCountLabel_);

    commandLayout->addStretch(1);

    commandActionsContainer_ = new QWidget(commandBar);
    auto *actionsLayout = new QHBoxLayout(commandActionsContainer_);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    actionsLayout->setSpacing(6);

    pauseResumeButton_ = new QToolButton(commandActionsContainer_);
    pauseResumeButton_->setObjectName(QStringLiteral("CommandButton"));
    pauseResumeButton_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    pauseResumeButton_->setIcon(createFluentIcon(FluentIconKind::Pause, QColor(QStringLiteral("#242424")), 15));
    pauseResumeButton_->setIconSize(QSize(15, 15));
    pauseResumeButton_->setText(QStringLiteral("Pause updates"));
    pauseResumeButton_->setCursor(Qt::PointingHandCursor);
    actionsLayout->addWidget(pauseResumeButton_);

    speedButton_ = new QToolButton(commandActionsContainer_);
    speedButton_->setObjectName(QStringLiteral("CommandButton"));
    speedButton_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    speedButton_->setPopupMode(QToolButton::InstantPopup);
    speedButton_->setIcon(createFluentIcon(FluentIconKind::Speed, QColor(QStringLiteral("#242424")), 15));
    speedButton_->setIconSize(QSize(15, 15));
    speedButton_->setText(QStringLiteral("Update speed: Normal"));
    speedButton_->setCursor(Qt::PointingHandCursor);

    auto *speedMenu = new QMenu(speedButton_);
    auto *speedGroup = new QActionGroup(speedMenu);
    speedGroup->setExclusive(true);

    highSpeedAction_ = speedMenu->addAction(QStringLiteral("High (0.5 s)"));
    highSpeedAction_->setCheckable(true);
    speedGroup->addAction(highSpeedAction_);

    normalSpeedAction_ = speedMenu->addAction(QStringLiteral("Normal (1.0 s)"));
    normalSpeedAction_->setCheckable(true);
    normalSpeedAction_->setChecked(true);
    speedGroup->addAction(normalSpeedAction_);

    lowSpeedAction_ = speedMenu->addAction(QStringLiteral("Low (2.0 s)"));
    lowSpeedAction_->setCheckable(true);
    speedGroup->addAction(lowSpeedAction_);

    speedButton_->setMenu(speedMenu);
    actionsLayout->addWidget(speedButton_);

    optionsButton_ = new QToolButton(commandActionsContainer_);
    optionsButton_->setObjectName(QStringLiteral("CommandButton"));
    optionsButton_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    optionsButton_->setPopupMode(QToolButton::InstantPopup);
    optionsButton_->setIcon(createFluentIcon(FluentIconKind::Details, QColor(QStringLiteral("#242424")), 15));
    optionsButton_->setIconSize(QSize(15, 15));
    optionsButton_->setText(QStringLiteral("View options"));
    optionsButton_->setCursor(Qt::PointingHandCursor);

    auto *optionsMenu = new QMenu(optionsButton_);
    auto *sortCpuAction = optionsMenu->addAction(QStringLiteral("Sort by CPU % (highest first)"));
    auto *sortMemoryAction = optionsMenu->addAction(QStringLiteral("Sort by Memory (highest first)"));
    auto *sortPidAction = optionsMenu->addAction(QStringLiteral("Sort by PID (ascending)"));
    optionsMenu->addSeparator();
    auto *clearFilterAction = optionsMenu->addAction(QStringLiteral("Clear search filter"));
    optionsButton_->setMenu(optionsMenu);
    actionsLayout->addWidget(optionsButton_);

    commandLayout->addWidget(commandActionsContainer_);
    surfaceLayout->addWidget(commandBar);

    // Stacked Content Pages
    contentStack_ = new QStackedWidget(contentSurface);
    setupProcessesPage();
    setupPlaceholderPages();
    surfaceLayout->addWidget(contentStack_, 1);

    // Subtle Footer Status Strip
    auto *footerBar = new QWidget(contentSurface);
    footerBar->setObjectName(QStringLiteral("FooterBar"));
    footerBar->setFixedHeight(28);
    auto *footerLayout = new QHBoxLayout(footerBar);
    footerLayout->setContentsMargins(18, 0, 16, 0);
    footerLayout->setSpacing(12);

    footerStatusLabel_ = new QLabel(QStringLiteral("Waiting for initial snapshot..."), footerBar);
    footerStatusLabel_->setObjectName(QStringLiteral("FooterLabel"));
    footerLayout->addWidget(footerStatusLabel_);

    footerLayout->addStretch(1);

    footerMetricsLabel_ = new QLabel(QStringLiteral("Native /proc monitoring"), footerBar);
    footerMetricsLabel_->setObjectName(QStringLiteral("FooterLabel"));
    footerLayout->addWidget(footerMetricsLabel_);

    surfaceLayout->addWidget(footerBar);
    bodyLayout->addWidget(contentSurface, 1);
    rootLayout->addWidget(bodyWidget, 1);

    // Signals & Shortcuts
    connect(menuToggleButton_, &QToolButton::clicked, this, [this]() {
        sidebar_->setCompact(!sidebar_->isCompact());
    });

    connect(sidebar_, &NavigationSidebar::sectionSelected, this, [this](NavigationSection section) {
        contentStack_->setCurrentIndex(static_cast<int>(section));
        updateSectionHeader(section);
    });

    connect(searchInput_, &QLineEdit::textChanged, this, [this](const QString &text) {
        processProxy_->setSearchText(text);
        updateProcessCountLabel();
    });

    connect(pauseResumeButton_, &QToolButton::clicked, this, [this]() {
        setMonitoringPaused(!monitoringPaused_);
    });

    connect(highSpeedAction_, &QAction::triggered, this, [this]() {
        updateIntervalCheckmarks(500);
        emit monitoringIntervalRequested(500);
    });
    connect(normalSpeedAction_, &QAction::triggered, this, [this]() {
        updateIntervalCheckmarks(1000);
        emit monitoringIntervalRequested(1000);
    });
    connect(lowSpeedAction_, &QAction::triggered, this, [this]() {
        updateIntervalCheckmarks(2000);
        emit monitoringIntervalRequested(2000);
    });

    connect(sortCpuAction, &QAction::triggered, this, [this]() {
        processTable_->sortByColumn(ProcessTableModel::Cpu, Qt::DescendingOrder);
    });
    connect(sortMemoryAction, &QAction::triggered, this, [this]() {
        processTable_->sortByColumn(ProcessTableModel::Memory, Qt::DescendingOrder);
    });
    connect(sortPidAction, &QAction::triggered, this, [this]() {
        processTable_->sortByColumn(ProcessTableModel::Pid, Qt::AscendingOrder);
    });
    connect(clearFilterAction, &QAction::triggered, searchInput_, &QLineEdit::clear);

    auto *findShortcut = new QShortcut(QKeySequence::Find, this);
    connect(findShortcut, &QShortcut::activated, this, [this]() {
        searchInput_->setFocus(Qt::ShortcutFocusReason);
        searchInput_->selectAll();
    });

    updateSectionHeader(NavigationSection::Processes);
}

void MainWindow::setupProcessesPage()
{
    auto *page = new QWidget(contentStack_);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    processModel_ = new ProcessTableModel(this);
    processProxy_ = new ProcessFilterProxy(this);
    processProxy_->setDynamicSortFilter(true);
    processProxy_->setSourceModel(processModel_);

    processTable_ = new QTableView(page);
    processTable_->setObjectName(QStringLiteral("ProcessTable"));
    processTable_->setModel(processProxy_);
    processTable_->setItemDelegate(new ProcessItemDelegate(processTable_));
    processTable_->setSortingEnabled(true);
    processTable_->sortByColumn(ProcessTableModel::Cpu, Qt::DescendingOrder);
    processTable_->setAlternatingRowColors(true);
    processTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    processTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    processTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processTable_->setShowGrid(false);
    processTable_->setMouseTracking(true);
    processTable_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    processTable_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    processTable_->setWordWrap(false);
    processTable_->setTextElideMode(Qt::ElideRight);
    processTable_->setFrameShape(QFrame::NoFrame);
    processTable_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(processTable_, &QTableView::customContextMenuRequested, this, &MainWindow::showProcessMenu);
    connect(processTable_->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this] { updateDetails(); });

    processTable_->verticalHeader()->setVisible(false);
    processTable_->verticalHeader()->setDefaultSectionSize(34);
    processTable_->verticalHeader()->setMinimumSectionSize(34);

    auto *header = processTable_->horizontalHeader();
    header->setObjectName(QStringLiteral("ProcessTableHeader"));
    header->setHighlightSections(false);
    header->setSortIndicatorShown(true);
    header->setSectionsClickable(true);
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(56);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    header->setSectionResizeMode(ProcessTableModel::Pid, QHeaderView::Interactive);
    header->setSectionResizeMode(ProcessTableModel::Name, QHeaderView::Stretch);
    header->setSectionResizeMode(ProcessTableModel::User, QHeaderView::Interactive);
    header->setSectionResizeMode(ProcessTableModel::State, QHeaderView::Interactive);
    header->setSectionResizeMode(ProcessTableModel::Cpu, QHeaderView::Interactive);
    header->setSectionResizeMode(ProcessTableModel::Memory, QHeaderView::Interactive);
    header->setSectionResizeMode(ProcessTableModel::Nice, QHeaderView::Interactive);

    processTable_->setColumnWidth(ProcessTableModel::Pid, 78);
    processTable_->setColumnWidth(ProcessTableModel::User, 124);
    processTable_->setColumnWidth(ProcessTableModel::State, 66);
    processTable_->setColumnWidth(ProcessTableModel::Cpu, 94);
    processTable_->setColumnWidth(ProcessTableModel::Memory, 112);
    processTable_->setColumnWidth(ProcessTableModel::Nice, 66);

    layout->addWidget(processTable_, 1);
    contentStack_->addWidget(page);
}

void MainWindow::setupPlaceholderPages()
{
    performanceWidget_ = new PerformanceWidget(contentStack_);
    contentStack_->addWidget(performanceWidget_);
    contentStack_->addWidget(createPlaceholderPage(
        NavigationSection::AppHistory,
        QStringLiteral("App history"),
        QStringLiteral("Historical per-application resource aggregation is not implemented in this milestone.")));
    contentStack_->addWidget(createPlaceholderPage(
        NavigationSection::StartupApps,
        QStringLiteral("Startup apps"),
        QStringLiteral("Desktop autostart inspection is not implemented in this milestone.")));
    contentStack_->addWidget(createPlaceholderPage(
        NavigationSection::Users,
        QStringLiteral("Users"),
        QStringLiteral("Per-user session grouping is not implemented in this milestone.")));
    auto *detailsPage = new QWidget(contentStack_);
    auto *detailsLayout = new QVBoxLayout(detailsPage);
    detailsLayout->setContentsMargins(32, 32, 32, 32);
    detailsLabel_ = new QLabel(QStringLiteral("Select a process in Processes to view its live details."), detailsPage);
    detailsLabel_->setWordWrap(true);
    detailsLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    detailsLayout->addWidget(detailsLabel_);
    detailsLayout->addStretch();
    contentStack_->addWidget(detailsPage);
    contentStack_->addWidget(createPlaceholderPage(
        NavigationSection::Services,
        QStringLiteral("Services"),
        QStringLiteral("System service unit inspection is not implemented in this milestone.")));
    contentStack_->addWidget(createPlaceholderPage(
        NavigationSection::Settings,
        QStringLiteral("Settings"),
        QStringLiteral("Persistent Task Manager preferences are not implemented in this milestone.")));
}

QWidget *MainWindow::createPlaceholderPage(
    NavigationSection section,
    const QString &title,
    const QString &description)
{
    auto *page = new QWidget(contentStack_);
    page->setObjectName(QStringLiteral("PlaceholderPage"));
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->addStretch(1);

    auto *card = new QFrame(page);
    card->setObjectName(QStringLiteral("PlaceholderCard"));
    card->setMaximumWidth(460);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(28, 28, 28, 28);
    cardLayout->setSpacing(10);
    cardLayout->setAlignment(Qt::AlignCenter);

    auto *iconLabel = new QLabel(card);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setPixmap(createFluentIcon(sectionIconKind(section), QColor(QStringLiteral("#0067C0")), 36).pixmap(36, 36));
    cardLayout->addWidget(iconLabel);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("PlaceholderTitle"));
    titleLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(titleLabel);

    auto *badgeLabel = new QLabel(QStringLiteral("Future Milestone — Not Yet Implemented"), card);
    badgeLabel->setObjectName(QStringLiteral("PlaceholderBadge"));
    badgeLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(badgeLabel);

    auto *descLabel = new QLabel(description, card);
    descLabel->setObjectName(QStringLiteral("PlaceholderDescription"));
    descLabel->setWordWrap(true);
    descLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(descLabel);

    auto *backButton = new QToolButton(card);
    backButton->setObjectName(QStringLiteral("AccentButton"));
    backButton->setText(QStringLiteral("Return to Processes"));
    backButton->setCursor(Qt::PointingHandCursor);
    connect(backButton, &QToolButton::clicked, this, [this]() {
        sidebar_->setActiveSection(NavigationSection::Processes);
        contentStack_->setCurrentIndex(static_cast<int>(NavigationSection::Processes));
        updateSectionHeader(NavigationSection::Processes);
    });
    cardLayout->addSpacing(6);
    cardLayout->addWidget(backButton, 0, Qt::AlignCenter);

    layout->addWidget(card, 0, Qt::AlignCenter);
    layout->addStretch(2);
    return page;
}

void MainWindow::applySnapshot(const MonitoringSnapshot &snapshot)
{
    performanceWidget_->updateStats(snapshot.systemStats);
    if (!snapshot.complete) {
        if (!snapshot.status.isEmpty()) {
            handleMonitoringError(snapshot.status);
        }
        return;
    }

    hasReceivedSnapshot_ = true;

    // Preserve selected process identity & scroll offset across model updates
    int selectedPid = -1;
    std::uint64_t selectedStartTime = 0;
    const QModelIndex currentProxyIndex = processTable_->currentIndex();
    if (currentProxyIndex.isValid()) {
        const QModelIndex sourceIndex = processProxy_->mapToSource(currentProxyIndex);
        if (const ProcessInfo *selected = processModel_->processAt(sourceIndex.row())) {
            selectedPid = selected->processId;
            selectedStartTime = selected->startTimeTicks;
        }
    }
    const int previousScroll = processTable_->verticalScrollBar()->value();

    processModel_->setProcesses(snapshot.processes);

    if (selectedPid >= 0) {
        for (int row = 0; row < processModel_->rowCount(); ++row) {
            const ProcessInfo *candidate = processModel_->processAt(row);
            if (candidate != nullptr
                && candidate->processId == selectedPid
                && candidate->startTimeTicks == selectedStartTime) {
                const QModelIndex targetProxy = processProxy_->mapFromSource(processModel_->index(row, 0));
                if (targetProxy.isValid()) {
                    processTable_->selectionModel()->setCurrentIndex(
                        targetProxy,
                        QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
                }
                break;
            }
        }
    }
    processTable_->verticalScrollBar()->setValue(previousScroll);

    const QLocale locale;
    const QString cpuText = snapshot.systemStats.hasPreviousCpuSample
        ? QString::number(snapshot.systemStats.overallCpuUsagePercent, 'f', 1) + QStringLiteral("%")
        : QStringLiteral("--");
    const QString memUsedText = locale.formattedDataSize(
        static_cast<qint64>(snapshot.systemStats.usedMemoryBytes),
        1,
        QLocale::DataSizeIecFormat);
    const QString memTotalText = locale.formattedDataSize(
        static_cast<qint64>(snapshot.systemStats.totalMemoryBytes),
        1,
        QLocale::DataSizeIecFormat);

    headerSummaryLabel_->setText(
        QStringLiteral("CPU %1  ·  Memory %2 / %3")
            .arg(cpuText, memUsedText, memTotalText));

    updateProcessCountLabel();

    const QString localTime = snapshot.timestamp.toLocalTime().toString(QStringLiteral("HH:mm:ss"));
    footerStatusLabel_->setText(
        monitoringPaused_
            ? QStringLiteral("Paused · Last updated %1").arg(localTime)
            : QStringLiteral("Live · Updated %1 (%2 ms)")
                  .arg(localTime)
                  .arg(snapshot.collectionDurationMilliseconds));
    footerMetricsLabel_->setText(
        QStringLiteral("CPU %1  ·  RAM %2%")
            .arg(cpuText)
            .arg(QString::number(snapshot.systemStats.memoryUtilizationPercent, 'f', 1)));
}

void MainWindow::handleMonitoringError(const QString &message)
{
    footerStatusLabel_->setText(QStringLiteral("Monitoring error: %1").arg(message));
}

void MainWindow::updateSectionHeader(NavigationSection section)
{
    pageTitleLabel_->setText(sectionDisplayName(section));
    const bool isProcesses = (section == NavigationSection::Processes);
    processCountLabel_->setVisible(isProcesses);
    commandActionsContainer_->setVisible(isProcesses);
    searchInput_->setEnabled(isProcesses);
}

void MainWindow::updateProcessCountLabel()
{
    if (!hasReceivedSnapshot_) {
        processCountLabel_->setText(QStringLiteral("Loading..."));
        return;
    }

    const int totalCount = processModel_->rowCount();
    const int visibleCount = processProxy_->rowCount();
    if (searchInput_->text().isEmpty()) {
        processCountLabel_->setText(QStringLiteral("%1 processes").arg(totalCount));
    } else {
        processCountLabel_->setText(
            QStringLiteral("%1 of %2 shown").arg(visibleCount).arg(totalCount));
    }
}

void MainWindow::updateIntervalCheckmarks(int intervalMilliseconds)
{
    highSpeedAction_->setChecked(intervalMilliseconds <= 500);
    normalSpeedAction_->setChecked(intervalMilliseconds > 500 && intervalMilliseconds <= 1000);
    lowSpeedAction_->setChecked(intervalMilliseconds > 1000);

    if (intervalMilliseconds <= 500) {
        speedButton_->setText(QStringLiteral("Update speed: High"));
    } else if (intervalMilliseconds <= 1000) {
        speedButton_->setText(QStringLiteral("Update speed: Normal"));
    } else {
        speedButton_->setText(QStringLiteral("Update speed: Low"));
    }
}

void MainWindow::setMonitoringPaused(bool paused)
{
    monitoringPaused_ = paused;
    if (paused) {
        pauseResumeButton_->setIcon(createFluentIcon(FluentIconKind::Play, QColor(QStringLiteral("#0067C0")), 15));
        pauseResumeButton_->setText(QStringLiteral("Resume updates"));
        footerStatusLabel_->setText(QStringLiteral("Paused"));
        emit monitoringPauseRequested();
    } else {
        pauseResumeButton_->setIcon(createFluentIcon(FluentIconKind::Pause, QColor(QStringLiteral("#242424")), 15));
        pauseResumeButton_->setText(QStringLiteral("Pause updates"));
        footerStatusLabel_->setText(QStringLiteral("Resuming live updates..."));
        emit monitoringResumeRequested();
    }
}

void MainWindow::updateDetails()
{
    const QModelIndex proxyIndex = processTable_->currentIndex();
    const QModelIndex sourceIndex = processProxy_->mapToSource(proxyIndex);
    const ProcessInfo *process = processModel_->processAt(sourceIndex.row());
    if (process == nullptr) {
        detailsLabel_->setText(QStringLiteral("Select a process in Processes to view its live details."));
        return;
    }
    const QLocale locale;
    detailsLabel_->setText(QStringLiteral("<h2>%1</h2><p><b>PID:</b> %2 &nbsp; <b>Parent PID:</b> %3</p>"
        "<p><b>User:</b> %4 &nbsp; <b>State:</b> %5 &nbsp; <b>Nice:</b> %6</p>"
        "<p><b>CPU:</b> %7% &nbsp; <b>Resident memory:</b> %8</p>"
        "<p><b>Start-time ticks:</b> %9</p>")
        .arg(QString::fromStdString(process->name)).arg(process->processId).arg(process->parentProcessId)
        .arg(QString::fromStdString(process->user)).arg(QChar::fromLatin1(process->state)).arg(process->niceValue)
        .arg(QString::number(process->cpuUsagePercent, 'f', 1))
        .arg(locale.formattedDataSize(static_cast<qint64>(process->residentMemoryBytes)))
        .arg(static_cast<qulonglong>(process->startTimeTicks)));
}

void MainWindow::showProcessMenu(const QPoint &position)
{
    const QModelIndex sourceIndex = processProxy_->mapToSource(processTable_->indexAt(position));
    const ProcessInfo *selected = processModel_->processAt(sourceIndex.row());
    if (selected == nullptr) return;
    const ProcessInfo process = *selected;
    const bool protectedProcess = process.processId <= 1 || process.processId == QCoreApplication::applicationPid();
    QMenu menu(this);
    QAction *endTask = menu.addAction(QStringLiteral("End task"));
    QAction *forceKill = menu.addAction(QStringLiteral("Force kill…"));
    QMenu *priority = menu.addMenu(QStringLiteral("Priority"));
    QAction *high = priority->addAction(QStringLiteral("High (-10)"));
    QAction *normal = priority->addAction(QStringLiteral("Normal (0)"));
    QAction *low = priority->addAction(QStringLiteral("Low (10)"));
    QAction *custom = priority->addAction(QStringLiteral("Custom…"));
    endTask->setEnabled(!protectedProcess); forceKill->setEnabled(!protectedProcess); priority->setEnabled(!protectedProcess);
    QAction *chosen = menu.exec(processTable_->viewport()->mapToGlobal(position));
    if (chosen == nullptr) return;
    if (chosen == endTask) emit terminateProcessRequested(process);
    else if (chosen == forceKill) { if (QMessageBox::warning(this, QStringLiteral("Force kill process"), QStringLiteral("Send SIGKILL to %1? Unsaved work may be lost.").arg(process.processId), QMessageBox::Yes|QMessageBox::Cancel) != QMessageBox::Yes) return; emit forceKillProcessRequested(process); }
    else { int nice = chosen==high?-10:chosen==normal?0:chosen==low?10:process.niceValue; if(chosen==custom){bool ok=false;nice=QInputDialog::getInt(this,QStringLiteral("Custom priority"),QStringLiteral("Nice value (-20 to 19):"),nice,-20,19,1,&ok);if(!ok)return;} emit niceProcessRequested(process,nice); }
}

void MainWindow::handleProcessOperationFinished(ProcessOperationResult result)
{
    QMessageBox::information(this, result.success ? QStringLiteral("Process action") : QStringLiteral("Process action failed"), result.message);
}

void MainWindow::applyFluentStyleSheet()
{
    setStyleSheet(QStringLiteral(R"(
        QMainWindow#TaskManagerWindow,
        QWidget#RootContainer,
        QWidget#HeaderBar,
        QWidget#NavigationSidebar {
            background-color: #F3F3F3;
            color: #1A1A1A;
            font-family: "Segoe UI", "Inter", "Noto Sans", sans-serif;
            font-size: 13px;
        }

        QToolButton#MenuToggleButton {
            background: transparent;
            border: none;
            border-radius: 6px;
        }
        QToolButton#MenuToggleButton:hover {
            background-color: #E7E7E7;
        }
        QToolButton#MenuToggleButton:pressed {
            background-color: #DCDCDC;
        }

        QLabel#AppTitleLabel {
            font-size: 14px;
            font-weight: 600;
            color: #1A1A1A;
        }

        QLabel#HeaderSummaryLabel {
            font-size: 12px;
            color: #555555;
            background-color: #EAEAEA;
            border: 1px solid #DFDFDF;
            border-radius: 6px;
            padding: 4px 10px;
        }

        QLineEdit#SearchEdit {
            background-color: #FFFFFF;
            color: #1A1A1A;
            border: 1px solid #D6D6D6;
            border-bottom: 2px solid #8D8D8D;
            border-radius: 6px;
            padding: 3px 10px;
            font-size: 13px;
            selection-background-color: #0067C0;
            selection-color: #FFFFFF;
        }
        QLineEdit#SearchEdit:hover {
            border-color: #C7C7C7;
            border-bottom-color: #6B6B6B;
        }
        QLineEdit#SearchEdit:focus {
            border-color: #D6D6D6;
            border-bottom: 2px solid #0067C0;
        }
        QLineEdit#SearchEdit:disabled {
            background-color: #EFEFEF;
            color: #9A9A9A;
        }

        QFrame#SidebarDivider {
            background-color: #E2E2E2;
            border: none;
            margin: 2px 8px;
        }

        QPushButton#NavItemButton {
            background-color: transparent;
            border: none;
            border-radius: 6px;
            color: #242424;
            font-size: 13px;
            font-weight: 400;
            text-align: left;
            padding: 0 12px 0 14px;
        }
        QPushButton#NavItemButton[compact="true"] {
            text-align: center;
            padding: 0 0 0 2px;
        }
        QPushButton#NavItemButton:hover {
            background-color: #EAEAEA;
        }
        QPushButton#NavItemButton:checked {
            background-color: #EAEAEA;
            color: #1A1A1A;
            font-weight: 600;
        }
        QPushButton#NavItemButton:checked:hover {
            background-color: #E4E4E4;
        }

        QFrame#ContentSurface {
            background-color: #FFFFFF;
            border-top: 1px solid #E5E5E5;
            border-left: 1px solid #E5E5E5;
            border-top-left-radius: 8px;
        }

        QWidget#CommandBar {
            background-color: #FFFFFF;
            border-bottom: 1px solid #EBEBEB;
            border-top-left-radius: 8px;
        }

        QLabel#PageTitleLabel {
            font-size: 18px;
            font-weight: 600;
            color: #1A1A1A;
        }

        QLabel#ProcessCountBadge {
            font-size: 12px;
            color: #5A5A5A;
            background-color: #F4F4F4;
            border: 1px solid #E6E6E6;
            border-radius: 10px;
            padding: 2px 9px;
        }

        QToolButton#CommandButton {
            background-color: #FAFAFA;
            border: 1px solid #E2E2E2;
            border-radius: 6px;
            color: #1F1F1F;
            font-size: 12px;
            font-weight: 500;
            padding: 5px 10px;
        }
        QToolButton#CommandButton:hover {
            background-color: #F0F0F0;
            border-color: #D2D2D2;
        }
        QToolButton#CommandButton:pressed {
            background-color: #E6E6E6;
        }
        QToolButton#CommandButton::menu-indicator {
            image: none;
            width: 0px;
        }

        QTableView#ProcessTable {
            background-color: #FFFFFF;
            alternate-background-color: #FAFBFD;
            color: #1A1A1A;
            border: none;
            outline: none;
        }

        QHeaderView#ProcessTableHeader::section {
            background-color: #FAFAFA;
            color: #4A4A4A;
            font-size: 12px;
            font-weight: 600;
            padding: 7px 10px;
            border: none;
            border-bottom: 1px solid #E5E5E5;
            border-right: 1px solid #EFEFEF;
        }
        QHeaderView#ProcessTableHeader::section:hover {
            background-color: #F0F3F7;
            color: #1A1A1A;
        }
        QHeaderView#ProcessTableHeader::section:pressed {
            background-color: #E6ECF3;
        }

        QWidget#FooterBar {
            background-color: #FAFAFA;
            border-top: 1px solid #EBEBEB;
        }
        QLabel#FooterLabel {
            font-size: 11px;
            color: #616161;
        }

        QWidget#PlaceholderPage {
            background-color: #FFFFFF;
        }
        QFrame#PlaceholderCard {
            background-color: #FAFAFA;
            border: 1px solid #E6E6E6;
            border-radius: 8px;
        }
        QLabel#PlaceholderTitle {
            font-size: 18px;
            font-weight: 600;
            color: #1A1A1A;
        }
        QLabel#PlaceholderBadge {
            font-size: 11px;
            font-weight: 600;
            color: #0067C0;
            background-color: #EBF3FC;
            border-radius: 10px;
            padding: 3px 10px;
        }
        QLabel#PlaceholderDescription {
            font-size: 13px;
            color: #5C5C5C;
        }
        QToolButton#AccentButton {
            background-color: #0067C0;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            font-size: 13px;
            font-weight: 500;
            padding: 7px 16px;
        }
        QToolButton#AccentButton:hover {
            background-color: #005A9E;
        }

        QMenu {
            background-color: #FFFFFF;
            border: 1px solid #DCDCDC;
            border-radius: 6px;
            padding: 4px;
            color: #1A1A1A;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #EEF4FA;
            color: #1A1A1A;
        }

        QScrollBar:vertical {
            background: transparent;
            width: 10px;
            margin: 2px;
        }
        QScrollBar::handle:vertical {
            background: #CCCCCC;
            min-height: 28px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical:hover {
            background: #A8A8A8;
        }
        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical,
        QScrollBar::sub-page:vertical {
            background: none;
            height: 0px;
        }

        QScrollBar:horizontal {
            background: transparent;
            height: 10px;
            margin: 2px;
        }
        QScrollBar::handle:horizontal {
            background: #CCCCCC;
            min-width: 28px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #A8A8A8;
        }
        QScrollBar::add-line:horizontal,
        QScrollBar::sub-line:horizontal,
        QScrollBar::add-page:horizontal,
        QScrollBar::sub-page:horizontal {
            background: none;
            width: 0px;
        }
    )"));
}

} // namespace taskmanager
