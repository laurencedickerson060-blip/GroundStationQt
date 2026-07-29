#pragma once

#include <QByteArray>
#include <QColor>
#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QVector>

namespace gcs {

constexpr double kFieldWidthCm = 400.0;
constexpr double kFieldHeightCm = 500.0;
constexpr double kTrackRadiusCm = 75.0;
constexpr double kTrackStraightCm = 150.0;
constexpr double kLandingPadCenterXcm = 75.0;
constexpr double kLandingPadCenterYcm = 75.0;
constexpr double kLandingPadOuterDiameterCm = 50.0;
constexpr double kLandingPadInnerDiameterCm = 30.0;

enum class MissionPhase {
    Idle,
    WaitingCar,
    Takeoff,
    Search,
    Track,
    Drop,
    Land,
    ReturnHome,
    Complete,
    Emergency
};

QString missionPhaseToString(MissionPhase phase);
MissionPhase missionPhaseFromString(const QString &text);

struct Pose2D {
    double xCm = 0.0;
    double yCm = 0.0;
    double yawDeg = 0.0;
};

struct Pose3D {
    double xCm = 0.0;
    double yCm = 0.0;
    double zCm = 0.0;
    double yawDeg = 0.0;
};

struct UgvState {
    bool valid = false;
    double sCm = 0.0;
    double velocityCmS = 0.0;
    Pose2D pose;
    QString mode = "idle";
    QString rawFrame;
    qint64 stampMs = 0;
};

struct UavState {
    bool valid = false;
    Pose3D pose;
    bool targetLocked = false;
    double targetErrorXpx = 0.0;
    double targetErrorYpx = 0.0;
    double batteryV = 0.0;
    QString phaseText = "idle";
    QString rawJson;
    qint64 stampMs = 0;
};

struct FieldSnapshot {
    UgvState ugv;
    UavState uav;
    MissionPhase phase = MissionPhase::Idle;
    QString missionName = "未开始";
    QVector<QPointF> plannedWaypointsCm;
    QVector<QPointF> ugvTrailCm;
    QVector<QPointF> uavTrailCm;
    bool demoMode = false;
};

Pose2D trackPoseFromDistance(double sCm);
double trackLengthCm();
QPointF clampFieldPoint(const QPointF &pointCm);

bool parseUgvFrame(const QByteArray &frame, UgvState *state, QString *error = nullptr);
bool parseUavStateJson(const QByteArray &jsonLine, UavState *state, QString *error = nullptr);

QJsonObject makeCommandJson(const QString &cmd, const QJsonObject &payload = {}, qint64 seq = 0);

} // namespace gcs
