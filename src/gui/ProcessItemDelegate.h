#pragma once

#include <QIcon>
#include <QStyledItemDelegate>

namespace taskmanager {

class ProcessItemDelegate final : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit ProcessItemDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    QIcon processIcon_;
};

} // namespace taskmanager

