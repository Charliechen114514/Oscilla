#ifndef OPLOTWIDGET_H_
#define OPLOTWIDGET_H_

#include <QWidget>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QScatterSeries>
#include <QtCharts/QValueAxis>

QT_BEGIN_NAMESPACE
namespace Ui {
class OPlotWidget;
}
QT_END_NAMESPACE

class OPlotWidget : public QWidget {
  Q_OBJECT

 public:
  explicit OPlotWidget(QWidget *parent = nullptr);
  ~OPlotWidget() override;

  void setTitle(const QString &title);
  void setXLabel(const QString &label);
  void setYLabel(const QString &label);

  void setData(const QVector<QPointF> &data);
  void setRange(qreal xMin, qreal xMax, qreal yMin, qreal yMax);
  void setSeriesColor(const QColor &color);

  void showMaxPoint(bool show);
  QPointF getMaxPoint() const;

  void save(const QString &path);

 private:
  Ui::OPlotWidget *ui;

  /* UI变量 */
  QChartView *cview;
  QChart *chart;
  QLineSeries *series;
  QValueAxis *axisX;
  QValueAxis *axisY;
  /* UIEX变量 */
  QScatterSeries *maxPoint;

  qreal xMin, xMax, yMin, yMax;

  void updateAxis();
  void updateMaxPoint();
};

#endif// OPLOTWIDGET_H_
