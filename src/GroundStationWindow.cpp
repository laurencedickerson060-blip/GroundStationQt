#include "GroundStationWindow.h"

#include <QDateTime>
#include <QFormLayout>
#include <QGroupBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QScrollBar>
#include <QSplitter>
#include <QVBoxLayout>

namespace {
QString boolText(bool value, const QString &yes, const QString &no)
{
    return value ? yes : no;
}
}

GroundStationWindow::GroundStationWindow(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    buildConnections();

    snapshot_.plannedWaypointsCm = {
        {75.0, 75.0},
        {150.0, 200.0},
        {150.0, 350.0},
        {300.0, 350.0},
        {300.0, 200.0},
        {150.0, 200.0}
    };

    demoTimer_ = new QTimer(this);
    demoTimer_->setInterval(900);
    connect(demoTimer_, &QTimer::timeout, this, &GroundStationWindow::pushDemoFrame);
    demoTimer_->start();

    refreshSerialPorts();
    updateConnectionLabels();
    updateStateLabels();
    refreshSnapshot();
}

void GroundStationWindow::buildUi()
{
    setWindowTitle("陆空协同无人机系统地面站");
    setMinimumSize(1360, 900);
    setStyleSheet(R"(
        QWidget { background: #eef2f7; color: #111827; font-family: "Microsoft YaHei"; }
        QGroupBox {
            border: 1px solid #cbd5e1;
            margin-top: 12px;
            background: #f8fafc;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px;
            color: #0f172a;
            font-weight: bold;
        }
        QLabel#bigState {
            font-size: 18px;
            font-weight: bold;
        }
        QPlainTextEdit {
            background: #0f172a;
            color: #dbeafe;
            selection-background-color: #1d4ed8;
        }
        QPushButton {
            padding: 8px 12px;
            border: 1px solid #94a3b8;
            background: #ffffff;
        }
        QPushButton:pressed { background: #e2e8f0; }
        QPushButton:disabled { color: #94a3b8; background: #f8fafc; }
    )");

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(10, 10, 10, 10);
    rootLayout->setSpacing(10);

    auto *topSplitter = new QSplitter(Qt::Horizontal, this);
    topSplitter->setChildrenCollapsible(false);

    mapWidget_ = new FieldMapWidget(topSplitter);
    mapWidget_->setSnapshot(snapshot_);
    topSplitter->addWidget(mapWidget_);

    auto *rightPanel = new QWidget(topSplitter);
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);

    auto *connectionBox = new QGroupBox("通信");
    auto *connectionLayout = new QGridLayout(connectionBox);
    connectionLayout->setHorizontalSpacing(8);
    connectionLayout->setVerticalSpacing(8);

    serialPortBox_ = new QComboBox(connectionBox);
    baudBox_ = new QComboBox(connectionBox);
    baudBox_->addItems({"115200", "460800", "921600"});
    baudBox_->setCurrentText("115200");
    serialRefreshButton_ = new QPushButton("刷新串口", connectionBox);
    serialToggleButton_ = new QPushButton("打开串口", connectionBox);
    tcpHostEdit_ = new QLineEdit("127.0.0.1", connectionBox);
    tcpPortSpin_ = new QSpinBox(connectionBox);
    tcpPortSpin_->setRange(1, 65535);
    tcpPortSpin_->setValue(9002);
    tcpToggleButton_ = new QPushButton("连接UAV", connectionBox);
    demoButton_ = new QPushButton("仿真开关", connectionBox);
    demoButton_->setCheckable(true);
    demoButton_->setChecked(true);

    connectionLayout->addWidget(new QLabel("UGV串口"), 0, 0);
    connectionLayout->addWidget(serialPortBox_, 0, 1, 1, 2);
    connectionLayout->addWidget(new QLabel("波特率"), 1, 0);
    connectionLayout->addWidget(baudBox_, 1, 1);
    connectionLayout->addWidget(serialRefreshButton_, 1, 2);
    connectionLayout->addWidget(serialToggleButton_, 2, 0, 1, 3);
    connectionLayout->addWidget(new QLabel("UAV主机"), 3, 0);
    connectionLayout->addWidget(tcpHostEdit_, 3, 1, 1, 2);
    connectionLayout->addWidget(new QLabel("端口"), 4, 0);
    connectionLayout->addWidget(tcpPortSpin_, 4, 1);
    connectionLayout->addWidget(tcpToggleButton_, 4, 2);
    connectionLayout->addWidget(demoButton_, 5, 0, 1, 3);

    auto *stateBox = new QGroupBox("状态");
    auto *stateLayout = new QFormLayout(stateBox);
    stateLayout->setLabelAlignment(Qt::AlignLeft);

    phaseLabel_ = new QLabel("空闲", stateBox);
    missionLabel_ = new QLabel("未开始", stateBox);
    serialLabel_ = new QLabel("未连接", stateBox);
    tcpLabel_ = new QLabel("未连接", stateBox);
    ugvStateLabel_ = new QLabel("等待数据", stateBox);
    uavStateLabel_ = new QLabel("等待数据", stateBox);
    visionLabel_ = new QLabel("未锁定", stateBox);
    carCoordLabel_ = new QLabel("-", stateBox);
    uavCoordLabel_ = new QLabel("-", stateBox);
    customMissionLabel_ = new QLabel("任务A: 抛投 / 任务B: 动态降落", stateBox);
    for (QLabel *label : {phaseLabel_, missionLabel_, serialLabel_, tcpLabel_, ugvStateLabel_, uavStateLabel_, visionLabel_, carCoordLabel_, uavCoordLabel_, customMissionLabel_}) {
        label->setObjectName("bigState");
        label->setWordWrap(true);
    }

    stateLayout->addRow("任务阶段", phaseLabel_);
    stateLayout->addRow("任务模式", missionLabel_);
    stateLayout->addRow("UGV链路", serialLabel_);
    stateLayout->addRow("UAV链路", tcpLabel_);
    stateLayout->addRow("UGV摘要", ugvStateLabel_);
    stateLayout->addRow("UAV摘要", uavStateLabel_);
    stateLayout->addRow("视觉锁定", visionLabel_);
    stateLayout->addRow("UGV坐标", carCoordLabel_);
    stateLayout->addRow("UAV坐标", uavCoordLabel_);
    stateLayout->addRow("任务说明", customMissionLabel_);

    auto *missionBox = new QGroupBox("任务控制");
    auto *missionLayout = new QGridLayout(missionBox);
    takeoffButton_ = new QPushButton("起飞", missionBox);
    searchButton_ = new QPushButton("搜索", missionBox);
    trackButton_ = new QPushButton("伴飞", missionBox);
    dropButton_ = new QPushButton("抛投", missionBox);
    landButton_ = new QPushButton("降落", missionBox);
    homeButton_ = new QPushButton("返航", missionBox);
    stopButton_ = new QPushButton("急停", missionBox);
    missionDropButton_ = new QPushButton("选择任务A", missionBox);
    missionLandButton_ = new QPushButton("选择任务B", missionBox);

    missionLayout->addWidget(takeoffButton_, 0, 0);
    missionLayout->addWidget(searchButton_, 0, 1);
    missionLayout->addWidget(trackButton_, 0, 2);
    missionLayout->addWidget(dropButton_, 1, 0);
    missionLayout->addWidget(landButton_, 1, 1);
    missionLayout->addWidget(homeButton_, 1, 2);
    missionLayout->addWidget(stopButton_, 2, 0, 1, 3);
    missionLayout->addWidget(missionDropButton_, 3, 0, 1, 2);
    missionLayout->addWidget(missionLandButton_, 3, 2);

    rightLayout->addWidget(connectionBox);
    rightLayout->addWidget(stateBox);
    rightLayout->addWidget(missionBox);
    rightLayout->addStretch();

    topSplitter->addWidget(rightPanel);
    topSplitter->setStretchFactor(0, 4);
    topSplitter->setStretchFactor(1, 2);

    logView_ = new QPlainTextEdit(this);
    logView_->setReadOnly(true);
    logView_->setMaximumBlockCount(800);
    logView_->setPlaceholderText("运行日志");
    logView_->setMinimumHeight(180);

    rootLayout->addWidget(topSplitter, 1);
    rootLayout->addWidget(logView_, 0);
}

void GroundStationWindow::buildConnections()
{
    ugvLink_ = new UgvTelemetryLink(this);
    uavClient_ = new UavTcpClient(this);

    connect(serialRefreshButton_, &QPushButton::clicked, this, &GroundStationWindow::refreshSerialPorts);
    connect(serialToggleButton_, &QPushButton::clicked, this, &GroundStationWindow::openOrCloseSerial);
    connect(tcpToggleButton_, &QPushButton::clicked, this, &GroundStationWindow::connectOrDisconnectTcp);
    connect(demoButton_, &QPushButton::toggled, this, &GroundStationWindow::toggleDemoMode);

    connect(takeoffButton_, &QPushButton::clicked, this, [this] { sendMissionCommand("takeoff"); setMissionPhase(gcs::MissionPhase::Takeoff); });
    connect(searchButton_, &QPushButton::clicked, this, [this] { sendMissionCommand("search"); setMissionPhase(gcs::MissionPhase::Search); });
    connect(trackButton_, &QPushButton::clicked, this, [this] { sendMissionCommand("track"); setMissionPhase(gcs::MissionPhase::Track); });
    connect(dropButton_, &QPushButton::clicked, this, [this] { sendMissionCommand("drop"); setMissionPhase(gcs::MissionPhase::Drop); });
    connect(landButton_, &QPushButton::clicked, this, [this] { sendMissionCommand("land"); setMissionPhase(gcs::MissionPhase::Land); });
    connect(homeButton_, &QPushButton::clicked, this, [this] { sendMissionCommand("return_home"); setMissionPhase(gcs::MissionPhase::ReturnHome); });
    connect(stopButton_, &QPushButton::clicked, this, &GroundStationWindow::sendEmergencyStop);
    connect(missionDropButton_, &QPushButton::clicked, this, [this] {
        snapshot_.missionName = "任务A: 抛投";
        refreshSnapshot();
    });
    connect(missionLandButton_, &QPushButton::clicked, this, [this] {
        snapshot_.missionName = "任务B: 动态降落";
        refreshSnapshot();
    });

    connect(ugvLink_, &UgvTelemetryLink::connectedChanged, this, [this](bool connected) {
        serialOpen_ = connected;
        updateConnectionLabels();
        updateMissionButtons();
    });
    connect(ugvLink_, &UgvTelemetryLink::frameReceived, this, &GroundStationWindow::onUgvStateReceived);
    connect(ugvLink_, &UgvTelemetryLink::logLine, this, &GroundStationWindow::appendLogLine);

    connect(uavClient_, &UavTcpClient::connectedChanged, this, [this](bool connected) {
        tcpOpen_ = connected;
        updateConnectionLabels();
        updateMissionButtons();
    });
    connect(uavClient_, &UavTcpClient::stateReceived, this, &GroundStationWindow::onUavStateReceived);
    connect(uavClient_, &UavTcpClient::logLine, this, &GroundStationWindow::appendLogLine);
}

void GroundStationWindow::refreshSerialPorts()
{
    ugvLink_->refreshPorts();
    const QString current = serialPortBox_->currentText();
    serialPortBox_->clear();
    serialPortBox_->addItems(ugvLink_->availablePorts());
    if (!current.isEmpty()) {
        const int idx = serialPortBox_->findText(current);
        if (idx >= 0) {
            serialPortBox_->setCurrentIndex(idx);
        }
    }
    appendLogLine(QString("已刷新串口列表: %1").arg(serialPortBox_->count()));
}

void GroundStationWindow::openOrCloseSerial()
{
    if (serialOpen_) {
        ugvLink_->closePort();
        appendLogLine("UGV 串口已关闭");
        return;
    }
    const QString port = serialPortBox_->currentText();
    const int baud = baudBox_->currentText().toInt();
    if (ugvLink_->openPort(port, baud)) {
        serialOpen_ = ugvLink_->isConnected();
    }
    updateConnectionLabels();
    updateMissionButtons();
}

void GroundStationWindow::connectOrDisconnectTcp()
{
    if (tcpOpen_) {
        uavClient_->disconnectFromServer();
        return;
    }
    uavClient_->setEndpoint(tcpHostEdit_->text().trimmed(), static_cast<quint16>(tcpPortSpin_->value()));
    uavClient_->connectToServer();
}

void GroundStationWindow::setMissionPhase(gcs::MissionPhase phase)
{
    snapshot_.phase = phase;
    snapshot_.missionName = (snapshot_.missionName == "未开始") ? "任务A: 抛投" : snapshot_.missionName;
    refreshSnapshot();
    appendLogLine(QString("任务阶段切换为: %1").arg(gcs::missionPhaseToString(phase)));
}

void GroundStationWindow::sendEmergencyStop()
{
    setMissionPhase(gcs::MissionPhase::Emergency);
    uavClient_->sendCommand("emergency_stop");
    appendLogLine("已发送急停指令");
}

void GroundStationWindow::sendMissionCommand(const QString &cmd)
{
    if (!tcpOpen_) {
        appendLogLine(QString("UAV 未连接，无法发送命令: %1").arg(cmd));
        return;
    }
    QJsonObject payload;
    payload["mission"] = snapshot_.missionName;
    payload["phase"] = gcs::missionPhaseToString(snapshot_.phase);
    payload["target_alt_cm"] = 150;
    payload["landing_pad"] = (snapshot_.missionName.contains("动态")) ? "moving_car_platform" : "drop_ring";
    uavClient_->sendCommand(cmd, payload);
}

void GroundStationWindow::sendCustomMission()
{
    if (snapshot_.missionName.contains("动态")) {
        sendMissionCommand("mission_land");
    } else {
        sendMissionCommand("mission_drop");
    }
}

void GroundStationWindow::onUgvStateReceived(const gcs::UgvState &state)
{
    snapshot_.ugv = state;
    snapshot_.ugv.valid = true;
    snapshot_.ugvTrailCm.append(QPointF(state.pose.xCm, state.pose.yCm));
    while (snapshot_.ugvTrailCm.size() > 140) {
        snapshot_.ugvTrailCm.removeFirst();
    }
    updateStateLabels();
    refreshSnapshot();
}

void GroundStationWindow::onUavStateReceived(const gcs::UavState &state)
{
    snapshot_.uav = state;
    snapshot_.uav.valid = true;
    if (snapshot_.uav.pose.xCm != 0.0 || snapshot_.uav.pose.yCm != 0.0) {
        snapshot_.uavTrailCm.append(QPointF(snapshot_.uav.pose.xCm, snapshot_.uav.pose.yCm));
        while (snapshot_.uavTrailCm.size() > 140) {
            snapshot_.uavTrailCm.removeFirst();
        }
    }
    updateStateLabels();
    refreshSnapshot();
}

void GroundStationWindow::appendLogLine(const QString &line)
{
    const QString stamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    logView_->appendPlainText(QString("[%1] %2").arg(stamp, line));
    logView_->verticalScrollBar()->setValue(logView_->verticalScrollBar()->maximum());
}

void GroundStationWindow::toggleDemoMode()
{
    demoMode_ = demoButton_->isChecked();
    snapshot_.demoMode = demoMode_;
    appendLogLine(demoMode_ ? "已开启仿真模式" : "已关闭仿真模式");
    if (demoMode_) {
        demoTimer_->start();
    } else {
        demoTimer_->stop();
    }
    refreshSnapshot();
}

void GroundStationWindow::pushDemoFrame()
{
    if (!demoMode_) {
        return;
    }

    static double s = 0.0;
    static double z = 145.0;
    static bool targetLocked = false;
    s += 18.0;
    if (s > gcs::trackLengthCm()) {
        s = 0.0;
        snapshot_.ugvTrailCm.clear();
    }

    gcs::UgvState ugv;
    const gcs::Pose2D ugvPose = gcs::trackPoseFromDistance(s);
    ugv.valid = true;
    ugv.sCm = s;
    ugv.velocityCmS = 18.0;
    ugv.pose = ugvPose;
    ugv.mode = "tracking";
    onUgvStateReceived(ugv);

    gcs::UavState uav;
    const QPointF base = snapshot_.missionName.contains("动态") ? QPointF(ugvPose.xCm + 6.0, ugvPose.yCm + 8.0) : QPointF(210.0, 300.0);
    z += (targetLocked ? -1.5 : 1.0);
    if (z > 165.0) z = 145.0;
    if (z < 118.0) z = 118.0;
    targetLocked = !targetLocked && (snapshot_.phase == gcs::MissionPhase::Track || snapshot_.phase == gcs::MissionPhase::Drop);
    uav.valid = true;
    uav.pose = {base.x(), base.y(), z, snapshot_.ugv.pose.yawDeg};
    uav.targetLocked = snapshot_.phase == gcs::MissionPhase::Track || snapshot_.phase == gcs::MissionPhase::Drop;
    uav.targetErrorXpx = uav.targetLocked ? 8.0 : 32.0;
    uav.targetErrorYpx = uav.targetLocked ? -5.0 : 14.0;
    uav.batteryV = 15.2;
    uav.phaseText = gcs::missionPhaseToString(snapshot_.phase);
    onUavStateReceived(uav);
}

void GroundStationWindow::refreshSnapshot()
{
    snapshot_.demoMode = demoMode_;
    mapWidget_->setSnapshot(snapshot_);
    updateStateLabels();
    updateConnectionLabels();
    updateMissionButtons();
}

void GroundStationWindow::updateConnectionLabels()
{
    serialLabel_->setText(serialOpen_ ? "已连接" : "未连接");
    tcpLabel_->setText(tcpOpen_ ? "已连接" : "未连接");
}

void GroundStationWindow::updateStateLabels()
{
    phaseLabel_->setText(gcs::missionPhaseToString(snapshot_.phase));
    missionLabel_->setText(snapshot_.missionName);
    ugvStateLabel_->setText(formatUgvLine(snapshot_.ugv));
    uavStateLabel_->setText(formatUavLine(snapshot_.uav));
    visionLabel_->setText(snapshot_.uav.targetLocked
        ? QString("已锁定，误差 X=%1 px Y=%2 px").arg(snapshot_.uav.targetErrorXpx, 0, 'f', 1).arg(snapshot_.uav.targetErrorYpx, 0, 'f', 1)
        : "未锁定");
    carCoordLabel_->setText(snapshot_.ugv.valid
        ? QString("S=%1 cm, X=%2, Y=%3")
            .arg(snapshot_.ugv.sCm, 0, 'f', 1)
            .arg(snapshot_.ugv.pose.xCm, 0, 'f', 1)
            .arg(snapshot_.ugv.pose.yCm, 0, 'f', 1)
        : QString("等待小车数据"));
    uavCoordLabel_->setText(snapshot_.uav.valid
        ? QString("X=%1, Y=%2, Z=%3 cm, yaw=%4 deg")
            .arg(snapshot_.uav.pose.xCm, 0, 'f', 1)
            .arg(snapshot_.uav.pose.yCm, 0, 'f', 1)
            .arg(snapshot_.uav.pose.zCm, 0, 'f', 1)
            .arg(snapshot_.uav.pose.yawDeg, 0, 'f', 1)
        : QString("等待无人机数据"));
    customMissionLabel_->setText(snapshot_.missionName.contains("动态")
        ? "任务B: 动态降落 - UAV 需伴随小车平台并完成 5 秒停留"
        : "任务A: 抛投 - UAV 需在投放圈内完成投放后返航");
}

void GroundStationWindow::updateMissionButtons()
{
    const bool canSend = tcpOpen_;
    for (QPushButton *button : {takeoffButton_, searchButton_, trackButton_, dropButton_, landButton_, homeButton_}) {
        button->setEnabled(canSend);
    }
    stopButton_->setEnabled(true);
}

QString GroundStationWindow::formatUgvLine(const gcs::UgvState &state) const
{
    if (!state.valid) {
        return "等待小车串口数据";
    }
    return QString("mode=%1 | S=%2 cm | v=%3 cm/s")
        .arg(state.mode)
        .arg(state.sCm, 0, 'f', 1)
        .arg(state.velocityCmS, 0, 'f', 1);
}

QString GroundStationWindow::formatUavLine(const gcs::UavState &state) const
{
    if (!state.valid) {
        return "等待无人机状态";
    }
    return QString("phase=%1 | battery=%2 V | locked=%3")
        .arg(state.phaseText)
        .arg(state.batteryV, 0, 'f', 1)
        .arg(boolText(state.targetLocked, "yes", "no"));
}
