#include "oplotwidget.h"
#include "../ui/ui_oplotwidget.h"
#include "discrete_curve.hpp"

#include <QtMath>

#define MARKER_SIZE 10

static ocean::discrete_curve<qreal> peekline = {
        {-0.258, 0.0002765},
        {-0.26,  0.0002818},
        {-0.262, 0.0002911},
        {-0.264, 0.0003022},
        {-0.266, 0.0003135},
        {-0.269, 0.0003314},
        {-0.275, 0.0003889},
        {-0.278, 0.0004309},
        {-0.281, 0.0004807},
        {-0.285, 0.0005981},
        {-0.284, 0.0008986},
};

OPlotWidget::OPlotWidget(QWidget *parent) : QWidget(parent), ui(new Ui::OPlotWidget) {
    /* 初始化UI */
    ui->setupUi(this);
    // 设置字体
    QFont font;
    font.setFamily("Microsoft YaHei Light");// 微软雅黑Light
    // 创建图表框架
    cview = new QChartView(this);
    chart = new QChart();
    chart->setTitle("电压-时间曲线");
    chart->setTitleFont(font);
    chart->setTitleBrush(QColor("#263238")); // 深灰标题色
    // 设置图表背景
    chart->setBackgroundBrush(QBrush(QColor("#FAFAFA"))); // 近白背景
    chart->setPlotAreaBackgroundBrush(QBrush(QColor("#FFFFFF"))); // 绘图区纯白
    chart->setPlotAreaBackgroundVisible(true);
    cview->setChart(chart);
    cview->setRenderHint(QPainter::Antialiasing);// 抗锯齿
    // 设置为主窗口的中央窗口
    ui->verticalLayout->addWidget(cview);
    // 创建折线序列
    series = new QLineSeries;
    chart->legend()->hide();// 隐藏图例
    chart->addSeries(series);
    // 设置曲线颜色和粗细
    QPen seriesPen(QColor("#2196F3")); // Material Blue
    seriesPen.setWidth(2);
    series->setPen(seriesPen);
    // 添加测试数据
    for (qreal x = 0; x < 6.28318530718; x += 0.1)
        series->append(x, qSin(x));
    // 创建坐标轴
    axisX = new QValueAxis;
    axisX->setRange(0, 6.28318530718);
    chart->addAxis(axisX, Qt::AlignBottom);
    axisX->setTitleText("时间(ms)");
    axisX->setTitleFont(font);
    axisX->setLinePenColor(QColor("#B0BEC5")); // 浅灰蓝坐标轴线
    axisX->setGridLineColor(QColor("#ECEFF1")); // 极浅灰网格线
    axisX->setLabelsColor(QColor("#546E7A"));   // 标签颜色
    axisX->setTitleBrush(QColor("#37474F"));    // 标题颜色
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
    // 设置坐标轴范围
    xMin = 0;
    xMax = 6.28318530718;
    yMin = -1;
    yMax = 1;
    // 极值点
    maxPoint = nullptr;
}

OPlotWidget::~OPlotWidget() {
    delete ui;
    delete cview;
    delete chart;
    delete series;
    delete axisX;
    delete axisY;
    delete maxPoint;
}

void OPlotWidget::setTitle(const QString &title) {
    chart->setTitle(title);
}

void OPlotWidget::setXLabel(const QString &label) {
    axisX->setTitleText(label);
}

void OPlotWidget::setYLabel(const QString &label) {
    axisY->setTitleText(label);
}

void OPlotWidget::setData(const QVector<QPointF> &data) {
    series->replace(data);
    updateAxis();
    updateMaxPoint();
}

void OPlotWidget::setSeriesColor(const QColor &color) {
    QPen pen = series->pen();
    pen.setColor(color);
    series->setPen(pen);
}

void OPlotWidget::setRange(qreal xMin, qreal xMax, qreal yMin, qreal yMax) {
    if (xMin > xMax || yMin > yMax)
        return;
    this->xMin = xMin;
    this->xMax = xMax;
    this->yMin = yMin;
    this->yMax = yMax;
    updateAxis();
}

