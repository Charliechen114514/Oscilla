#include "main_window.h"
#include "ui_main_window.h"

#include "curve_fit.hpp"
#include "filter.hpp"

#include <QDateTime>
#include <QFileDialog>
#include <QTextStream>

#define SERIALPORTS_FLASH_TIME 500

#define FILTER_MAX_LEN 1024
#define DATA_MAX_LEN 1024

namespace oscilla {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    /* init plot widgets */
    ui->voltWidget->setTitle("电压曲线图");
    ui->voltWidget->setXLabel("时间(s)");
    ui->voltWidget->setYLabel("电压(mV)");
    ui->voltWidget->setRange(0, 43200, -12, 12);
    ui->voltWidget->setSeriesColor(QColor("#2196F3"));
    ui->currentWidget->setTitle("电流曲线图");
    ui->currentWidget->setXLabel("时间(s)");
    ui->currentWidget->setYLabel("电流(mA)");
    ui->currentWidget->setRange(0, 43200, -1000, 1000);
    ui->currentWidget->setSeriesColor(QColor("#FF7043"));
    ui->resWidget->setTitle("伏安曲线图");
    ui->resWidget->setXLabel("电压(mV)");
    ui->resWidget->setYLabel("电流(mA)");
    ui->resWidget->setRange(-12, 12, -1000, 1000);
    ui->resWidget->setSeriesColor(QColor("#66BB6A"));
    ui->resWidget->showMaxPoint(true);

    /* init serial port controls */
    ui->baudComboBox->setCurrentText("115200");
    ui->dataBitComboBox->setCurrentText("8");
    ui->stopBitComboBox->setCurrentText("1");
    ui->checkBitComboBox->setCurrentText("无");

    /* init filter controls */
    ui->filterFreqLineEdit->setValidator(new QDoubleValidator(0, 1, 1, this));
    ui->filterFreqSplitter->hide();

    /* init experiment parameter controls */
    ui->initLevelEdit->setValidator(new QDoubleValidator(this));
    ui->firstPeekEdit->setValidator(new QDoubleValidator(this));
    ui->secondPeekEdit->setValidator(new QDoubleValidator(this));
    ui->stopLevelEdit->setValidator(new QDoubleValidator(this));
    ui->scanSpeedEdit->setValidator(new QDoubleValidator(this));
    ui->scanTimesEdit->setValidator(new QIntValidator(this));
    ui->spaceTimeEdit->setValidator(new QIntValidator(this));

    /* init menu bar */
    ui->saveAction->setShortcut(QKeySequence::Save);
    connect(ui->saveAction, &QAction::triggered, this, &MainWindow::action_save);

    /* init serial manager */
    serialManager_ = new SerialManager(this);
    connect(serialManager_, &SerialManager::dataReceived, this, &MainWindow::onDataReceived);
    connect(serialManager_, &SerialManager::experimentPaused, this, &MainWindow::onExperimentPaused);
    connect(serialManager_, &SerialManager::experimentEnded, this, &MainWindow::onExperimentEnded);
    connect(serialManager_, &SerialManager::portsChanged, this, &MainWindow::onPortsChanged);
    connect(serialManager_, &SerialManager::portError, this, &MainWindow::onPortError);
    serialManager_->startEnumeration(SERIALPORTS_FLASH_TIME);

    /* init experiment timer */
    elapsedTimerOffset = 0;
    elapsedTimerState = TIMER_STOPPED;

    /* init filter */
    currentFilter = new math::IdentityFilter<qreal>();
}

MainWindow::~MainWindow() {
    delete ui;
    delete currentFilter;
}

// -- SerialManager signal handlers -------------------------------------------

void MainWindow::onDataReceived(double volt, double current) {
    if (elapsedTimerState == TIMER_STOPPED) {
        elapsedTimer.start();
        elapsedTimerOffset = 0;
        elapsedTimerState = TIMER_RUNNING;
    } else if (elapsedTimerState == TIMER_PAUSED) {
        elapsedTimer.restart();
        elapsedTimerState = TIMER_RUNNING;
    }
    pushData(volt, current);
}

