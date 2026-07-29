#pragma once

#include <QObject>
#include <QTimer>
#include <QStringList>
#include "TelemetryTypes.h"

#ifdef GCS_HAS_QT_SERIALPORT
#include <QSerialPort>
#include <QSerialPortInfo>
#endif

class UgvTelemetryLink : public QObject
{
    Q_OBJECT

public:
    explicit UgvTelemetryLink(QObject *parent = nullptr);

    QStringList availablePorts() const;
    QString currentPortName() const;
    bool isConnected() const;
    QString lastError() const;

public slots:
    void refreshPorts();
    bool openPort(const QString &portName, int baudRate);
    void closePort();
    void feedDemoFrame(const QByteArray &frame);

signals:
    void connectedChanged(bool connected);
    void frameReceived(const gcs::UgvState &state);
    void logLine(const QString &line);

private slots:
    void readPort();

private:
    void emitParsedFrame(const QByteArray &frame);

#ifdef GCS_HAS_QT_SERIALPORT
    QSerialPort serial_;
#endif
    QStringList ports_;
    QString lastError_;
    QByteArray buffer_;
};
