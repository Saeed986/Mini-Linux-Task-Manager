#include "gui/ProcessItemDelegate.h"

#include "gui/FluentIcons.h"
#include "gui/ProcessTableModel.h"

#include <QFontMetrics>
#include <QPainter>

namespace taskmanager {
namespace {

constexpr qulonglong MiB = 1024ULL * 1024ULL;
constexpr qulonglong GiB = 1024ULL * MiB;

QColor heatMapColorForCell(const QModelIndex &index)
{
    if (index.column() == ProcessTableModel::Cpu) {
        const double cpu = index.data(Qt::UserRole).toDouble();
        if (cpu >= 50.0) {
            return QColor(QStringLiteral("#FADBD8"));
        }
        if (cpu >= 15.0) {
            return QColor(QStringLiteral("#FCE8C8"));
        }
        if (cpu >= 3.0) {
            return QColor(QStringLiteral("#FFF6D6"));
        }
    } else if (index.column() == ProcessTableModel::Memory) {
        const qulonglong bytes = index.data(Qt::UserRole).toULongLong();
        if (bytes >= GiB) {
            return QColor(QStringLiteral("#FADBD8"));
        }
        if (bytes >= 256ULL * MiB) {
            return QColor(QStringLiteral("#FCE8C8"));
        }
        if (bytes >= 64ULL * MiB) {
            return QColor(QStringLiteral("#FFF6D6"));
        }
    }
    return {};
}

} // namespace

ProcessItemDelegate::ProcessItemDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
    , processIcon_(createFluentIcon(FluentIconKind::ProcessDefault, QColor(QStringLiteral("#4C566A")), 16))
{
}

void ProcessItemDelegate::paint(
    QPainter *painter,
    const QStyleOptionViewItem &option,
    const QModelIndex &index) const
{
    painter->save();

    const bool isSelected = option.state.testFlag(QStyle::State_Selected);
    const bool isHovered = option.state.testFlag(QStyle::State_MouseOver);
    const bool isActiveWindow = option.state.testFlag(QStyle::State_Active);

    QColor background = (index.row() % 2 == 1)
        ? QColor(QStringLiteral("#FAFBFD"))
        : QColor(QStringLiteral("#FFFFFF"));

    const QColor heatColor = heatMapColorForCell(index);
    if (heatColor.isValid()) {
        background = heatColor;
    }

    if (isHovered && !isSelected) {
        background = heatColor.isValid() ? heatColor.darker(103) : QColor(QStringLiteral("#F2F6FA"));
    }

    if (isSelected) {
        background = isActiveWindow
            ? QColor(QStringLiteral("#E5F1FB"))
            : QColor(QStringLiteral("#EDF3F8"));
    }

    painter->fillRect(option.rect, background);

    if (isSelected && index.column() == 0) {
        painter->fillRect(
            QRect(option.rect.left(), option.rect.top() + 5, 3, option.rect.height() - 10),
            QColor(QStringLiteral("#0067C0")));
    }

    // Subtle column and row hairline separators
    painter->setPen(QColor(QStringLiteral("#F0F0F0")));
    painter->drawLine(option.rect.bottomLeft(), option.rect.bottomRight());
    painter->setPen(QColor(QStringLiteral("#F3F3F3")));
    painter->drawLine(option.rect.topRight(), option.rect.bottomRight());

    QRect contentRect = option.rect.adjusted(10, 0, -10, 0);

    if (index.column() == ProcessTableModel::Name) {
        const int iconSize = 16;
        const int iconTop = contentRect.top() + (contentRect.height() - iconSize) / 2;
        processIcon_.paint(painter, QRect(contentRect.left(), iconTop, iconSize, iconSize));
        contentRect.setLeft(contentRect.left() + iconSize + 8);
    }

    QFont font = option.font;
    QColor textColor(QStringLiteral("#1A1A1A"));
    if (index.column() == ProcessTableModel::Name) {
        font.setWeight(QFont::Medium);
    } else if (index.column() == ProcessTableModel::User
        || index.column() == ProcessTableModel::State
        || index.column() == ProcessTableModel::Nice) {
        textColor = QColor(QStringLiteral("#525252"));
    }

    if (isSelected) {
        textColor = QColor(QStringLiteral("#111111"));
    }

    painter->setFont(font);
    painter->setPen(textColor);

    const Qt::Alignment alignment =
        static_cast<Qt::Alignment>(index.data(Qt::TextAlignmentRole).toInt()) | Qt::AlignVCenter;
    const QString text = index.data(Qt::DisplayRole).toString();
    const QFontMetrics metrics(font);
    const QString elided = metrics.elidedText(text, Qt::ElideRight, qMax(0, contentRect.width()));
    painter->drawText(contentRect, alignment, elided);

    painter->restore();
}

QSize ProcessItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);
    size.setHeight(34);
    return size;
}

} // namespace taskmanager
