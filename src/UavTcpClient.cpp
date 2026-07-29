#include "UavTcpClient.h"

#include <QJsonDocument>

UavTcpClient::UavTcpClient(QObject *parent)
    : QObject(parent)
{
    reconnectTimer_.setInterval(1200);
    connect(&socket_, &QTcpSocket::connected, this, [this] {
        emit logLine(QString("UAV TCP 已连接: %1:%2").arg(host_).arg(port_));
        reconnectTimer_.stop();
        emit connectedChanged(true);
    });
    connect(&socket_, &QTcpSocket::disconnected, this, [this] {
        emit logLine("UAV TCP 已断开");
        emit connectedChanged(false);
        if (!reconnectTimer_.isActive()) {
            reconnectTimer_.start();
        }
    });
    connect(&socket_, &QTcpSocket::readyRead, this, &UavTcpClient::readSocket);
    connect(&reconnectTimer_, &QTimer::timeout, this, &UavTcpClient::tryReconnect);
}

void UavTcpClient::setEndpoint(const QString &host, quint16 port)
{
    host_ = host;
    port_ = port;
}

QString UavTcpClient::host() const
{
    return host_;
}

quint16 UavTcpClient::port() const
{
    return port_;
}

bool UavTcpClient::isConnected() const
{
    return socket_.state() == QAbstractSocket::ConnectedState;
}

QString UavTcpClient::lastError() const
{
    return lastError_;
}

void UavTcpClient::connectToServer()
{
    if (isConnected()) {
        return;
    }
    socket_.abort();
    socket_.connectToHost(host_, port_);
    reconnectTimer_.start();
    emit logLine(QString("正在连接 UAV 端 %1:%2").arg(host_).arg(port_));
}

void UavTcpClient::disconnectFromServer()
{
    reconnectTimer_.stop();
    socket_.disconnectFromHost();
    emit connectedChanged(false);
}

void UavTcpClient::sendCommand(const QString &cmd, const QJsonObject &payload)
{
    QJsonObject obj = gcs::makeCommandJson(cmd, payload, ++seq_);
    sendRawJson(obj);
}

void UavTcpClient::sendRawJson(const QJsonObject &obj)
{
    if (!isConnected()) {
        emit logLine("UAV TCP 未连接，命令暂存失败");
        return;
    }
    const QByteArray line = QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
    socket_.write(line);
    emit logLine(QString("发送 UAV 指令: %1").arg(QString::fromUtf8(line).trimmed()));
}

void UavTcpClient::injectDemoState(const QByteArray &line)
{
    processLine(line);
}

void UavTcpClient::readSocket()
{
    buffer_.append(socket_.readAll());
    int index = -1;
    while ((index = buffer_.indexOf('\n')) >= 0) {
        const QByteArray line = buffer_.left(index).trimmed();
        buffer_.remove(0, index + 1);
        processLine(line);
    }
}

void UavTcpClient::tryReconnect()
{
    if (socket_.state() == QAbstractSocket::UnconnectedState) {
        socket_.connectToHost(host_, port_);
        emit logLine(QString("重连 UAV 端 %1:%2").arg(host_).arg(port_));
    }
}

void UavTcpClient::processLine(const QByteArray &line)
{
    if (line.isEmpty()) {
        return;
    }
    gcs::UavState state;
    QString error;
    if (!gcs::parseUavStateJson(line, &state, &error)) {
        emit logLine(QString("UAV 帧解析失败: %1 | %2").arg(QString::fromUtf8(line), error));
        return;
    }
    emit stateReceived(state);
}

