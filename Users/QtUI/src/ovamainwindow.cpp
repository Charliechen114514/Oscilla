#include "ovamainwindow.h"
#include "../ui/ui_ovamainwindow.h"

#include "OFit.hpp"

#include <QDateTime>
#include <QFileDialog>
#include <QSerialPortInfo>
#include <QTextStream>

#define SERIALPORTS_FLASH_TIME 500

#define FILTER_MAX_LEN 1024
#define DATA_MAX_LEN 1024

/* TODO 上位机接收指令表
 * @vc:电压,电流# --> 下位机发送电压和电流
 * @pause# --> 下位机暂停实验
 * @end# --> 下位机实验结束
 * 注意:
 * 1. 指令格式: @指令名:参数1,参数2,参数3...#
 * 2. 下位机发送第一条@vc指令后, 上位机自动开始实验
 * 3. 下位机发送@pause指令后, 上位机暂停实验, 下位机再次发送@vc指令后, 上位机继续实验
 * 4. 下位机发送@end指令后, 上位机结束实验
 * 总结:
 * 下位机行为: @vc --> @vc --> @vc --> [@pause] --> @vc --> @vc --> @end
 * 上位机行为: 开始实验 --> 实验中 --> 实验中 --> [暂停实验] --> 实验中 --> 实验中 --> 结束实验
 */

/* TODO 上位机发送指令表
 * @ie:初始电势# --> 设置初始电势
 * @he:第一峰电势# --> 设置第一峰电势
 * @le:第二峰电势# --> 设置第二峰电势
 * @fe:终止电势# --> 设置终止电势
 * @sr:扫描速率# --> 设置扫描速率
 * @ss:扫描圈数# --> 设置扫描圈数
 * @qt:静止时间# --> 设置静止时间
 * @ready# --> 上位机准备就绪
 * 注意:
 * 1. 上位机连续发送指令, 在串口通讯中, 3个数据位以内间隔的指令, 会被认为是连续的串口消息
 * (也就是说, 下位机一次可能收到多条指令)
 * 2. 上位机一次性发送字节<100, 建议下位机使用队列缓存指令, 防止指令丢失
 * 3. 下位机接收到@ready指令后, 可以开始实验(发送@vc指令)
 */

OVAMainWindow::OVAMainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::OVAMainWindow) {
  /* 初始化UI */
  ui->setupUi(this);
  ui->voltWidget->setTitle("电压曲线图");
  ui->voltWidget->setXLabel("时间(s)");
  ui->voltWidget->setYLabel("电压(mV)");
  ui->voltWidget->setRange(0, 43200, -12, 12);// 12h +-12V
  ui->voltWidget->setSeriesColor(QColor("#2196F3")); // 蓝色
  ui->currentWidget->setTitle("电流曲线图");
  ui->currentWidget->setXLabel("时间(s)");
  ui->currentWidget->setYLabel("电流(mA)");
  ui->currentWidget->setRange(0, 43200, -1000, 1000);// 12h +-1mA
  ui->currentWidget->setSeriesColor(QColor("#FF7043")); // 橙红色
  ui->resWidget->setTitle("伏安曲线图");
  ui->resWidget->setXLabel("电压(mV)");
  ui->resWidget->setYLabel("电流(mA)");
  ui->resWidget->setRange(-12, 12, -1000, 1000);// +-12V +-1mA
  ui->resWidget->setSeriesColor(QColor("#66BB6A")); // 绿色
  ui->resWidget->showMaxPoint(true);
  // 初始化串口复选框
  ui->baudComboBox->setCurrentText("115200");
  ui->dataBitComboBox->setCurrentText("8");
  ui->stopBitComboBox->setCurrentText("1");
  ui->checkBitComboBox->setCurrentText("无");
  // 初始化滤波参数控件
  ui->filterFreqLineEdit->setValidator(new QDoubleValidator(0, 1, 1, this));
  ui->filterFreqSplitter->hide();
  // 初始化实验参数控件
  ui->initLevelEdit->setValidator(new QDoubleValidator(this));
  ui->firstPeekEdit->setValidator(new QDoubleValidator(this));
  ui->secondPeekEdit->setValidator(new QDoubleValidator(this));
  ui->stopLevelEdit->setValidator(new QDoubleValidator(this));
  ui->scanSpeedEdit->setValidator(new QDoubleValidator(this));
  ui->scanTimesEdit->setValidator(new QIntValidator(this));
  ui->spaceTimeEdit->setValidator(new QIntValidator(this));

  /* 初始化菜单栏 */
  ui->saveAction->setShortcut(QKeySequence::Save);
  connect(ui->saveAction, &QAction::triggered, this, &OVAMainWindow::action_save);

  // 初始化串口定时器
  connect(&serialTimer, &QTimer::timeout, this, [&]() {
	// save the current selected serial port
	QString currentPortName = ui->serialPortComboBox->currentText();
	// Clear the existing items in the comboBox
	ui->serialPortComboBox->clear();
	// Enumerate available serial ports and add them to the comboBox
	foreach (const QSerialPortInfo &info,
			 QSerialPortInfo::availablePorts()) ui->serialPortComboBox->addItem(info.portName());
	if (!currentPortName.isEmpty() && ui->serialPortComboBox->findText(currentPortName) != -1)
	  ui->serialPortComboBox->setCurrentText(currentPortName);
  });
  serialTimer.start(SERIALPORTS_FLASH_TIME);

  // 串口断开连接
  connect(&serialPort, &QSerialPort::errorOccurred, this, [&](QSerialPort::SerialPortError error) {
	if (error == QSerialPort::PermissionError)
	  ui->ctrlSerialButton->click();
  });

  // 初始化实验定时器
  elapsedTimerOffset = 0;
  elapsedTimerState = TIMER_STOPPED;

  // 初始化滤波器
  currentFilter = new ocean::ONoneFilter<qreal>();

#if OVAMAINWINDOW_DBG
  // 模拟循环伏安法
  static auto debugTimer = new QTimer(this);
  connect(debugTimer, &QTimer::timeout, this, [&]() {
	if (!ui->startButton->isChecked())
	  return;
	switch (dbg_state) {
	  case -1:
		dbg_state = 0;
		dbg_volt = ui->initLevelEdit->text().toDouble();
		break;
	  default:
		debug();
		break;
	}
  });
  debugTimer->start(20);
#endif
}

