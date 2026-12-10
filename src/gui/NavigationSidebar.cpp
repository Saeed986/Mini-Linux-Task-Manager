#include "gui/NavigationSidebar.h"

#include "gui/FluentIcons.h"

#include <QButtonGroup>
#include <QFrame>
#include <QPainter>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace taskmanager {
namespace {

class NavigationButton final : public QPushButton {
public:
    NavigationButton(FluentIconKind iconKind, const QString &label, QWidget *parent = nullptr)
        : QPushButton(parent)
        , iconKind_(iconKind)
        , fullText_(label)
    {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(38);
        setIconSize(QSize(18, 18));
        setToolTip(label);
        setCompactMode(false);
    }

    void setCompactMode(bool compact)
    {
        compact_ = compact;
        setText(compact ? QString() : fullText_);
        refreshAppearance();
    }

    void refreshAppearance()
    {
        const QColor iconColor = isChecked()
            ? QColor(QStringLiteral("#0067C0"))
            : QColor(QStringLiteral("#3F3F3F"));
        setIcon(createFluentIcon(iconKind_, iconColor, 18));
        setProperty("compact", compact_);
        style()->unpolish(this);
        style()->polish(this);
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QPushButton::paintEvent(event);
        if (isChecked()) {
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(QStringLiteral("#0067C0")));
            const qreal pillHeight = 16.0;
            const qreal y = (height() - pillHeight) / 2.0;
            painter.drawRoundedRect(QRectF(2.0, y, 3.0, pillHeight), 1.5, 1.5);
        }
    }

private:
    FluentIconKind iconKind_;
    QString fullText_;
    bool compact_ {false};
};

} // namespace

NavigationSidebar::NavigationSidebar(QWidget *parent)
    : QWidget(parent)
    , buttonGroup_(new QButtonGroup(this))
{
    setObjectName(QStringLiteral("NavigationSidebar"));
    setFixedWidth(208);

    buttonGroup_->setExclusive(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 8);
    layout->setSpacing(2);

    struct Descriptor {
        NavigationSection section;
        FluentIconKind icon;
        const char *title;
        bool pinnedBottom;
    };

    const Descriptor descriptors[] = {
        {NavigationSection::Processes, FluentIconKind::Processes, "Processes", false},
        {NavigationSection::Performance, FluentIconKind::Performance, "Performance", false},
        {NavigationSection::AppHistory, FluentIconKind::AppHistory, "App history", false},
        {NavigationSection::StartupApps, FluentIconKind::StartupApps, "Startup apps", false},
        {NavigationSection::Users, FluentIconKind::Users, "Users", false},
        {NavigationSection::Details, FluentIconKind::Details, "Details", false},
        {NavigationSection::Services, FluentIconKind::Services, "Services", false},
        {NavigationSection::Settings, FluentIconKind::Settings, "Settings", true},
    };

    for (const auto &desc : descriptors) {
        if (desc.pinnedBottom) {
            layout->addStretch(1);
            auto *divider = new QFrame(this);
            divider->setObjectName(QStringLiteral("SidebarDivider"));
            divider->setFrameShape(QFrame::HLine);
            divider->setFixedHeight(1);
            layout->addWidget(divider);
            layout->addSpacing(4);
        }

        const QString title = QString::fromUtf8(desc.title);
        auto *button = new NavigationButton(desc.icon, title, this);
        button->setObjectName(QStringLiteral("NavItemButton"));
        const int id = static_cast<int>(desc.section);
        buttonGroup_->addButton(button, id);
        layout->addWidget(button);
        entries_.push_back({desc.section, title, button});
    }

    connect(buttonGroup_, &QButtonGroup::idClicked, this, [this](int id) {
        const auto section = static_cast<NavigationSection>(id);
        activeSection_ = section;
        updateItemStyles();
        emit sectionSelected(section);
    });

    setActiveSection(NavigationSection::Processes);
}

NavigationSection NavigationSidebar::activeSection() const noexcept
{
    return activeSection_;
}

bool NavigationSidebar::isCompact() const noexcept
{
    return compact_;
}

void NavigationSidebar::setActiveSection(NavigationSection section)
{
    activeSection_ = section;
    if (auto *button = buttonGroup_->button(static_cast<int>(section))) {
        button->setChecked(true);
    }
    updateItemStyles();
}

void NavigationSidebar::setCompact(bool compact)
{
    if (compact_ == compact) {
        return;
    }
    compact_ = compact;
    setFixedWidth(compact ? 52 : 208);
    for (const auto &entry : entries_) {
        static_cast<NavigationButton *>(entry.button)->setCompactMode(compact);
    }
}

void NavigationSidebar::updateItemStyles()
{
    for (const auto &entry : entries_) {
        static_cast<NavigationButton *>(entry.button)->refreshAppearance();
    }
}

} // namespace taskmanager
