#include "UgvTelemetryLink.h"

#ifdef GCS_HAS_QT_SERIALPORT
#include <QSerialPortInfo>
#endif

UgvTelemetryLink::UgvTelemetryLink(QObject *parent)
    : QObject(parent)
{
    refreshPorts();
#ifdef GCS_HAS_QT_SERIALPORT
    connect(&serial_, &QSerialPort::readyRead, this, &UgvTelemetryLink::readPort);
#endif
}

QStringList UgvTelemetryLink::availablePorts() const
{
    return ports_;
}

QString UgvTelemetryLink::currentPortName() const
{
#ifdef GCS_HAS_QT_SERIALPORT
    return serial_.portName();
#else
    return {};
#endif
}

bool UgvTelemetryLink::isConnected() const
{
#ifdef GCS_HAS_QT_SERIALPORT
    return serial_.isOpen();
#else
    return false;
#endif
}

QString UgvTelemetryLink::lastError() const
{
    return lastError_;
}

void UgvTelemetryLink::refreshPorts()
{
    ports_.clear();
#ifdef GCS_HAS_QT_SERIALPORT
    const auto infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : infos) {
        ports_ << info.portName();
    }
#endif
    if (ports_.isEmpty()) {
        ports_ << "SIM";
    }
}

bool UgvTelemetryLink::openPort(const QString &portName, int baudRate)
{
    lastError_.clear();
#ifdef GCS_HAS_QT_SERIALPORT
    if (serial_.isOpen()) {
        serial_.close();
    }
    if (portName == "SIM") {
        emit connectedChanged(true);
        emit logLine("UGV 串口进入仿真模式");
        return true;
    }
    serial_.setPortName(portName);
    serial_.setBaudRate(baudRate);
    serial_.setDataBits(QSerialPort::Data8);
    serial_.setParity(QSerialPort::NoParity);
    serial_.setStopBits(QSerialPort::OneStop);
    serial_.setFlowControl(QSerialPort::NoFlowControl);
    if (!serial_.open(QIODevice::ReadOnly)) {
        lastError_ = serial_.errorString();
        emit logLine(QString("打开UGV串口失败: %1").arg(lastError_));
        emit connectedChanged(false);
        return false;
    }
    emit logLine(QString("UGV 串口已打开: %1 @ %2").arg(portName).arg(baudRate));
    emit connectedChanged(true);
    return true;
#else
    Q_UNUSED(portName)
    Q_UNUSED(baudRate)
    emit logLine("当前构建未启用 Qt SerialPort，UGV 串口仅提供仿真接口");
    emit connectedChanged(false);
    return true;
#endif
}

void UgvTelemetryLink::closePort()
{
#ifdef GCS_HAS_QT_SERIALPORT
    if (serial_.isOpen()) {
        serial_.close();
    }
#endif
    buffer_.clear();
    emit connectedChanged(false);
}

void UgvTelemetryLink::feedDemoFrame(const QByteArray &frame)
{
    emitParsedFrame(frame);
}

void UgvTelemetryLink::readPort()
{
#ifdef GCS_HAS_QT_SERIALPORT
    buffer_.append(serial_.readAll());
    int index = -1;
    while ((index = buffer_.indexOf('\n')) >= 0) {
        const QByteArray frame = buffer_.left(index).trimmed();
        buffer_.remove(0, index + 1);
        emitParsedFrame(frame);
    }
#endif
}

void UgvTelemetryLink::emitParsedFrame(const QByteArray &frame)
{
    gcs::UgvState state;
    QString error;
    if (!gcs::parseUgvFrame(frame, &state, &error)) {
        emit logLine(QString("UGV帧解析失败: %1 | %2").arg(QString::fromUtf8(frame), error));
        return;
    }
    emit frameReceived(state);
}
