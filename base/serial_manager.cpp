#include "serial_manager.h"

#include <QDebug>

namespace oscilla {

SerialManager::SerialManager(QObject* parent) : QObject(parent) {
    connect(&serialPort_, &QSerialPort::errorOccurred, this,
            [this](QSerialPort::SerialPortError error) {
                if (error == QSerialPort::PermissionError)
                    emit portError(serialPort_.errorString());
            });
}

SerialManager::~SerialManager() {
    close();
    stopEnumeration();
}

// -- Port enumeration --------------------------------------------------------

void SerialManager::startEnumeration(int interval_ms) {
    connect(&enumTimer_, &QTimer::timeout, this, &SerialManager::onEnumeratePorts);
    onEnumeratePorts(); // initial scan
    enumTimer_.start(interval_ms);
}

void SerialManager::stopEnumeration() {
    enumTimer_.stop();
    disconnect(&enumTimer_, &QTimer::timeout, this, &SerialManager::onEnumeratePorts);
}

void SerialManager::onEnumeratePorts() {
    QStringList ports;
    for (const auto& info : QSerialPortInfo::availablePorts())
        ports.append(info.portName());
    emit portsChanged(ports);
}

// -- Connection management ---------------------------------------------------

bool SerialManager::open(const QString& portName, int baudRate, int dataBits, int stopBits,
                         QSerialPort::Parity parity) {
    serialPort_.setPortName(portName);
    serialPort_.setBaudRate(baudRate);
    serialPort_.setDataBits(static_cast<QSerialPort::DataBits>(dataBits));
    serialPort_.setStopBits(static_cast<QSerialPort::StopBits>(stopBits));
    serialPort_.setParity(parity);

    if (!serialPort_.open(QIODevice::ReadOnly)) {
        qDebug() << serialPort_.errorString();
        return false;
    }

    recvState_ = 0;
    recvBuffer_.clear();
    connect(&serialPort_, &QSerialPort::readyRead, this, &SerialManager::onReadyRead);
    return true;
}

void SerialManager::close() {
    disconnect(&serialPort_, &QSerialPort::readyRead, this, &SerialManager::onReadyRead);
    serialPort_.close();
}

bool SerialManager::isOpen() const {
    return serialPort_.isOpen();
}

// -- Protocol: receive -------------------------------------------------------

void SerialManager::onReadyRead() {
    auto data = serialPort_.readAll();
    QString expr = QString::fromLocal8Bit(data);
    qDebug() << "[Serial] raw received:" << expr;

    switch (recvState_) {
        case 0: // waiting for '@'
            if (expr.contains('@')) {
                recvBuffer_ = '@' + expr.split('@').last();
                recvState_ = 1;
            } else {
                qDebug() << "[Serial] discarded (no '@'):" << expr;
            }
            break;
        case 1: // accumulating until '#'
            recvBuffer_ += expr;
            if (expr.contains('@')) {
                recvBuffer_.back() = '#';
                parseProtocol(recvBuffer_);
                recvBuffer_.clear();
                recvBuffer_ += '@';
            }
            break;
        default:
            break;
    }
}

void SerialManager::parseProtocol(const QString& expr) {
    if (!(expr.startsWith('@') && expr.endsWith('#'))) {
        qDebug() << "[Serial] parse discarded (bad frame):" << expr;
        return;
    }

    QString item = expr.split(':').first().remove(0, 1);
    QString param = expr.split(':').last();
    param.remove(param.size() - 1, 1);

    if (item == "vc") {
        QStringList list = param.split(',');
        if (list.size() != 2)
            return;
        emit dataReceived(list.first().toDouble(), list.last().toDouble());
    } else if (item == "pause") {
        emit experimentPaused();
    } else if (item == "end") {
        emit experimentEnded();
    } else {
        qDebug() << "[Serial] unknown command:" << item << "param:" << param;
    }
}

// -- Protocol: send ----------------------------------------------------------

void SerialManager::sendInitialPotential(double value) {
    serialPort_.write(("@ie:" + QString::number(value) + ',').toLocal8Bit());
}

void SerialManager::sendFirstPeakPotential(double value) {
    serialPort_.write(("@he:" + QString::number(value) + ',').toLocal8Bit());
}

void SerialManager::sendSecondPeakPotential(double value) {
    serialPort_.write(("@le:" + QString::number(value) + ',').toLocal8Bit());
}

void SerialManager::sendFinalPotential(double value) {
    serialPort_.write(("@fe:" + QString::number(value) + ',').toLocal8Bit());
}

void SerialManager::sendScanRate(double value) {
    serialPort_.write(("@sr:" + QString::number(value) + ',').toLocal8Bit());
}

void SerialManager::sendScanSegments(int value) {
    serialPort_.write(("@ss:" + QString::number(value) + ',').toLocal8Bit());
}

void SerialManager::sendQuietTime(int value) {
    serialPort_.write(("@qt:" + QString::number(value) + ',').toLocal8Bit());
}

void SerialManager::sendReady() {
    serialPort_.write("@ready#");
}

} // namespace oscilla
