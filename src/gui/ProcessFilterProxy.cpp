#include "gui/ProcessFilterProxy.h"

#include "gui/ProcessTableModel.h"

#include <QMetaType>
#include <QString>

namespace taskmanager {

ProcessFilterProxy::ProcessFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

bool ProcessFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (text_.isEmpty()) {
        return true;
    }

    const auto *model = sourceModel();
    if (model == nullptr) {
        return false;
    }

    const QString name = model->index(sourceRow, ProcessTableModel::Name, sourceParent).data().toString();
    const QString pid = model->index(sourceRow, ProcessTableModel::Pid, sourceParent).data().toString();
    return name.contains(text_, Qt::CaseInsensitive) || pid.contains(text_, Qt::CaseInsensitive);
}

bool ProcessFilterProxy::lessThan(const QModelIndex &sourceLeft, const QModelIndex &sourceRight) const
{
    const auto *model = sourceModel();
    if (model == nullptr) {
        return false;
    }

    const QVariant leftValue = model->data(sourceLeft, Qt::UserRole);
    const QVariant rightValue = model->data(sourceRight, Qt::UserRole);

    if (leftValue.isValid() && rightValue.isValid()) {
        const int typeId = leftValue.metaType().id();
        if (typeId == QMetaType::Double || typeId == QMetaType::Float) {
            return leftValue.toDouble() < rightValue.toDouble();
        }
        if (typeId == QMetaType::ULongLong || typeId == QMetaType::UInt) {
            return leftValue.toULongLong() < rightValue.toULongLong();
        }
        if (typeId == QMetaType::Int || typeId == QMetaType::LongLong) {
            return leftValue.toLongLong() < rightValue.toLongLong();
        }
    }

    const QString leftText = model->data(sourceLeft, Qt::DisplayRole).toString();
    const QString rightText = model->data(sourceRight, Qt::DisplayRole).toString();
    const int caseInsensitive = QString::compare(leftText, rightText, Qt::CaseInsensitive);
    if (caseInsensitive != 0) {
        return caseInsensitive < 0;
    }
    return QString::compare(leftText, rightText, Qt::CaseSensitive) < 0;
}

} // namespace taskmanager
