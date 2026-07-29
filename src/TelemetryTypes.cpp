#include "TelemetryTypes.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QtMath>

namespace gcs {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kTopArcCenterX = 225.0;
constexpr double kTopArcCenterY = 350.0;
constexpr double kBottomArcCenterX = 225.0;
constexpr double kBottomArcCenterY = 200.0;
constexpr double kLeftLineX = 150.0;
constexpr double kRightLineX = 300.0;
constexpr double kTopLineY = 350.0;
constexpr double kBottomLineY = 200.0;
}

QString missionPhaseToString(MissionPhase phase)
{
    switch (phase) {
    case MissionPhase::Idle: return "空闲";
    case MissionPhase::WaitingCar: return "等待小车";
    case MissionPhase::Takeoff: return "起飞";
    case MissionPhase::Search: return "搜索";
    case MissionPhase::Track: return "伴飞";
    case MissionPhase::Drop: return "抛投";
    case MissionPhase::Land: return "降落";
    case MissionPhase::ReturnHome: return "返航";
    case MissionPhase::Complete: return "完成";
    case MissionPhase::Emergency: return "急停";
    }
    return "空闲";
}

MissionPhase missionPhaseFromString(const QString &text)
{
    const QString lower = text.trimmed().toLower();
    if (lower == "waiting" || lower == "waitcar" || lower == "waiting_car") return MissionPhase::WaitingCar;
    if (lower == "takeoff" || lower == "起飞") return MissionPhase::Takeoff;
    if (lower == "search" || lower == "寻找") return MissionPhase::Search;
    if (lower == "track" || lower == "follow" || lower == "伴飞") return MissionPhase::Track;
    if (lower == "drop" || lower == "投放" || lower == "抛投") return MissionPhase::Drop;
    if (lower == "land" || lower == "降落") return MissionPhase::Land;
    if (lower == "return" || lower == "home" || lower == "返航") return MissionPhase::ReturnHome;
    if (lower == "complete" || lower == "完成") return MissionPhase::Complete;
    if (lower == "emergency" || lower == "estop" || lower == "急停") return MissionPhase::Emergency;
    return MissionPhase::Idle;
}

Pose2D trackPoseFromDistance(double sCm)
{
    const double arcLen = kTrackRadiusCm * kPi;
    const double total = trackLengthCm();
    const double wrapped = qBound(0.0, sCm, total);

    Pose2D pose;
    if (wrapped <= kTrackStraightCm) {
        const double t = wrapped / kTrackStraightCm;
        pose.xCm = kLeftLineX;
        pose.yCm = kBottomLineY + t * (kTopLineY - kBottomLineY);
        pose.yawDeg = 90.0;
        return pose;
    }

    if (wrapped <= kTrackStraightCm + arcLen) {
        const double along = wrapped - kTrackStraightCm;
        const double theta = kPi - along / kTrackRadiusCm;
        pose.xCm = kTopArcCenterX + kTrackRadiusCm * qCos(theta);
        pose.yCm = kTopArcCenterY + kTrackRadiusCm * qSin(theta);
        pose.yawDeg = qRadiansToDegrees(theta - kPi * 0.5);
        return pose;
    }

    if (wrapped <= kTrackStraightCm + arcLen + kTrackStraightCm) {
        const double along = wrapped - (kTrackStraightCm + arcLen);
        const double t = along / kTrackStraightCm;
        pose.xCm = kRightLineX;
        pose.yCm = kTopLineY - t * (kTopLineY - kBottomLineY);
        pose.yawDeg = -90.0;
        return pose;
    }

    const double along = wrapped - (2.0 * kTrackStraightCm + arcLen);
    const double theta = 0.0 - along / kTrackRadiusCm;
    pose.xCm = kBottomArcCenterX + kTrackRadiusCm * qCos(theta);
    pose.yCm = kBottomArcCenterY + kTrackRadiusCm * qSin(theta);
    pose.yawDeg = qRadiansToDegrees(theta - kPi * 0.5);
    return pose;
}

double trackLengthCm()
{
    return 2.0 * kTrackStraightCm + 2.0 * kTrackRadiusCm * kPi;
}

QPointF clampFieldPoint(const QPointF &pointCm)
{
    return {
        qBound(0.0, pointCm.x(), kFieldWidthCm),
        qBound(0.0, pointCm.y(), kFieldHeightCm)
    };
}

static bool parseKeyValueTelemetry(const QString &body, UgvState *state)
{
    const auto tokens = body.split(QRegularExpression(R"([,\s;]+)"), Qt::SkipEmptyParts);
    bool sawSomething = false;
    for (const QString &token : tokens) {
        const int eq = token.indexOf('=');
        if (eq <= 0) continue;
        const QString key = token.left(eq).trimmed().toLower();
        const QString value = token.mid(eq + 1).trimmed();
        sawSomething = true;
        if (key == "s" || key == "s_cm" || key == "pos" || key == "distance") {
            state->sCm = value.toDouble();
            state->pose = trackPoseFromDistance(state->sCm);
            state->valid = true;
        } else if (key == "v" || key == "v_cmps" || key == "speed") {
            state->velocityCmS = value.toDouble();
            state->valid = true;
        } else if (key == "mode" || key == "state") {
            state->mode = value;
            state->valid = true;
        } else if (key == "x" || key == "x_cm") {
            state->pose.xCm = value.toDouble();
            state->valid = true;
        } else if (key == "y" || key == "y_cm") {
            state->pose.yCm = value.toDouble();
            state->valid = true;
        } else if (key == "yaw" || key == "yaw_deg") {
            state->pose.yawDeg = value.toDouble();
            state->valid = true;
        }
    }
    return sawSomething;
}

