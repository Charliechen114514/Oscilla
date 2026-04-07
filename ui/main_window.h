#pragma once

#include <QElapsedTimer>
#include <QMainWindow>

#include "serial_manager.h"

namespace oscilla::math {
template <class T>
class DigitalFilter;
}

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

namespace oscilla {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    Ui::MainWindow* ui;

    SerialManager* serialManager_;

    /* data variables */
    QVector<QPointF> ui_voltage;
    QVector<QPointF> ui_current;
    QVector<QPointF> ui_raising;
    QVector<QPointF> ui_falling;
    QVector<QPointF> ui_resistance;

    QVector<QPointF> ui_raising_fit;
    QVector<QPointF> ui_falling_fit;

    QVector<std::pair<QPointF, qint16>> originRaiseData;
    QVector<qreal> filteredRaiseData;
    QVector<std::pair<QPointF, qint16>> originFallData;
    QVector<qreal> filteredFallData;

    QElapsedTimer elapsedTimer;
    qint64 elapsedTimerOffset;
    enum TimerStateTypeDef { TIMER_STOPPED, TIMER_RUNNING, TIMER_PAUSED } elapsedTimerState;

    math::DigitalFilter<qreal>* currentFilter;

    /* project variables */
    QString currentPath;

    void pushData(qreal volt, qreal current);
    void sampling(bool raise);
    void action_save();

private slots:
    void onDataReceived(double voltage, double current);
    void onExperimentPaused();
    void onExperimentEnded();
    void onPortsChanged(const QStringList& ports);
    void onPortError(const QString& errorString);

    void on_ctrlSerialButton_toggled(bool checked);
    void on_startButton_toggled(bool checked);
    void on_filterComboBox_currentIndexChanged(int index);
    void on_filterFreqLineEdit_textChanged(const QString& text);
};

} // namespace oscilla