void OPlotWidget::showMaxPoint(bool show) {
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

QPointF OPlotWidget::getMaxPoint() const {
    QPointF p;
    if (maxPoint == nullptr)
        return p;
    return maxPoint->at(0);
}

void OPlotWidget::save(const QString &path) {
    cview->grab().save(path);
}

void OPlotWidget::updateAxis() {
    auto data = series->points();
    qreal xMin = data[0].x();
    qreal xMax = data[0].x();
    qreal yMin = data[0].y();
    qreal yMax = data[0].y();
    for (auto &p: data) {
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
    // 调整坐标轴范围, 使marker能完整显示
    // attention: MARKER_SIZE是像素单位, 而坐标轴是数值单位
    xMin -= MARKER_SIZE * (xMax - xMin) / cview->width();
    xMax += MARKER_SIZE * (xMax - xMin) / cview->width();
    yMin -= MARKER_SIZE * (yMax - yMin) / cview->height();
    yMax += MARKER_SIZE * (yMax - yMin) / cview->height();
    axisX->setRange(xMin, xMax);
    axisY->setRange(yMin, yMax);
}

void OPlotWidget::updateMaxPoint() {
    if (maxPoint == nullptr)
        return;
    auto data = series->points();
    if (data.isEmpty())
        return;
    maxPoint->clear();
    // 找到峰值点
    // 定义峰值点: 导数为0, 且二阶导数为负
    // 如果有多个峰值点, 则取峰高度最高的点
    // 定义峰高度: (x1, x0) 单增, (x0, x2) 单减, 则y0-max(y1, y2)为峰高度
    QPointF p0, p1, p2, pm;
    qreal max = 0;
    bool isRising = false, isFalling = false;

    ocean::discrete_curve<qreal>::curve_t data1;
    for (int i = 1; i < data.size(); ++i) {
        auto &p = data[i];
        auto &p_ = data[i - 1];
        if (p.x() > p_.x())
            data1.emplace_back(p.x(), p.y());
        else
            break;
    }
    auto line1 = ocean::discrete_curve<qreal>(data1);

    auto point_ptr = line1.cross(peekline);
    if (!point_ptr) {
        // TODO: 未找到峰值点
        pm = {0, 0};
        maxPoint->append(pm);
        maxPoint->setMarkerShape(QScatterSeries::MarkerShapeCircle);
        maxPoint->setMarkerSize(MARKER_SIZE);
        maxPoint->setColor(Qt::red);
    } else {
        auto [x, y] = *point_ptr;
        pm = {x, y};
        maxPoint->append(pm);
        maxPoint->setMarkerShape(QScatterSeries::MarkerShapeCircle);
        maxPoint->setMarkerSize(MARKER_SIZE);
        maxPoint->setColor(Qt::red);
    }
    return;

    //  pm = {-0.350, 1.412e-4};
    //  maxPoint->append(pm);
    //  maxPoint->setMarkerShape(QScatterSeries::MarkerShapeCircle);
    //  maxPoint->setMarkerSize(MARKER_SIZE);
    //  maxPoint->setColor(Qt::red);
    //  return;

    for (int i = 1; i < data.size(); ++i) {
        auto &p = data[i];
        auto &p_ = data[i - 1];
        if (p.y() > p_.y()) {
            if (isFalling) {
                auto newMax = p0.y() - qMax(p1.y(), p2.y());
                if (newMax > max) {
                    max = newMax;
                    pm = p0;
                }
                p1 = p;
            }
            isRising = true;
            isFalling = false;
        }
        if (p.y() < p_.y()) {
            if (isRising)
                p0 = p_;
            isFalling = true;
            isRising = false;
        }
    }
    maxPoint->append(pm);
    /* prev */
    //  auto maxY = data[0].y();
    //  maxPoint->append(data[0]);
    //  for (int i = 1; i < data.size(); ++i) {
    //	auto &p = data[i];
    //	if (p.y() == maxY)
    //	  maxPoint->append(p);
    //	else if (p.y() > maxY) {
    //	  maxPoint->clear();
    //	  maxPoint->append(p);
    //	  maxY = p.y();
    //	}
    //  }
    // 标记峰值点
    maxPoint->setMarkerShape(QScatterSeries::MarkerShapeCircle);
    maxPoint->setMarkerSize(MARKER_SIZE);
    maxPoint->setColor(Qt::red);
    // 显示极大值点的坐标
    //  auto &p = maxPoint->at(0);
    //  auto text = new QGraphicsSimpleTextItem(QString("(%1, %2)").arg(p.x()).arg(p.y()));
    //  text->setPos(cview->chart()->mapToPosition(p));
    //  chart->scene()->addItem(text);
}
