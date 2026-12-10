#include "gui/PerformanceWidget.h"
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QLabel>
#include <QVBoxLayout>
#include <QLocale>
namespace taskmanager { namespace { constexpr int ChartHistorySamples = 60; QChartView* chart(QLineSeries*&series,QWidget*p){series=new QLineSeries;auto*c=new QChart;c->addSeries(series);c->legend()->hide();c->setTitle(QStringLiteral("Last 60 samples"));auto*x=new QValueAxis;x->setRange(0,ChartHistorySamples-1);x->setLabelsVisible(false);auto*y=new QValueAxis;y->setRange(0,100);y->setLabelFormat("%d%%");c->addAxis(x,Qt::AlignBottom);c->addAxis(y,Qt::AlignLeft);series->attachAxis(x);series->attachAxis(y);auto*v=new QChartView(c,p);v->setRenderHint(QPainter::Antialiasing);return v;} }
PerformanceWidget::PerformanceWidget(QWidget*p):QWidget(p){auto*l=new QVBoxLayout(this);cpu_=new QLabel("CPU --",this);ram_=new QLabel("Memory --",this);cpu_->setStyleSheet("font-size: 18px; font-weight: 600;");ram_->setStyleSheet("font-size: 14px;");l->addWidget(cpu_);l->addWidget(chart(cpuSeries_,this),1);l->addWidget(ram_);l->addWidget(chart(ramSeries_,this),1);}
void PerformanceWidget::append(QLineSeries*s,double v){auto points=s->points();points.append(QPointF(samples_,v));if(points.size()>MaxSamples)points.removeFirst();for(int i=0;i<points.size();++i)points[i].setX(i);s->replace(points);}
void PerformanceWidget::updateStats(const SystemStats&s){const auto loc=QLocale();cpu_->setText(QStringLiteral("CPU  %1%").arg(s.hasPreviousCpuSample?QString::number(s.overallCpuUsagePercent,'f',1):QStringLiteral("--")));ram_->setText(QStringLiteral("Memory  %1 / %2  (%3% available)").arg(loc.formattedDataSize(s.usedMemoryBytes),loc.formattedDataSize(s.totalMemoryBytes),QString::number(s.totalMemoryBytes?100.0*s.availableMemoryBytes/s.totalMemoryBytes:0.0,'f',1)));append(cpuSeries_,s.overallCpuUsagePercent);append(ramSeries_,s.memoryUtilizationPercent);++samples_;}
}
