#pragma once

#include <QVector>
#include <QWidget>

class QButtonGroup;
class QPushButton;

namespace taskmanager {

enum class NavigationSection {
    Processes,
    Performance,
    AppHistory,
    StartupApps,
    Users,
    Details,
    Services,
    Settings
};

class NavigationSidebar final : public QWidget {
    Q_OBJECT

public:
    explicit NavigationSidebar(QWidget *parent = nullptr);

    [[nodiscard]] NavigationSection activeSection() const noexcept;
    [[nodiscard]] bool isCompact() const noexcept;

public slots:
    void setActiveSection(NavigationSection section);
    void setCompact(bool compact);

signals:
    void sectionSelected(NavigationSection section);

private:
    struct NavEntry {
        NavigationSection section;
        QString title;
        QPushButton *button {nullptr};
    };

    void updateItemStyles();

    QButtonGroup *buttonGroup_ {nullptr};
    QVector<NavEntry> entries_;
    NavigationSection activeSection_ {NavigationSection::Processes};
    bool compact_ {false};
};

} // namespace taskmanager

