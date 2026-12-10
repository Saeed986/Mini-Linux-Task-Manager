#pragma once
#include "domain/SystemStats.h"
#include <QWidget>
class QLabel;
QT_BEGIN_NAMESPACE class QLineSeries; QT_END_NAMESPACE
namespace taskmanager {
class PerformanceWidget final : public QWidget {
    Q_OBJECT
public:
    explicit PerformanceWidget(QWidget *parent = nullptr);
    void updateStats(const SystemStats &stats);
private:
    void append(QLineSeries *series, double value);
    QLabel *cpu_ {nullptr};
    QLabel *ram_ {nullptr};
    QLineSeries *cpuSeries_ {nullptr};
    QLineSeries *ramSeries_ {nullptr};
    int samples_ {0};
    static constexpr int MaxSamples = 60;
};
}