OVAMainWindow::~OVAMainWindow() {
  delete ui;
  delete currentFilter;
}

void OVAMainWindow::serialRecv() {
  auto data = serialPort.readAll();
  QString expr = QString::fromLocal8Bit(data);

  // Debug
  static char state = 0;
  static QString buf;
  switch (state) {
	case 0:// 等待@
	  if (expr.contains('@')) {
		buf = '@' + expr.split('@').last();
		state = 1;
	  }
	  break;
	case 1:// 等待#
	  buf += expr;
	  if (expr.contains('@')) {
		buf.back() = '#';
		regularExprMatching(buf);
		buf.clear();
		buf += '@';
		//		state = 0;
	  }
	  break;
	default:
	  break;
  }

  // 正则表达式匹配
  // regularExprMatching(expr);
}

void OVAMainWindow::pushData(qreal volt, qreal current) {
  if (!ui->startButton->isChecked())// 如果实验未开始
	return;                         // 则不处理数据

  // Debug: 拒绝重复数据
  static qreal prevDebug = 0;
  if (volt == prevDebug)
	return;
  prevDebug = volt;

  // 实验开始后的时间(s)
  qreal t = elapsedTimerOffset + elapsedTimer.elapsed() / 1000.0;

  static bool ftorFlag = false;// 标志位: 当电压值第一次从下降到上升时置位

  if (ui_voltage.isEmpty()) {    // 如果是第一条数据
	currentFilter->fill(current);// 则填充滤波器
	ftorFlag = false;            // 清除标志位
  }

  // 当电压值的变化方向改变时, 重置滤波器
  qreal prevVolt, prevPrevVolt;
  if (!ui_voltage.isEmpty()) {
	prevVolt = ui_voltage[ui_voltage.size() - 1].y();
	if (ui_voltage.size() >= 2) {
	  prevPrevVolt = ui_voltage[ui_voltage.size() - 2].y();
	  if ((prevPrevVolt <= prevVolt) != (prevVolt <= volt)) {
		currentFilter->fill(current);
		if (volt >= prevVolt)// 如果电压值从下降到上升
		  ftorFlag = true;   // 则置位标志位
	  }
	}
  }

  // 数据滤波
  currentFilter->push(current);
  current = currentFilter->get();

  // 更新UI数据变量
  if (ui_voltage.size() >= DATA_MAX_LEN) {
	ui_voltage.removeFirst();
	ui_current.removeFirst();
  }
  ui_voltage.append(QPointF(t, volt));
  ui_current.append(QPointF(t, current));

  if (ui_voltage.size() < 2)
	return;

  if (volt > prevVolt) {
	// 插入到原始升压数据, 注意: 原始数据按电压升序排序
	// 二分查找插入位置
	auto it = std::lower_bound(originRaiseData.begin(), originRaiseData.end(), QPointF(volt, 0),
							   [](const std::pair<QPointF, qint16> &p1, const QPointF &p2) {
								 return p1.first.x() < p2.x();
							   });
	// 如果找到了相同的电压值
	if (it != originRaiseData.end() && it->first.x() == volt) {
	  auto oldCurrent = it->first.y();
	  auto &cnt = it->second;
	  // 计算新的电流值
	  auto newCurrent = (oldCurrent * cnt + current) / (cnt + 1);
	  ++cnt;
	  it->first.setY(newCurrent);
	}
	// 如果没有找到相同的电压值
	else {
	  // TODO 检查左右两边的电压值, 如果相差太大, 则不插入
	  originRaiseData.insert(it, std::make_pair(QPointF(volt, current), 1));
	}

	if (originRaiseData.size() < 2)
	  return;

	sampling(true);// 对升压数据进行采样

	auto N = DATA_MAX_LEN;
	qreal minVoltage = originRaiseData[0].first.x();
	qreal maxVoltage = originRaiseData[originRaiseData.size() - 1].first.x();
	qreal step = (maxVoltage - minVoltage) / (N - 1);
	qreal currentVoltage = minVoltage;
	// Iterate through the uniformly sampled data and construct QPointF objects
	ui_raising.clear();
	ui_raising.reserve(N);
	for (int i = 0; i < N; ++i) {
	  QPointF point(currentVoltage, filteredRaiseData[i]);// Create a QPointF with voltage and current
	  ui_raising.push_back(point);                        // Store the QPointF in the result vector
	  currentVoltage += step;                             // Move to the next voltage point
	}
  } else {
	// 插入到原始降压数据, 注意: 原始数据按电压降序排序
	// 二分查找插入位置
	auto it = std::lower_bound(originFallData.begin(), originFallData.end(), QPointF(volt, 0),
							   [](const std::pair<QPointF, qint16> &p1, const QPointF &p2) {
								 return p1.first.x() > p2.x();
							   });
	// 如果找到了相同的电压值
	if (it != originFallData.end() && it->first.x() == volt) {
	  auto oldCurrent = it->first.y();
	  auto &cnt = it->second;
	  // 计算新的电流值
	  auto newCurrent = (oldCurrent * cnt + current) / (cnt + 1);
	  ++cnt;
	  it->first.setY(newCurrent);
	}
	// 如果没有找到相同的电压值
	else {
	  // TODO 检查左右两边的电压值, 如果相差太大, 则不插入
	  originFallData.insert(it, std::make_pair(QPointF(volt, current), 1));
	}

	if (originFallData.size() < 2)
	  return;

	sampling(false);

	auto N = DATA_MAX_LEN;
	qreal minVoltage = originFallData[originFallData.size() - 1].first.x();
	qreal maxVoltage = originFallData[0].first.x();
	qreal step = (maxVoltage - minVoltage) / (N - 1);
	qreal currentVoltage = maxVoltage;
	// Iterate through the uniformly sampled data and construct QPointF objects
	ui_falling.clear();
	ui_falling.reserve(N);
	for (int i = 0; i < N; ++i) {
	  QPointF point(currentVoltage, filteredFallData[i]);// Create a QPointF with voltage and current
	  ui_falling.push_back(point);                       // Store the QPointF in the result vector
	  currentVoltage -= step;                            // Move to the next voltage point
	}
  }

  ui->voltWidget->setData(ui_voltage);
  ui->currentWidget->setData(ui_current);
  // ui_raising, ui_falling
  ui_resistance.clear();
  ui_resistance.reserve(ui_raising.size() + ui_falling.size());
  if (ui->filterComboBox->currentIndex() < 4) {// 如果不拟合
	// 注: 这段代码是为了解决曲线不闭合问题
	if (ftorFlag)
	  ui_falling.push_back(ui_raising.front());

	ui_resistance.append(ui_raising);
	ui_resistance.append(ui_falling);
  } else {// 如果拟合
	constexpr int order = 19;
	if (ui_raising_fit.size() < order + 1)
	  ui_raising_fit = ui_raising;
	else {
	  ui_raising_fit.clear();
	  ui_raising_fit.reserve(ui_raising.size());
	  ocean::matrix<qreal> x(ui_raising.size(), 1);
	  ocean::matrix<qreal> y(ui_raising.size(), 1);
	  for (int i = 0; i < ui_raising.size(); ++i) {
		x[i] = ui_raising[i].x();
		y[i] = ui_raising[i].y();
	  }
	  // 约束: 伏安曲线的拟合曲线必须经过原始数据的首尾两点
	  ocean::matrix<qreal> xf(2, 1);
	  ocean::matrix<qreal> yf(2, 1);
	  xf[0] = x[0];
	  yf[0] = y[0];
	  xf[1] = x[ui_raising.size() - 1];
	  yf[1] = y[ui_raising.size() - 1];

	  ocean::matrix<qreal> p;
	  p = ocean::polyfit(x, y, order, xf, yf);
	  y = ocean::polyval(p, x);
	  for (int i = 0; i < ui_raising.size(); ++i)
		ui_raising_fit.push_back(QPointF(x[i], y[i]));
	}
	if (ui_falling_fit.size() < order + 1)
	  ui_falling_fit = ui_falling;
	else {
	  ui_falling_fit.clear();
	  ui_falling_fit.reserve(ui_falling.size());
	  ocean::matrix<qreal> x(ui_falling.size(), 1);
	  ocean::matrix<qreal> y(ui_falling.size(), 1);
	  for (int i = 0; i < ui_falling.size(); ++i) {
		x[i] = ui_falling[i].x();
		y[i] = ui_falling[i].y();
	  }
	  ocean::matrix<qreal> p;
	  p = ocean::polyfit(x, y, order);
	  y = ocean::polyval(p, x);
	  for (int i = 0; i < ui_falling.size(); ++i)
		ui_falling_fit.push_back(QPointF(x[i], y[i]));
	}

	//        int i = 0;
	//        while (!ui_raising_fit.isEmpty() && i < ui_falling_fit.size()) {
	//            auto &pr = ui_raising_fit.back();
	//            auto &pf = ui_falling_fit[i];
	//            if (pr.y() >= pf.y())
	//                break;
	//            ui_raising_fit.pop_back();
	//            ++i;
	//        }
	//        ui_falling_fit.erase(ui_falling_fit.begin(), ui_falling_fit.begin() + i);
	//
	//        i = 0;
	//        while (!ui_falling_fit.isEmpty() && i < ui_raising_fit.size()) {
	//            auto &pf = ui_falling_fit.back();
	//            auto &pr = ui_raising_fit[i];
	//            if (pr.y() >= pf.y())
	//                break;
	//            ui_falling_fit.pop_back();
	//            ++i;
	//        }
	//        ui_raising_fit.erase(ui_raising_fit.begin(), ui_raising_fit.begin() + i);

	ui_resistance.append(ui_raising_fit);
	ui_resistance.append(ui_falling_fit);
  }
  ui->resWidget->setData(ui_resistance);

  auto p = ui->resWidget->getMaxPoint();
  ui->VpeekLineEdit->setText(QString::number(p.x(), 'f') + " V");
  ui->IpeekLineEdit->setText(QString::number(p.y(), 'e', 2) + " A");
  // 0-100uM
  // y=9.156e-7x-2.114e-4,r=0.998
  // 100-700uM
  // y=5.214e-7x-1.636e-4,r=0.998
  auto report = [](double c) {
	double uM = (c - 2.7260333e-4) / 4.0833333e-6;
	if (1.0 <= uM && uM <= 10.0)
	  return uM;
	uM = (c - 2.9461888e-4) / 1.8872222e-6;
	if (10.0 < uM && uM <= 100.0)
	  return uM;
	return (c - 3.8318461e-4) / 1.0348e-6;
  };
  auto concentration = report(p.y());
  if (concentration < 0)
	concentration = 0;
  ui->ConcentrationEdit->setText(QString::number(concentration, 'f', 2) + " uM");

  // 添加功能: 浓度预警
  // 获取setCutOffEidt的值: xxx uM
  qreal cutOff = ui->setCutOffEidt->text().remove("uM").toDouble();
  qreal percent = concentration / cutOff * 100;
  if (percent > 100)
	percent = 100;
  ui->ConcentrationProgressBar->setValue(percent);
  // 60%以下: 绿色; 60%-90%: 黄色; 90%以上: 红色
  if (percent < 60)
	ui->ConcentrationProgressBar->setStyleSheet("QProgressBar::chunk {background-color: #00FF00;}");
  else if (percent < 90)
	ui->ConcentrationProgressBar->setStyleSheet("QProgressBar::chunk {background-color: #FFFF00;}");
  else
	ui->ConcentrationProgressBar->setStyleSheet("QProgressBar::chunk {background-color: #FF0000;}");
}

