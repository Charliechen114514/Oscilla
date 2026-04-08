#ifndef QTEXE_USERS_QTUI_OVAMAINWINDOW_H_
#define QTEXE_USERS_QTUI_OVAMAINWINDOW_H_

#include <QElapsedTimer>
#include <QMainWindow>
#include <QSerialPort>
#include <QTimer>

#include "OFilter.hpp"

#define OVAMAINWINDOW_DBG 1
#if OVAMAINWINDOW_DBG
#include <QDebug>
#include <QtMath>
#endif

QT_BEGIN_NAMESPACE
namespace Ui {
class OVAMainWindow;
}
QT_END_NAMESPACE

class OVAMainWindow : public QMainWindow {
  Q_OBJECT

 public:
  explicit OVAMainWindow(QWidget *parent = nullptr);
  ~OVAMainWindow() override;

 private:
  Ui::OVAMainWindow *ui;

  QTimer serialTimer;
  QSerialPort serialPort;

  /* 数据变量 */
  QVector<QPointF> ui_voltage;   // 电压曲线
  QVector<QPointF> ui_current;   // 电流曲线
  QVector<QPointF> ui_raising;   // 升压伏安曲线
  QVector<QPointF> ui_falling;   // 降压伏安曲线
  QVector<QPointF> ui_resistance;// 伏安曲线

  QVector<QPointF> ui_raising_fit;// 升压伏安曲线(拟合)
  QVector<QPointF> ui_falling_fit;// 降压伏安曲线(拟合)

  QVector<std::pair<QPointF, qint16>> originRaiseData;// 原始升压数据
  QVector<qreal> filteredRaiseData;                   // 滤波后升压数据
  QVector<std::pair<QPointF, qint16>> originFallData; // 原始降压数据
  QVector<qreal> filteredFallData;                    // 滤波后降压数据

  QElapsedTimer elapsedTimer;
  qint64 elapsedTimerOffset;
  enum TimerStateTypeDef {
	TIMER_STOPPED,
	TIMER_RUNNING,
	TIMER_PAUSED
  } elapsedTimerState;

  ocean::ODigitalFilter<qreal> *currentFilter;

  /* 工程变量 */
  QString currentPath;

  void serialRecv();
  void pushData(qreal volt, qreal current);
  void sampling(bool raise);

  void regularExprMatching(const QString &expr);

  void action_save();

#if OVAMAINWINDOW_DBG
  char dbg_state;
  qreal dbg_volt;
  void debug();
#endif

 private slots:
  void on_ctrlSerialButton_toggled(bool checked);
  void on_startButton_toggled(bool checked);

  void on_filterComboBox_currentIndexChanged(int index);
  void on_filterFreqLineEdit_textChanged(const QString &text);
};

#endif//QTEXE_USERS_QTUI_OVAMAINWINDOW_H_
