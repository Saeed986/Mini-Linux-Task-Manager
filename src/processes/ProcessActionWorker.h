#pragma once
#include "domain/ProcessInfo.h"
#include "processes/ProcessController.h"
#include <QObject>
namespace taskmanager {
class ProcessActionWorker final : public QObject {
    Q_OBJECT
public slots:
    void terminate(ProcessInfo process);
    void forceKill(ProcessInfo process);
    void setNice(ProcessInfo process, int niceValue);
signals:
    void operationFinished(taskmanager::ProcessOperationResult result);
};
}