void OVAMainWindow::sampling(bool raise) {
  auto linearInterpolation =
	  [](qreal x, qreal x0, qreal x1, qreal y0, qreal y1) {
		return y0 + ((x - x0) / (x1 - x0)) * (y1 - y0);
	  };

  auto N = DATA_MAX_LEN;

  if (raise) {
	filteredRaiseData.clear();
	filteredRaiseData.reserve(N);

	if (originRaiseData.isEmpty())
	  return;

	qreal minVoltage = originRaiseData[0].first.x();
	qreal maxVoltage = originRaiseData[originRaiseData.size() - 1].first.x();
	qreal step = (maxVoltage - minVoltage) / (N - 1);

	int dataIndex = 0;
	qreal targetVoltage = minVoltage;

	// Iterate through the uniformly sampled voltage points
	for (int i = 0; i < N; ++i) {
	  qreal sumCurrent = 0.0;
	  int count = 0;

	  // Find the data points in the current interval
	  while (dataIndex < originRaiseData.size() && originRaiseData[dataIndex].first.x() <= targetVoltage) {
		if (originRaiseData[dataIndex].first.x() >= targetVoltage - step
			&& originRaiseData[dataIndex].first.x() <= targetVoltage) {
		  sumCurrent += originRaiseData[dataIndex].first.y();
		  ++count;
		}
		++dataIndex;
	  }

	  if (count > 0) {
		qreal avgCurrent = sumCurrent / count;
		filteredRaiseData.push_back(avgCurrent);
	  } else {
		qreal voltage1, voltage2, current1, current2;

		if (dataIndex >= originRaiseData.size()) {
		  voltage1 = originRaiseData[originRaiseData.size() - 2].first.x();
		  voltage2 = originRaiseData[originRaiseData.size() - 1].first.x();
		  current1 = originRaiseData[originRaiseData.size() - 2].first.y();
		  current2 = originRaiseData[originRaiseData.size() - 1].first.y();
		} else {
		  voltage1 = originRaiseData[dataIndex - 1].first.x();
		  voltage2 = originRaiseData[dataIndex].first.x();
		  current1 = originRaiseData[dataIndex - 1].first.y();
		  current2 = originRaiseData[dataIndex].first.y();
		}

		qreal interpolatedCurrent = linearInterpolation(targetVoltage, voltage1, voltage2, current1, current2);
		filteredRaiseData.push_back(interpolatedCurrent);
	  }

	  targetVoltage += step;
	}
  } else {
	filteredFallData.clear();
	filteredFallData.reserve(N);

	if (originFallData.isEmpty())
	  return;

	qreal minVoltage = originFallData[originFallData.size() - 1].first.x();
	qreal maxVoltage = originFallData[0].first.x();
	qreal step = (maxVoltage - minVoltage) / (N - 1);

	int dataIndex = 0;
	qreal targetVoltage = maxVoltage;

	// Iterate through the uniformly sampled voltage points
	for (int i = 0; i < N; ++i) {
	  qreal sumCurrent = 0.0;
	  int count = 0;

	  // Find the data points in the current interval
	  while (dataIndex < originFallData.size() && originFallData[dataIndex].first.x() >= targetVoltage) {
		if (originFallData[dataIndex].first.x() <= targetVoltage + step
			&& originFallData[dataIndex].first.x() >= targetVoltage) {
		  sumCurrent += originFallData[dataIndex].first.y();
		  ++count;
		}
		++dataIndex;
	  }

	  if (count > 0) {
		qreal avgCurrent = sumCurrent / count;
		filteredFallData.push_back(avgCurrent);
	  } else {
		qreal voltage1, voltage2, current1, current2;

		if (dataIndex >= originFallData.size()) {
		  voltage1 = originFallData[originFallData.size() - 2].first.x();
		  voltage2 = originFallData[originFallData.size() - 1].first.x();
		  current1 = originFallData[originFallData.size() - 2].first.y();
		  current2 = originFallData[originFallData.size() - 1].first.y();
		} else {
		  voltage1 = originFallData[dataIndex - 1].first.x();
		  voltage2 = originFallData[dataIndex].first.x();
		  current1 = originFallData[dataIndex - 1].first.y();
		  current2 = originFallData[dataIndex].first.y();
		}

		qreal interpolatedCurrent = linearInterpolation(targetVoltage, voltage1, voltage2, current1, current2);
		filteredFallData.push_back(interpolatedCurrent);
	  }

	  targetVoltage -= step;
	}
  }
}

