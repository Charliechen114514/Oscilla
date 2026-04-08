#include "plot_widget.h"
#include "ui_plot_widget.h"
#include "discrete_curve.hpp"

#include <QtMath>

#define MARKER_SIZE 10

namespace {
oscilla::math::DiscreteCurve<qreal> peekline = {
    {-0.258, 0.0002765}, {-0.26, 0.0002818},  {-0.262, 0.0002911},
    {-0.264, 0.0003022}, {-0.266, 0.0003135},  {-0.269, 0.0003314},
    {-0.275, 0.0003889}, {-0.278, 0.0004309},  {-0.281, 0.0004807},
    {-0.285, 0.0005981}, {-0.284, 0.0008986},
};
} // namespace

namespace oscilla {

PlotWidget::PlotWidget(QWidget* parent) : QWidget(parent), ui(new Ui::PlotWidget) {
    ui->setupUi(this);

    QFont font;
    font.setFamily("Microsoft YaHei Light");

    cview = new QChartView(this);
    chart = new QChart();
    chart->setTitle("电压-时间曲线");
    chart->setTitleFont(font);
    chart->setTitleBrush(QColor("#263238"));
    chart->setBackgroundBrush(QBrush(QColor("#FAFAFA")));
    chart->setPlotAreaBackgroundBrush(QBrush(QColor("#FFFFFF")));
    chart->setPlotAreaBackgroundVisible(true);
    cview->setChart(chart);
    cview->setRenderHint(QPainter::Antialiasing);
    ui->verticalLayout->addWidget(cview);

    series = new QLineSeries;
    chart->legend()->hide();
    chart->addSeries(series);
    QPen seriesPen(QColor("#2196F3"));
    seriesPen.setWidth(2);
    series->setPen(seriesPen);

    // test data: sine wave
    for (qreal x = 0; x < 6.28318530718; x += 0.1)
        series->append(x, qSin(x));

    axisX = new QValueAxis;
    axisX->setRange(0, 6.28318530718);
    chart->addAxis(axisX, Qt::AlignBottom);
    axisX->setTitleText("时间(ms)");
    axisX->setTitleFont(font);
    axisX->setLinePenColor(QColor("#B0BEC5"));
    axisX->setGridLineColor(QColor("#ECEFF1"));
    axisX->setLabelsColor(QColor("#546E7A"));
    axisX->setTitleBrush(QColor("#37474F"));

    axisY = new QValueAxis;
    axisY->setRange(-1, 1);
    chart->addAxis(axisY, Qt::AlignLeft);
    axisY->setTitleText("电压(mV)");
    axisY->setTitleFont(font);
    axisY->setLinePenColor(QColor("#B0BEC5"));
    axisY->setGridLineColor(QColor("#ECEFF1"));
    axisY->setLabelsColor(QColor("#546E7A"));
    axisY->setTitleBrush(QColor("#37474F"));

    series->attachAxis(axisX);
    series->attachAxis(axisY);

    xMin = 0;
    xMax = 6.28318530718;
    yMin = -1;
    yMax = 1;

    maxPoint = nullptr;
}

PlotWidget::~PlotWidget() {
    delete ui;
    // cview is a child of this widget (Qt parent-child ownership)
    // chart is owned by cview (via setChart)
    // series, axisX, axisY, maxPoint are owned by chart (via addSeries/addAxis)
    // All are automatically deleted when this widget is destroyed
}

void PlotWidget::setTitle(const QString& title) {
    chart->setTitle(title);
}

void PlotWidget::setXLabel(const QString& label) {
    axisX->setTitleText(label);
}

void PlotWidget::setYLabel(const QString& label) {
    axisY->setTitleText(label);
}

void PlotWidget::setData(const QVector<QPointF>& data) {
    series->replace(data);
    updateAxis();
    updateMaxPoint();
}

void PlotWidget::setSeriesColor(const QColor& color) {
    QPen pen = series->pen();
    pen.setColor(color);
    series->setPen(pen);
}

void PlotWidget::setRange(qreal xMin, qreal xMax, qreal yMin, qreal yMax) {
    if (xMin > xMax || yMin > yMax)
        return;
    this->xMin = xMin;
    this->xMax = xMax;
    this->yMin = yMin;
    this->yMax = yMax;
    updateAxis();
}

void PlotWidget::showMaxPoint(bool show) {
    if (show) {
        if (maxPoint == nullptr) {
            maxPoint = new QScatterSeries;
            chart->addSeries(maxPoint);
            maxPoint->attachAxis(axisX);
            maxPoint->attachAxis(axisY);
            updateMaxPoint();
        }
    } else {
        if (maxPoint != nullptr) {
            chart->removeSeries(maxPoint);
            delete maxPoint;
            maxPoint = nullptr;
        }
    }
}

QPointF PlotWidget::getMaxPoint() const {
    if (maxPoint == nullptr)
        return {};
    return maxPoint->at(0);
}

void PlotWidget::save(const QString& path) {
    cview->grab().save(path);
}

void PlotWidget::updateAxis() {
    auto data = series->points();
    if (data.isEmpty())
        return;
    qreal xMin = data[0].x();
    qreal xMax = data[0].x();
    qreal yMin = data[0].y();
    qreal yMax = data[0].y();
    for (auto& p : data) {
        if (p.x() < xMin)
            xMin = p.x();
        else if (p.x() > xMax)
            xMax = p.x();
        if (p.y() < yMin)
            yMin = p.y();
        else if (p.y() > yMax)
            yMax = p.y();
    }
    if (xMin >= xMax || yMin >= yMax)
        return;
    xMin = qMax(xMin, this->xMin);
    xMax = qMin(xMax, this->xMax);
    yMin = qMax(yMin, this->yMin);
    yMax = qMin(yMax, this->yMax);
    qreal w = cview->width();
    qreal h = cview->height();
    if (w > 0 && h > 0) {
        qreal dx = MARKER_SIZE * (xMax - xMin) / w;
        qreal dy = MARKER_SIZE * (yMax - yMin) / h;
        xMin -= dx;
        xMax += dx;
        yMin -= dy;
        yMax += dy;
    }
    axisX->setRange(xMin, xMax);
    axisY->setRange(yMin, yMax);
}

void PlotWidget::updateMaxPoint() {
    if (maxPoint == nullptr)
        return;
    auto data = series->points();
    if (data.isEmpty())
        return;
    maxPoint->clear();

    math::DiscreteCurve<qreal>::curve_t data1;
    for (int i = 1; i < data.size(); ++i) {
        auto& p = data[i];
        auto& p_ = data[i - 1];
        if (p.x() > p_.x())
            data1.emplace_back(p.x(), p.y());
        else
            break;
    }
    if (data1.empty()) {
        maxPoint->append(QPointF(0, 0));
        maxPoint->setMarkerShape(QScatterSeries::MarkerShapeCircle);
        maxPoint->setMarkerSize(MARKER_SIZE);
        maxPoint->setColor(Qt::red);
        return;
    }
    auto line1 = math::DiscreteCurve<qreal>(data1);

    auto point_ptr = line1.cross(peekline);
    QPointF pm;
    if (!point_ptr) {
        pm = {0, 0};
    } else {
        auto [x, y] = *point_ptr;
        pm = {x, y};
    }
    maxPoint->append(pm);
    maxPoint->setMarkerShape(QScatterSeries::MarkerShapeCircle);
    maxPoint->setMarkerSize(MARKER_SIZE);
    maxPoint->setColor(Qt::red);
}

} // namespace oscilla
