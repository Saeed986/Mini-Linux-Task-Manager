#include "gui/ProcessTableModel.h"

#include <QLocale>
#include <QString>

#include <utility>

namespace taskmanager {

QVariant ProcessTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(rows_.size())) {
        return {};
    }

    const auto &process = rows_[index.row()];
    if (role == Qt::TextAlignmentRole) {
        if (index.column() == Pid || index.column() == Cpu || index.column() == Memory
            || index.column() == Nice) {
            return int(Qt::AlignRight | Qt::AlignVCenter);
        }
        if (index.column() == State) {
            return int(Qt::AlignCenter);
        }
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    }

    if (role == Qt::ToolTipRole && index.column() == State) {
        switch (process.state) {
        case 'R':
            return QStringLiteral("R — Running");
        case 'S':
            return QStringLiteral("S — Sleeping (interruptible)");
        case 'D':
            return QStringLiteral("D — Waiting (uninterruptible disk sleep)");
        case 'I':
            return QStringLiteral("I — Idle kernel thread");
        case 'Z':
            return QStringLiteral("Z — Zombie");
        case 'T':
        case 't':
            return QStringLiteral("T — Stopped");
        default:
            return QString(QChar::fromLatin1(process.state));
        }
    }

    if (role != Qt::DisplayRole && role != Qt::UserRole) {
        return {};
    }

    if (role == Qt::UserRole) {
        switch (index.column()) {
        case Pid:
            return process.processId;
        case Cpu:
            return process.cpuUsagePercent;
        case Memory:
            return qulonglong(process.residentMemoryBytes);
        case Nice:
            return process.niceValue;
        default:
            return {};
        }
    }

    switch (index.column()) {
    case Pid:
        return process.processId;
    case Name:
        return QString::fromStdString(process.name);
    case User:
        return QString::fromStdString(process.user);
    case State:
        return QString(QChar::fromLatin1(process.state));
    case Cpu:
        return QString::number(process.cpuUsagePercent, 'f', 1) + QStringLiteral(" %");
    case Memory:
        return QLocale().formattedDataSize(static_cast<qint64>(process.residentMemoryBytes));
    case Nice:
        return process.niceValue;
    default:
        return {};
    }
}

QVariant ProcessTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }

    static const char *const headers[] = {
        "PID", "Process Name", "User", "State", "CPU %", "Memory", "Nice"
    };
    if (section < 0 || section >= Count) {
        return {};
    }
    return headers[section];
}

void ProcessTableModel::setProcesses(std::vector<ProcessInfo> processes)
{
    beginResetModel();
    rows_ = std::move(processes);
    endResetModel();
}

const ProcessInfo *ProcessTableModel::processAt(int row) const
{
    return row >= 0 && row < static_cast<int>(rows_.size()) ? &rows_[row] : nullptr;
}

} // namespace taskmanager
