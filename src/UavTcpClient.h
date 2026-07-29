#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include "TelemetryTypes.h"

class UavTcpClient : public QObject
{
    Q_OBJECT

public:
    explicit UavTcpClient(QObject *parent = nullptr);

    void setEndpoint(const QString &host, quint16 port);
    QString host() const;
    quint16 port() const;
    bool isConnected() const;
    QString lastError() const;

public slots:
    void connectToServer();
    void disconnectFromServer();
    void sendCommand(const QString &cmd, const QJsonObject &payload = {});
    void sendRawJson(const QJsonObject &obj);
    void injectDemoState(const QByteArray &line);

signals:
    void connectedChanged(bool connected);
    void stateReceived(const gcs::UavState &state);
    void logLine(const QString &line);

private slots:
    void readSocket();
    void tryReconnect();

private:
    void processLine(const QByteArray &line);

    QTcpSocket socket_;
    QTimer reconnectTimer_;
    QString host_ = "127.0.0.1";
    quint16 port_ = 9002;
    QString lastError_;
    QByteArray buffer_;
    qint64 seq_ = 0;
};

