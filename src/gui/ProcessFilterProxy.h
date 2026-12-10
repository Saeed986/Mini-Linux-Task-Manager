#pragma once

#include <QObject>
#include <QSortFilterProxyModel>
#include <QString>

namespace taskmanager {

class ProcessFilterProxy final : public QSortFilterProxyModel {
    Q_OBJECT

public:
    explicit ProcessFilterProxy(QObject *parent = nullptr);

    void setSearchText(const QString &searchText)
    {
        beginFilterChange();
        text_ = searchText;
        endFilterChange();
    }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &sourceLeft, const QModelIndex &sourceRight) const override;

private:
    QString text_;
};

} // namespace taskmanager