void MainWindow::onExperimentPaused() {
    elapsedTimerOffset += elapsedTimer.elapsed();
    elapsedTimerState = TIMER_PAUSED;
}

void MainWindow::onExperimentEnded() {
    elapsedTimerState = TIMER_STOPPED;
}

void MainWindow::onPortsChanged(const QStringList& ports) {
    QString current = ui->serialPortComboBox->currentText();
    ui->serialPortComboBox->clear();
    ui->serialPortComboBox->addItems(ports);
    if (!current.isEmpty()) {
        int idx = ui->serialPortComboBox->findText(current);
        if (idx != -1)
            ui->serialPortComboBox->setCurrentIndex(idx);
        else if (ui->serialPortComboBox->isEditable())
            ui->serialPortComboBox->setEditText(current);
    }
}

void MainWindow::onPortError(const QString& /*errorString*/) {
    ui->ctrlSerialButton->setChecked(false);
}

// -- Data processing ---------------------------------------------------------

void MainWindow::pushData(qreal volt, qreal current) {
    if (!ui->startButton->isChecked())
        return;

    qreal t = elapsedTimerOffset + elapsedTimer.elapsed() / 1000.0;

    static bool ftorFlag = false;

    if (ui_voltage.isEmpty()) {
        currentFilter->fill(current);
        ftorFlag = false;
    }

    qreal prevVolt, prevPrevVolt;
    if (!ui_voltage.isEmpty()) {
        prevVolt = ui_voltage[ui_voltage.size() - 1].y();
        if (ui_voltage.size() >= 2) {
            prevPrevVolt = ui_voltage[ui_voltage.size() - 2].y();
            if ((prevPrevVolt <= prevVolt) != (prevVolt <= volt)) {
                currentFilter->fill(current);
                if (volt >= prevVolt)
                    ftorFlag = true;
            }
        }
    }

    currentFilter->push(current);
    current = currentFilter->get();

    if (ui_voltage.size() >= DATA_MAX_LEN) {
        ui_voltage.removeFirst();
        ui_current.removeFirst();
    }
    ui_voltage.append(QPointF(t, volt));
    ui_current.append(QPointF(t, current));

    if (ui_voltage.size() < 2)
        return;

    if (volt > prevVolt) {
        auto it = std::lower_bound(
            originRaiseData.begin(), originRaiseData.end(), QPointF(volt, 0),
            [](const std::pair<QPointF, qint16>& p1, const QPointF& p2) {
                return p1.first.x() < p2.x();
            });
        if (it != originRaiseData.end() && it->first.x() == volt) {
            auto oldCurrent = it->first.y();
            auto& cnt = it->second;
            auto newCurrent = (oldCurrent * cnt + current) / (cnt + 1);
            ++cnt;
            it->first.setY(newCurrent);
        } else {
            originRaiseData.insert(it, std::make_pair(QPointF(volt, current), 1));
        }

        if (originRaiseData.size() < 2)
            return;

        sampling(true);

        auto N = DATA_MAX_LEN;
        qreal minVoltage = originRaiseData[0].first.x();
        qreal maxVoltage = originRaiseData[originRaiseData.size() - 1].first.x();
        qreal step = (maxVoltage - minVoltage) / (N - 1);
        qreal currentVoltage = minVoltage;
        ui_raising.clear();
        ui_raising.reserve(N);
        for (int i = 0; i < N; ++i) {
            ui_raising.push_back(QPointF(currentVoltage, filteredRaiseData[i]));
            currentVoltage += step;
        }
    } else {
        auto it = std::lower_bound(
            originFallData.begin(), originFallData.end(), QPointF(volt, 0),
            [](const std::pair<QPointF, qint16>& p1, const QPointF& p2) {
                return p1.first.x() > p2.x();
            });
        if (it != originFallData.end() && it->first.x() == volt) {
            auto oldCurrent = it->first.y();
            auto& cnt = it->second;
            auto newCurrent = (oldCurrent * cnt + current) / (cnt + 1);
            ++cnt;
            it->first.setY(newCurrent);
        } else {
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
        ui_falling.clear();
        ui_falling.reserve(N);
        for (int i = 0; i < N; ++i) {
            ui_falling.push_back(QPointF(currentVoltage, filteredFallData[i]));
            currentVoltage -= step;
        }
    }

    ui->voltWidget->setData(ui_voltage);
    ui->currentWidget->setData(ui_current);

    ui_resistance.clear();
    ui_resistance.reserve(ui_raising.size() + ui_falling.size());
    if (ui->filterComboBox->currentIndex() < 4) {
        if (ftorFlag)
            ui_falling.push_back(ui_raising.front());
        ui_resistance.append(ui_raising);
        ui_resistance.append(ui_falling);
    } else {
        constexpr int order = 19;
        if (ui_raising_fit.size() < order + 1) {
            ui_raising_fit = ui_raising;
        } else {
            ui_raising_fit.clear();
            ui_raising_fit.reserve(ui_raising.size());
            math::Matrix<qreal> x(ui_raising.size(), 1);
            math::Matrix<qreal> y(ui_raising.size(), 1);
            for (int i = 0; i < ui_raising.size(); ++i) {
                x[i] = ui_raising[i].x();
                y[i] = ui_raising[i].y();
            }
            math::Matrix<qreal> xf(2, 1);
            math::Matrix<qreal> yf(2, 1);
            xf[0] = x[0];
            yf[0] = y[0];
            xf[1] = x[ui_raising.size() - 1];
            yf[1] = y[ui_raising.size() - 1];

            auto p = math::poly_fit(x, y, order, xf, yf);
            y = math::poly_val(p, x);
            for (int i = 0; i < ui_raising.size(); ++i)
                ui_raising_fit.push_back(QPointF(x[i], y[i]));
        }
        if (ui_falling_fit.size() < order + 1) {
            ui_falling_fit = ui_falling;
        } else {
            ui_falling_fit.clear();
            ui_falling_fit.reserve(ui_falling.size());
            math::Matrix<qreal> x(ui_falling.size(), 1);
            math::Matrix<qreal> y(ui_falling.size(), 1);
            for (int i = 0; i < ui_falling.size(); ++i) {
                x[i] = ui_falling[i].x();
                y[i] = ui_falling[i].y();
            }
            auto p = math::poly_fit(x, y, order);
            y = math::poly_val(p, x);
            for (int i = 0; i < ui_falling.size(); ++i)
                ui_falling_fit.push_back(QPointF(x[i], y[i]));
        }
        ui_resistance.append(ui_raising_fit);
        ui_resistance.append(ui_falling_fit);
    }
    ui->resWidget->setData(ui_resistance);

    auto p = ui->resWidget->getMaxPoint();
    ui->VpeekLineEdit->setText(QString::number(p.x(), 'f') + " V");
    ui->IpeekLineEdit->setText(QString::number(p.y(), 'e', 2) + " A");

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

    qreal cutOff = ui->setCutOffEidt->text().remove("uM").toDouble();
    qreal percent = concentration / cutOff * 100;
    if (percent > 100)
        percent = 100;
    ui->ConcentrationProgressBar->setValue(percent);
    if (percent < 60)
        ui->ConcentrationProgressBar->setStyleSheet(
            "QProgressBar::chunk {background-color: #00FF00;}");
    else if (percent < 90)
        ui->ConcentrationProgressBar->setStyleSheet(
            "QProgressBar::chunk {background-color: #FFFF00;}");
    else
        ui->ConcentrationProgressBar->setStyleSheet(
            "QProgressBar::chunk {background-color: #FF0000;}");
}

void MainWindow::sampling(bool raise) {
    auto linearInterpolation = [](qreal x, qreal x0, qreal x1, qreal y0, qreal y1) {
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

        for (int i = 0; i < N; ++i) {
            qreal sumCurrent = 0.0;
            int count = 0;

            while (dataIndex < originRaiseData.size() &&
                   originRaiseData[dataIndex].first.x() <= targetVoltage) {
                if (originRaiseData[dataIndex].first.x() >= targetVoltage - step &&
                    originRaiseData[dataIndex].first.x() <= targetVoltage) {
                    sumCurrent += originRaiseData[dataIndex].first.y();
                    ++count;
                }
                ++dataIndex;
            }

            if (count > 0) {
                filteredRaiseData.push_back(sumCurrent / count);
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
                filteredRaiseData.push_back(
                    linearInterpolation(targetVoltage, voltage1, voltage2, current1, current2));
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

        for (int i = 0; i < N; ++i) {
            qreal sumCurrent = 0.0;
            int count = 0;

            while (dataIndex < originFallData.size() &&
                   originFallData[dataIndex].first.x() >= targetVoltage) {
                if (originFallData[dataIndex].first.x() <= targetVoltage + step &&
                    originFallData[dataIndex].first.x() >= targetVoltage) {
                    sumCurrent += originFallData[dataIndex].first.y();
                    ++count;
                }
                ++dataIndex;
            }

            if (count > 0) {
                filteredFallData.push_back(sumCurrent / count);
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
                filteredFallData.push_back(
                    linearInterpolation(targetVoltage, voltage1, voltage2, current1, current2));
            }

            targetVoltage -= step;
        }
    }
}

// -- Save --------------------------------------------------------------------

void MainWindow::action_save() {
    if (currentPath.isEmpty())
        currentPath =
            QFileDialog::getExistingDirectory(this, "保存", "", QFileDialog::ShowDirsOnly);
    if (currentPath.isEmpty())
        return;

    ui->voltWidget->save(currentPath + "/voltage.png");
    ui->currentWidget->save(currentPath + "/current.png");
    ui->resWidget->save(currentPath + "/voltammetry.png");

    QFile file(currentPath + "/data.csv");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;
    QTextStream out(&file);
    for (int i = 0; i < ui_voltage.size(); ++i)
        out << ui_voltage[i].y() << "," << ui_current[i].y() << ','
            << ui_voltage[i].y() / ui_current[i].y() << Qt::endl;
}

// -- UI slots ----------------------------------------------------------------

void MainWindow::on_ctrlSerialButton_toggled(bool checked) {
    if (checked) {
        serialManager_->stopEnumeration();

        QString portName = ui->serialPortComboBox->currentText();
        int baudRate = ui->baudComboBox->currentText().toInt();
        int dataBits = ui->dataBitComboBox->currentText().toInt();
        int stopBits = ui->stopBitComboBox->currentText().toInt();

        QSerialPort::Parity parity = QSerialPort::NoParity;
        if (ui->checkBitComboBox->currentText() == "奇校验")
            parity = QSerialPort::OddParity;
        else if (ui->checkBitComboBox->currentText() == "偶校验")
            parity = QSerialPort::EvenParity;

        if (!serialManager_->open(portName, baudRate, dataBits, stopBits, parity)) {
            ui->ctrlSerialButton->blockSignals(true);
            ui->ctrlSerialButton->setChecked(false);
            ui->ctrlSerialButton->blockSignals(false);
            serialManager_->startEnumeration(SERIALPORTS_FLASH_TIME);
            return;
        }

        ui->ctrlSerialButton->setText("断开检测装置");
        ui->serialPortComboBox->setDisabled(true);
        ui->baudComboBox->setDisabled(true);
        ui->dataBitComboBox->setDisabled(true);
        ui->stopBitComboBox->setDisabled(true);
        ui->checkBitComboBox->setDisabled(true);
    } else {
        serialManager_->close();
        ui->ctrlSerialButton->setText("连接检测装置");
        ui->serialPortComboBox->setDisabled(false);
        ui->baudComboBox->setDisabled(false);
        ui->dataBitComboBox->setDisabled(false);
        ui->stopBitComboBox->setDisabled(false);
        ui->checkBitComboBox->setDisabled(false);
        serialManager_->startEnumeration(SERIALPORTS_FLASH_TIME);
    }
}

void MainWindow::on_startButton_toggled(bool checked) {
    if (checked) {
        // auto-connect serial port
        if (!ui->ctrlSerialButton->isChecked()) {
            ui->ctrlSerialButton->click();
            if (!ui->ctrlSerialButton->isChecked())
                return;
        }

        auto initE =
            ui->initLevelEdit->text().isEmpty() ? 0 : ui->initLevelEdit->text().toDouble();
        ui->initLevelEdit->setText(QString::number(initE));
        auto fstE =
            ui->firstPeekEdit->text().isEmpty() ? -0.8 : ui->firstPeekEdit->text().toDouble();
        ui->firstPeekEdit->setText(QString::number(fstE));
        auto sndE =
            ui->secondPeekEdit->text().isEmpty() ? 0.2 : ui->secondPeekEdit->text().toDouble();
        ui->secondPeekEdit->setText(QString::number(sndE));
        auto finalE =
            ui->stopLevelEdit->text().isEmpty() ? 0 : ui->stopLevelEdit->text().toDouble();
        ui->stopLevelEdit->setText(QString::number(finalE));
        auto scanRate =
            ui->scanSpeedEdit->text().isEmpty() ? 0.05 : ui->scanSpeedEdit->text().toDouble();
        ui->scanSpeedEdit->setText(QString::number(scanRate));
        auto sweepSeg =
            ui->scanTimesEdit->text().isEmpty() ? 3 : ui->scanTimesEdit->text().toInt();
        ui->scanTimesEdit->setText(QString::number(sweepSeg));
        auto quietTime =
            ui->spaceTimeEdit->text().isEmpty() ? 0 : ui->spaceTimeEdit->text().toInt();
        ui->spaceTimeEdit->setText(QString::number(quietTime));

        // send experiment parameters
        serialManager_->sendInitialPotential(initE);
        serialManager_->sendFirstPeakPotential(fstE);
        serialManager_->sendSecondPeakPotential(sndE);
        serialManager_->sendFinalPotential(finalE);
        serialManager_->sendScanRate(scanRate);
        serialManager_->sendScanSegments(sweepSeg);
        serialManager_->sendQuietTime(quietTime);

        // configure filter
        auto filterType = ui->filterComboBox->currentIndex();
        qreal freq;
        switch (filterType) {
        case 1: // Butterworth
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
                currentFilter = new math::ButterworthFilter<qreal>(freq);
            }
            break;
        case 2: // Kalman
            if (currentFilter == nullptr) {
                delete currentFilter;
                currentFilter = new math::KalmanFilter<qreal>(0.5);
            }
            break;
        case 3: // Optimized Kalman
            if (currentFilter == nullptr) {
                delete currentFilter;
                currentFilter = new math::OptimizedKalmanFilter<qreal>(0.5, 0.4);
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

        serialManager_->sendReady();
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

void MainWindow::on_filterComboBox_currentIndexChanged(int index) {
    delete currentFilter;
    switch (index) {
    case 1:
        currentFilter = nullptr;
        ui->filterFreqSplitter->show();
        break;
    case 2:
        currentFilter = nullptr;
        ui->filterFreqSplitter->hide();
        break;
    case 3:
        currentFilter = nullptr;
        ui->filterFreqSplitter->hide();
        break;
    default:
        currentFilter = new math::IdentityFilter<qreal>();
        ui->filterFreqSplitter->hide();
        break;
    }
}

void MainWindow::on_filterFreqLineEdit_textChanged(const QString& text) {
    auto freq = text.toDouble();
    bool valid = freq > 0 && freq < 1;
    ui->filterFreqLineEdit->setStyleSheet(valid ? "color: black;" : "color: red;");
}

} // namespace oscilla
