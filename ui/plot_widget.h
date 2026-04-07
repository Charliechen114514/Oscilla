#pragma once

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QScatterSeries>
#include <QtCharts/QValueAxis>
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class PlotWidget;
}
QT_END_NAMESPACE

namespace oscilla {

class PlotWidget : public QWidget {
    Q_OBJECT

public:
    explicit PlotWidget(QWidget* parent = nullptr);
    ~PlotWidget() override;

    void setTitle(const QString& title);
    void setXLabel(const QString& label);
    void setYLabel(const QString& label);

    void setData(const QVector<QPointF>& data);
    void setRange(qreal xMin, qreal xMax, qreal yMin, qreal yMax);
    void setSeriesColor(const QColor& color);

    void showMaxPoint(bool show);
    QPointF getMaxPoint() const;

    void save(const QString& path);

private:
    Ui::PlotWidget* ui;

    QChartView* cview;
    QChart* chart;
    QLineSeries* series;
    QValueAxis* axisX;
    QValueAxis* axisY;
    QScatterSeries* maxPoint;

    qreal xMin, xMax, yMin, yMax;

    void updateAxis();
    void updateMaxPoint();
};

} // namespace oscilla

using PlotWidget = oscilla::PlotWidget;