bool parseUgvFrame(const QByteArray &frame, UgvState *state, QString *error)
{
    if (!state) {
        if (error) *error = "state pointer is null";
        return false;
    }

    const QString line = QString::fromUtf8(frame).trimmed();
    if (line.isEmpty()) {
        if (error) *error = "empty frame";
        return false;
    }

    *state = UgvState{};
    state->rawFrame = line;

    if (line.startsWith('{')) {
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(frame, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            if (error) *error = parseError.errorString();
            return false;
        }
        const QJsonObject obj = doc.object();
        const QString type = obj.value("type").toString().toLower();
        if (!type.isEmpty() && type != "ugv_odom" && type != "ugv_state") {
            if (error) *error = "unsupported UGV JSON type";
            return false;
        }
        state->sCm = obj.value("s_cm").toDouble(obj.value("s").toDouble());
        state->velocityCmS = obj.value("v_cmps").toDouble(obj.value("v").toDouble());
        state->mode = obj.value("mode").toString("idle");
        state->pose.xCm = obj.value("x_cm").toDouble();
        state->pose.yCm = obj.value("y_cm").toDouble();
        state->pose.yawDeg = obj.value("yaw_deg").toDouble();
        if (state->pose.xCm == 0.0 && state->pose.yCm == 0.0 && state->sCm > 0.0) {
            state->pose = trackPoseFromDistance(state->sCm);
        }
        state->valid = true;
        state->stampMs = obj.value("t_ms").toVariant().toLongLong();
        return true;
    }

    if (line.startsWith("START", Qt::CaseInsensitive)) {
        state->mode = "start";
        state->valid = true;
        return true;
    }

    if (line.startsWith("POS:", Qt::CaseInsensitive)) {
        const QString body = line.mid(4);
        state->sCm = body.toDouble();
        state->pose = trackPoseFromDistance(state->sCm);
        state->mode = "running";
        state->valid = true;
        return true;
    }

    if (line.startsWith("UGV,", Qt::CaseInsensitive) || line.contains('=') || line.contains(',')) {
        const QString body = line.startsWith("UGV,", Qt::CaseInsensitive) ? line.mid(4) : line;
        const bool ok = parseKeyValueTelemetry(body, state);
        if (ok) {
            if (state->sCm > 0.0 && state->pose.xCm == 0.0 && state->pose.yCm == 0.0) {
                state->pose = trackPoseFromDistance(state->sCm);
            }
            return true;
        }
    }

    if (error) *error = "unrecognized UGV telemetry frame";
    return false;
}

bool parseUavStateJson(const QByteArray &jsonLine, UavState *state, QString *error)
{
    if (!state) {
        if (error) *error = "state pointer is null";
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonLine, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) *error = parseError.errorString();
        return false;
    }

    const QJsonObject obj = doc.object();
    const QString type = obj.value("type").toString().toLower();
    if (!type.isEmpty() && type != "uav_state") {
        if (error) *error = "unsupported UAV JSON type";
        return false;
    }

    *state = UavState{};
    state->rawJson = QString::fromUtf8(jsonLine);
    state->phaseText = obj.value("phase").toString("idle");
    state->targetLocked = obj.value("target_locked").toBool(obj.value("locked").toBool(false));
    state->targetErrorXpx = obj.value("err_x_px").toDouble(obj.value("err_x").toDouble());
    state->targetErrorYpx = obj.value("err_y_px").toDouble(obj.value("err_y").toDouble());
    state->batteryV = obj.value("battery_v").toDouble(obj.value("battery").toDouble());
    state->pose.xCm = obj.value("x_cm").toDouble(obj.value("x").toDouble());
    state->pose.yCm = obj.value("y_cm").toDouble(obj.value("y").toDouble());
    state->pose.zCm = obj.value("z_cm").toDouble(obj.value("z").toDouble());
    state->pose.yawDeg = obj.value("yaw_deg").toDouble(obj.value("yaw").toDouble());
    state->stampMs = obj.value("t_ms").toVariant().toLongLong();
    state->valid = true;
    return true;
}

QJsonObject makeCommandJson(const QString &cmd, const QJsonObject &payload, qint64 seq)
{
    QJsonObject obj;
    obj["type"] = "gcs_cmd";
    obj["cmd"] = cmd;
    if (seq > 0) {
        obj["seq"] = static_cast<double>(seq);
    }
    if (!payload.isEmpty()) {
        obj["payload"] = payload;
    }
    return obj;
}

} // namespace gcs
