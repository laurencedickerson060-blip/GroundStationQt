#pragma once

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QWidget>
#include "FieldMapWidget.h"
#include "TelemetryTypes.h"
#include "UavTcpClient.h"
#include "UgvTelemetryLink.h"

class GroundStationWindow : public QWidget
{
    Q_OBJECT

public:
    explicit GroundStationWindow(QWidget *parent = nullptr);

private slots:
    void refreshSerialPorts();
    void openOrCloseSerial();
    void connectOrDisconnectTcp();
    void setMissionPhase(gcs::MissionPhase phase);
    void sendEmergencyStop();
    void sendMissionCommand(const QString &cmd);
    void sendCustomMission();
    void onUgvStateReceived(const gcs::UgvState &state);
    void onUavStateReceived(const gcs::UavState &state);
    void appendLogLine(const QString &line);
    void toggleDemoMode();
    void pushDemoFrame();

private:
    void buildUi();
    void buildConnections();
    void refreshSnapshot();
    void updateConnectionLabels();
    void updateStateLabels();
    void updateMissionButtons();

    QString formatUgvLine(const gcs::UgvState &state) const;
    QString formatUavLine(const gcs::UavState &state) const;

    FieldMapWidget *mapWidget_ = nullptr;
    QLabel *phaseLabel_ = nullptr;
    QLabel *missionLabel_ = nullptr;
    QLabel *serialLabel_ = nullptr;
    QLabel *tcpLabel_ = nullptr;
    QLabel *ugvStateLabel_ = nullptr;
    QLabel *uavStateLabel_ = nullptr;
    QLabel *visionLabel_ = nullptr;
    QLabel *carCoordLabel_ = nullptr;
    QLabel *uavCoordLabel_ = nullptr;
    QLabel *customMissionLabel_ = nullptr;
    QPlainTextEdit *logView_ = nullptr;

    QComboBox *serialPortBox_ = nullptr;
    QComboBox *baudBox_ = nullptr;
    QPushButton *serialToggleButton_ = nullptr;
    QPushButton *serialRefreshButton_ = nullptr;
    QLineEdit *tcpHostEdit_ = nullptr;
    QSpinBox *tcpPortSpin_ = nullptr;
    QPushButton *tcpToggleButton_ = nullptr;
    QPushButton *demoButton_ = nullptr;

    QPushButton *takeoffButton_ = nullptr;
    QPushButton *searchButton_ = nullptr;
    QPushButton *trackButton_ = nullptr;
    QPushButton *dropButton_ = nullptr;
    QPushButton *landButton_ = nullptr;
    QPushButton *homeButton_ = nullptr;
    QPushButton *stopButton_ = nullptr;
    QPushButton *missionDropButton_ = nullptr;
    QPushButton *missionLandButton_ = nullptr;

    UgvTelemetryLink *ugvLink_ = nullptr;
    UavTcpClient *uavClient_ = nullptr;
    QTimer *demoTimer_ = nullptr;

    gcs::FieldSnapshot snapshot_;
    bool demoMode_ = true;
    bool serialOpen_ = false;
    bool tcpOpen_ = false;
};

