#pragma once

#include <QList>
#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QStringList>
#include <QTimer>

namespace oscilla {

class SerialManager : public QObject {
    Q_OBJECT

public:
    explicit SerialManager(QObject* parent = nullptr);
    ~SerialManager() override;

    void startEnumeration(int interval_ms = 500);
    void stopEnumeration();

    bool open(const QString& portName, int baudRate, int dataBits, int stopBits,
              QSerialPort::Parity parity);
    void close();
    bool isOpen() const;

    void sendInitialPotential(double value);
    void sendFirstPeakPotential(double value);
    void sendSecondPeakPotential(double value);
    void sendFinalPotential(double value);
    void sendScanRate(double value);
    void sendScanSegments(int value);
    void sendQuietTime(int value);
    void sendReady();

signals:
    void dataReceived(double voltage, double current);
    void experimentPaused();
    void experimentEnded();
    void portError(const QString& errorString);
    void portsChanged(const QStringList& ports);

private slots:
    void onReadyRead();
    void onEnumeratePorts();

private:
    void parseProtocol(const QString& data);

    QSerialPort serialPort_;
    QTimer enumTimer_;
    QString recvBuffer_;
    char recvState_ = 0;
};

} // namespace oscilla