void OVAMainWindow::regularExprMatching(const QString &expr) {
  // if expr begin wite '@' and end with '#'
  if (!(expr.startsWith('@') && expr.endsWith('#')))
	return;
  // format of expr: "@item:param#"
  QString item = expr.split(':').first().remove(0, 1);
  // attentin: only remove the final '#'
  // "@item:param#" --> "param#" --> "param"
  QString param = expr.split(':').last();
  param.remove(param.size() - 1, 1);

  if (item == "vc") {// @vc:电压,电流#
	// 启动定时器
	if (elapsedTimerState == TIMER_STOPPED) {
	  elapsedTimer.start();
	  elapsedTimerOffset = 0;
	  elapsedTimerState = TIMER_RUNNING;
	} else if (elapsedTimerState == TIMER_PAUSED) {
	  elapsedTimer.restart();
	  elapsedTimerState = TIMER_RUNNING;
	}

	QStringList list = param.split(',');
	if (list.size() != 2)
	  return;
	qreal volt = list.first().toDouble();
	qreal current = list.last().toDouble();
	pushData(volt, current);
  } else if (item == "pause") {// @pause#
	elapsedTimerOffset += elapsedTimer.elapsed();
	elapsedTimerState = TIMER_PAUSED;
  } else if (item == "end") {// @end#
	elapsedTimerState = TIMER_STOPPED;
  }
#if OVAMAINWINDOW_DBG
  else {
	qDebug() << "[regularExprMatching]";
	qDebug() << "unknown cmd: " << item;
  }
#endif
}

