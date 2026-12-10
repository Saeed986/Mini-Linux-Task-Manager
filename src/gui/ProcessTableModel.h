#pragma once

#include "domain/ProcessInfo.h"

#include <QAbstractTableModel>

#include <vector>

namespace taskmanager {

class ProcessTableModel final : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        Pid,
        Name,
        User,
        State,
        Cpu,
        Memory,
        Nice,
        Count
    };

    explicit ProcessTableModel(QObject *parent = nullptr)
        : QAbstractTableModel(parent)
    {
    }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        Q_UNUSED(parent);
        return static_cast<int>(rows_.size());
    }

    int columnCount(const QModelIndex &parent = QModelIndex()) const override
    {
        Q_UNUSED(parent);
        return Count;
    }

    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    void setProcesses(std::vector<ProcessInfo> processes);
    const ProcessInfo *processAt(int row) const;

private:
    std::vector<ProcessInfo> rows_;
};

} // namespace taskmanager
