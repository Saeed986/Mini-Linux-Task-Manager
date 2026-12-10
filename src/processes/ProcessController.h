#pragma once
#include "domain/ProcessInfo.h"
#include <QMetaType>
#include <QString>
namespace taskmanager { struct ProcessOperationResult { bool success {false}; QString message; }; }
Q_DECLARE_METATYPE(taskmanager::ProcessOperationResult)
namespace taskmanager { class ProcessController final { public: [[nodiscard]] ProcessOperationResult terminate(const ProcessInfo &) const; [[nodiscard]] ProcessOperationResult forceKill(const ProcessInfo &) const; [[nodiscard]] ProcessOperationResult setNice(const ProcessInfo &, int) const; [[nodiscard]] ProcessOperationResult currentNice(const ProcessInfo &, int &) const; [[nodiscard]] ProcessOperationResult validateIdentity(const ProcessInfo &) const; }; }