void OVAMainWindow::action_save() {
  if (currentPath.isEmpty())
	currentPath = QFileDialog::getExistingDirectory(this, "保存", "", QFileDialog::ShowDirsOnly);
  if (currentPath.isEmpty())
	return;

  // 导出曲线图
  ui->voltWidget->save(currentPath + "/voltage.png");
  ui->currentWidget->save(currentPath + "/current.png");
  ui->resWidget->save(currentPath + "/voltammetry.png");
  // 导出数据
  QFile file(currentPath + "/data.csv");
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
	return;
  QTextStream out(&file);
  for (int i = 0; i < ui_voltage.size(); ++i)
	out << ui_voltage[i].y() << "," << ui_current[i].y() << ',' << ui_voltage[i].y() / ui_current[i].y() << Qt::endl;
}

#if OVAMAINWINDOW_DBG

void OVAMainWindow::debug() {
  static QString path = "data.csv";
  static QFile file(path);
  if (!file.isOpen() && !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
	qDebug() << "open file failed";
	return;
  }
  if (file.atEnd())
	file.seek(0);
  qreal voltage, current;
  // voltage1, current1
  // voltage2, current2
  // ...
  auto line = file.readLine();
  if (line.isEmpty())
	return;
  auto list = line.split(',');
  voltage = list[0].toDouble();
  current = list[1].toDouble();

  regularExprMatching("@vc:" + QString::number(voltage) + "," + QString::number(current) + "#");
}

#endif

void OVAMainWindow::on_ctrlSerialButton_toggled(bool checked) {
  if (checked) {
	serialTimer.stop();
	// 设置端口号
	QString selectedPortName = ui->serialPortComboBox->currentText();
	serialPort.setPortName(selectedPortName);
	// 设置波特率
	int baudRate = ui->baudComboBox->currentText().toInt();
	serialPort.setBaudRate(baudRate);
	// 设置数据位
	QSerialPort::DataBits dataBits = static_cast<QSerialPort::DataBits>(
		ui->dataBitComboBox->currentText().toInt());
	serialPort.setDataBits(dataBits);
	// 设置停止位
	QSerialPort::StopBits stopBits = static_cast<QSerialPort::StopBits>(
		ui->stopBitComboBox->currentText().toInt());
	serialPort.setStopBits(stopBits);
	// 设置校验位
	QSerialPort::Parity parity = QSerialPort::NoParity;
	if (ui->checkBitComboBox->currentText() == "无")
	  parity = QSerialPort::NoParity;
	else if (ui->checkBitComboBox->currentText() == "奇校验")
	  parity = QSerialPort::OddParity;
	else if (ui->checkBitComboBox->currentText() == "偶校验")
	  parity = QSerialPort::EvenParity;
	serialPort.setParity(parity);
	// 打开串口
	if (!serialPort.open(QIODevice::ReadWrite)) {
#if OVAMAINWINDOW_DBG
	  qDebug() << serialPort.errorString();
#endif
	  ui->ctrlSerialButton->blockSignals(true);
	  ui->ctrlSerialButton->setChecked(false);
	  ui->ctrlSerialButton->blockSignals(false);
	  serialTimer.start(SERIALPORTS_FLASH_TIME);
	  return;
	}
	// 连接信号槽
	connect(&serialPort, &QSerialPort::readyRead, this, &OVAMainWindow::serialRecv);
	ui->ctrlSerialButton->setText("断开检测装置");
	// 锁定复选框
	ui->serialPortComboBox->setDisabled(true);
	ui->baudComboBox->setDisabled(true);
	ui->dataBitComboBox->setDisabled(true);
	ui->stopBitComboBox->setDisabled(true);
	ui->checkBitComboBox->setDisabled(true);
  } else {
	// 断开信号槽
	disconnect(&serialPort, &QSerialPort::readyRead, this, &OVAMainWindow::serialRecv);
	// 关闭串口
	serialPort.close();
	ui->ctrlSerialButton->setText("连接检测装置");
	// 解锁复选框
	ui->serialPortComboBox->setDisabled(false);
	ui->baudComboBox->setDisabled(false);
	ui->dataBitComboBox->setDisabled(false);
	ui->stopBitComboBox->setDisabled(false);
	ui->checkBitComboBox->setDisabled(false);
	// 重新开始定时器
	serialTimer.start(SERIALPORTS_FLASH_TIME);
  }
}

void OVAMainWindow::on_startButton_toggled(bool checked) {
  if (checked) {
	// 自动打开串口
#if !OVAMAINWINDOW_DBG
	if (!ui->ctrlSerialButton->isChecked()) {
	  ui->ctrlSerialButton->click();
	  if (!ui->ctrlSerialButton->isChecked())
		return;
	}
#endif

	auto initE = ui->initLevelEdit->text().isEmpty() ? 0 : ui->initLevelEdit->text().toDouble();// 初始电势
	ui->initLevelEdit->setText(QString::number(initE));
	auto fstE = ui->firstPeekEdit->text().isEmpty() ? -0.8 : ui->firstPeekEdit->text().toDouble();// 第一峰电势
	ui->firstPeekEdit->setText(QString::number(fstE));
	auto sndE = ui->secondPeekEdit->text().isEmpty() ? 0.2 : ui->secondPeekEdit->text().toDouble();// 第二峰电势
	ui->secondPeekEdit->setText(QString::number(sndE));
	auto finalE = ui->stopLevelEdit->text().isEmpty() ? 0 : ui->stopLevelEdit->text().toDouble();// 终止电势
	ui->stopLevelEdit->setText(QString::number(finalE));
	auto scanRate = ui->scanSpeedEdit->text().isEmpty() ? 0.05 : ui->scanSpeedEdit->text().toDouble();// 扫描速率
	ui->scanSpeedEdit->setText(QString::number(scanRate));
	auto sweepSeg = ui->scanTimesEdit->text().isEmpty() ? 3 : ui->scanTimesEdit->text().toInt();// 扫描圈数
	ui->scanTimesEdit->setText(QString::number(sweepSeg));
	auto quietTime = ui->spaceTimeEdit->text().isEmpty() ? 0 : ui->spaceTimeEdit->text().toInt();// 静止时间
	ui->spaceTimeEdit->setText(QString::number(quietTime));
	// TODO check if params are valid
#if !OVAMAINWINDOW_DBG
	QString expr = "@ie" + QString::number(initE) + ',';// 初始电势
	serialPort.write(expr.toLocal8Bit());
	expr = "@he" + QString::number(fstE) + ',';// 第一峰电势
	serialPort.write(expr.toLocal8Bit());
	expr = "@le" + QString::number(sndE) + ',';// 第二峰电势
	serialPort.write(expr.toLocal8Bit());
	expr = "@fe" + QString::number(finalE) + ',';// 终止电势
	serialPort.write(expr.toLocal8Bit());
	expr = "@sr" + QString::number(scanRate) + ',';// 扫描速率
	serialPort.write(expr.toLocal8Bit());
	expr = "@ss" + QString::number(sweepSeg) + ',';// 扫描圈数
	serialPort.write(expr.toLocal8Bit());
	expr = "@qt" + QString::number(quietTime) + ',';// 静止时间
	serialPort.write(expr.toLocal8Bit());
#endif

	// 自动配置滤波器
	auto filterType = ui->filterComboBox->currentIndex();
	qint32 len;
	qreal freq;
	switch (filterType) {
	  case 1:// Butterworth滤波
		if (ui->filterFreqLineEdit->text().isEmpty())
		  freq = 0.5;
		else {
		  freq = ui->filterFreqLineEdit->text().toDouble();
		  if (freq < 0)
			freq = 0.1;
		  else if (freq > 1)
			freq = 0.9;
		}
		ui->filterFreqLineEdit->setText(QString::number(freq));

		if (currentFilter == nullptr) {
		  delete currentFilter;
		  currentFilter = new ocean::OButterworthFilter<qreal>(freq);
		}
		break;
	  case 2:// Kalman滤波
		if (currentFilter == nullptr) {
		  delete currentFilter;
		  currentFilter = new ocean::OKalmanFilter<qreal>(0.5);
		}
		break;
	  case 3:// OKalman滤波
		if (currentFilter == nullptr) {
		  delete currentFilter;
		  currentFilter = new ocean::OOKalmanFilter<qreal>(0.5, 0.4);
		}
		break;
	}

	ui_voltage.reserve(DATA_MAX_LEN + 1);
	ui_current.reserve(DATA_MAX_LEN + 1);
	ui_raising.reserve(DATA_MAX_LEN + 1);

	ui->startButton->setText("停止实验");
	ui->filterComboBox->setDisabled(true);
	ui->filterFreqLineEdit->setDisabled(true);

	ui->initLevelEdit->setDisabled(true);
	ui->firstPeekEdit->setDisabled(true);
	ui->secondPeekEdit->setDisabled(true);
	ui->stopLevelEdit->setDisabled(true);
	ui->scanSpeedEdit->setDisabled(true);
	ui->scanTimesEdit->setDisabled(true);
	ui->spaceTimeEdit->setDisabled(true);

#if OVAMAINWINDOW_DBG
	dbg_state = -1;
#else
	serialPort.write("@ready#");
#endif
  } else {
	ui->startButton->setText("开始实验");
	ui->filterComboBox->setDisabled(false);
	ui->filterFreqLineEdit->setDisabled(false);

	ui->initLevelEdit->setDisabled(false);
	ui->firstPeekEdit->setDisabled(false);
	ui->secondPeekEdit->setDisabled(false);
	ui->stopLevelEdit->setDisabled(false);
	ui->scanSpeedEdit->setDisabled(false);
	ui->scanTimesEdit->setDisabled(false);
	ui->spaceTimeEdit->setDisabled(false);
  }
}

void OVAMainWindow::on_filterComboBox_currentIndexChanged(int index) {
  delete currentFilter;
  switch (index) {
	case 1:// Butterworth滤波
	  currentFilter = nullptr;
	  ui->filterFreqSplitter->show();
	  break;
	case 2:// Kalman滤波
	  currentFilter = nullptr;
	  ui->filterFreqSplitter->hide();
	  break;
	case 3:// OKalman滤波
	  currentFilter = nullptr;
	  ui->filterFreqSplitter->hide();
	  break;
	default:// 无滤波
	  currentFilter = new ocean::ONoneFilter<qreal>();
	  ui->filterFreqSplitter->hide();
	  break;
  }
}

void OVAMainWindow::on_filterFreqLineEdit_textChanged(const QString &text) {
  // check if the input is valid
  auto freq = text.toDouble();
  bool valid = false;
  if (freq > 0 && freq < 1)
	valid = true;
  // valid --> settext color to black
  // invalid --> settext color to red
  ui->filterFreqLineEdit->setStyleSheet(valid ? "color: black;" : "color: red;");
}
