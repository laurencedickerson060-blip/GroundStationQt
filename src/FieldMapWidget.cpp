#include "FieldMapWidget.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QtMath>

namespace {
constexpr qreal kPad = 18.0;
constexpr qreal kBorder = 3.0;
constexpr qreal kTrackWidth = 4.0;
constexpr qreal kFontBase = 10.0;
}

FieldMapWidget::FieldMapWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(760, 920);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void FieldMapWidget::setSnapshot(const gcs::FieldSnapshot &snapshot)
{
    snapshot_ = snapshot;
    update();
}

gcs::FieldSnapshot FieldMapWidget::snapshot() const
{
    return snapshot_;
}

QSize FieldMapWidget::minimumSizeHint() const
{
    return {760, 920};
}

QRectF FieldMapWidget::fieldRect() const
{
    const QRectF rect = contentsRect().adjusted(kPad, kPad, -kPad, -kPad);
    const qreal targetRatio = gcs::kFieldWidthCm / gcs::kFieldHeightCm;
    QRectF fitted = rect;
    const qreal ratio = rect.width() / rect.height();
    if (ratio > targetRatio) {
        const qreal width = rect.height() * targetRatio;
        fitted.setX(rect.center().x() - width * 0.5);
        fitted.setWidth(width);
    } else {
        const qreal height = rect.width() / targetRatio;
        fitted.setY(rect.center().y() - height * 0.5);
        fitted.setHeight(height);
    }
    return fitted;
}

QPointF FieldMapWidget::fieldToCanvas(const QPointF &pointCm) const
{
    const QRectF r = fieldRect();
    const qreal x = r.left() + (pointCm.x() / gcs::kFieldWidthCm) * r.width();
    const qreal y = r.bottom() - (pointCm.y() / gcs::kFieldHeightCm) * r.height();
    return {x, y};
}

void FieldMapWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor("#f4f5f7"));

    drawField(painter);
    drawTrack(painter);
    drawLandingPad(painter);
    drawTrail(painter, snapshot_.plannedWaypointsCm, QColor("#7b5cff"), 2.2);
    drawTrail(painter, snapshot_.ugvTrailCm, QColor("#2563eb"), 2.4);
    drawTrail(painter, snapshot_.uavTrailCm, QColor("#ff8a00"), 2.6);
    drawMarkers(painter);
}

void FieldMapWidget::drawField(QPainter &painter)
{
    const QRectF r = fieldRect();
    painter.save();
    painter.setPen(QPen(QColor("#0f172a"), kBorder));
    painter.setBrush(Qt::white);
    painter.drawRect(r);

    QFont small = painter.font();
    small.setPointSizeF(kFontBase);
    painter.setFont(small);
    painter.setPen(QColor("#334155"));
    painter.drawText(r.topLeft() + QPointF(8, 16), QString("400 cm"));
    painter.save();
    painter.translate(r.left() - 30, r.center().y());
    painter.rotate(-90);
    painter.drawText(QPointF(0, 0), QString("500 cm"));
    painter.restore();
    painter.restore();
}

void FieldMapWidget::drawTrack(QPainter &painter)
{
    const QPointF a = fieldToCanvas({150.0, 200.0});
    const QPointF b = fieldToCanvas({150.0, 350.0});
    const QPointF c = fieldToCanvas({300.0, 350.0});
    const QPointF d = fieldToCanvas({300.0, 200.0});

    const QRectF topArc = QRectF(
        fieldToCanvas({150.0, 275.0}),
        fieldToCanvas({300.0, 425.0})
    ).normalized();
    const QRectF bottomArc = QRectF(
        fieldToCanvas({150.0, 125.0}),
        fieldToCanvas({300.0, 275.0})
    ).normalized();

    QPainterPath path;
    path.moveTo(a);
    path.lineTo(b);
    path.arcTo(topArc, 180.0, -180.0);
    path.lineTo(d);
    path.arcTo(bottomArc, 0.0, -180.0);
    path.lineTo(a);

    painter.save();
    QPen pen(QColor("#111827"), kTrackWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(path);

    QPen markerPen(QColor("#ef4444"), 2.0);
    painter.setPen(markerPen);
    painter.setBrush(QColor("#fff"));
    painter.drawEllipse(a, 5, 5);
    painter.drawEllipse(b, 5, 5);
    painter.drawEllipse(c, 5, 5);
    painter.drawEllipse(d, 5, 5);

    painter.setFont(QFont("Microsoft YaHei", 10, QFont::Bold));
    painter.drawText(a + QPointF(-18, 18), "A");
    painter.drawText(b + QPointF(-18, -8), "B");
    painter.drawText(c + QPointF(6, -8), "C");
    painter.drawText(d + QPointF(6, 18), "D");
    painter.restore();
}

void FieldMapWidget::drawLandingPad(QPainter &painter)
{
    const QPointF center = fieldToCanvas({gcs::kLandingPadCenterXcm, gcs::kLandingPadCenterYcm});
    const QRectF outer = QRectF(
        fieldToCanvas({gcs::kLandingPadCenterXcm - gcs::kLandingPadOuterDiameterCm * 0.5,
                       gcs::kLandingPadCenterYcm + gcs::kLandingPadOuterDiameterCm * 0.5}),
        fieldToCanvas({gcs::kLandingPadCenterXcm + gcs::kLandingPadOuterDiameterCm * 0.5,
                       gcs::kLandingPadCenterYcm - gcs::kLandingPadOuterDiameterCm * 0.5})
    ).normalized();
    const QRectF inner = QRectF(
        fieldToCanvas({gcs::kLandingPadCenterXcm - gcs::kLandingPadInnerDiameterCm * 0.5,
                       gcs::kLandingPadCenterYcm + gcs::kLandingPadInnerDiameterCm * 0.5}),
        fieldToCanvas({gcs::kLandingPadCenterXcm + gcs::kLandingPadInnerDiameterCm * 0.5,
                       gcs::kLandingPadCenterYcm - gcs::kLandingPadInnerDiameterCm * 0.5})
    ).normalized();

    painter.save();
    painter.setPen(QPen(QColor("#111827"), 2.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(outer);
    painter.drawEllipse(inner);
    painter.drawLine(QPointF(center.x() - 24, center.y()), QPointF(center.x() + 24, center.y()));
    painter.drawLine(QPointF(center.x(), center.y() - 24), QPointF(center.x(), center.y() + 24));
    painter.setPen(QColor("#111827"));
    painter.setFont(QFont("Microsoft YaHei", 11, QFont::Bold));
    painter.drawText(center + QPointF(10, -8), "H");
    painter.restore();
}

void FieldMapWidget::drawTrail(QPainter &painter, const QVector<QPointF> &pointsCm, const QColor &color, qreal width)
{
    if (pointsCm.isEmpty()) {
        return;
    }

    painter.save();
    painter.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    for (int i = 1; i < pointsCm.size(); ++i) {
        painter.drawLine(fieldToCanvas(pointsCm[i - 1]), fieldToCanvas(pointsCm[i]));
    }
    for (const QPointF &p : pointsCm) {
        painter.drawEllipse(fieldToCanvas(p), 2.8, 2.8);
    }
    painter.restore();
}

void FieldMapWidget::drawVehicleGlyph(QPainter &painter, const QPointF &center, const QColor &color, const QString &label, double yawDeg, bool filledCircle)
{
    painter.save();
    painter.translate(center);
    painter.rotate(-yawDeg);
    painter.setPen(QPen(QColor("#111827"), 1.6));
    painter.setBrush(filledCircle ? color : Qt::white);
    if (filledCircle) {
        painter.drawEllipse(QPointF(0, 0), 11, 11);
    } else {
        painter.drawRoundedRect(QRectF(-11, -9, 22, 18), 3, 3);
    }
    painter.setPen(QPen(QColor("#111827"), 1.4));
    painter.drawLine(QPointF(0, 0), QPointF(16, 0));
    painter.drawLine(QPointF(11, -4), QPointF(16, 0));
    painter.drawLine(QPointF(11, 4), QPointF(16, 0));
    painter.resetTransform();
    painter.setPen(QColor("#111827"));
    painter.setFont(QFont("Microsoft YaHei", 9, QFont::Bold));
    painter.drawText(center + QPointF(14, -12), label);
    painter.restore();
}

void FieldMapWidget::drawPointLabel(QPainter &painter, const QPointF &center, const QString &text)
{
    painter.save();
    painter.setPen(QColor("#111827"));
    painter.setFont(QFont("Microsoft YaHei", 8));
    painter.drawText(center + QPointF(10, 14), text);
    painter.restore();
}

void FieldMapWidget::drawMarkers(QPainter &painter)
{
    const gcs::Pose2D ugvPose = snapshot_.ugv.valid ? snapshot_.ugv.pose : gcs::trackPoseFromDistance(snapshot_.ugv.sCm);
    const QPointF ugvPoint = fieldToCanvas({ugvPose.xCm, ugvPose.yCm});
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#2563eb"));
    painter.drawEllipse(ugvPoint, 8, 8);
    painter.setPen(QPen(QColor("#1d4ed8"), 2.0));
    painter.setBrush(QColor("#eff6ff"));
    painter.drawRoundedRect(QRectF(ugvPoint.x() - 17, ugvPoint.y() - 13, 34, 26), 4, 4);
    painter.drawLine(QPointF(ugvPoint.x() - 10, ugvPoint.y()), QPointF(ugvPoint.x() + 10, ugvPoint.y()));
    painter.drawLine(QPointF(ugvPoint.x(), ugvPoint.y() - 10), QPointF(ugvPoint.x(), ugvPoint.y() + 10));
    painter.setPen(QColor("#111827"));
    painter.setFont(QFont("Microsoft YaHei", 9, QFont::Bold));
    painter.drawText(ugvPoint + QPointF(18, -14), QString("UGV  S=%1 cm").arg(snapshot_.ugv.sCm, 0, 'f', 1));
    painter.drawText(ugvPoint + QPointF(18, 2), QString("v=%1 cm/s").arg(snapshot_.ugv.velocityCmS, 0, 'f', 1));

    if (snapshot_.uav.valid) {
        const QPointF uavPoint = fieldToCanvas({snapshot_.uav.pose.xCm, snapshot_.uav.pose.yCm});
        drawVehicleGlyph(painter, uavPoint, QColor("#dc2626"), "UAV", snapshot_.uav.pose.yawDeg, false);
        drawPointLabel(painter, uavPoint, QString("z=%1 cm").arg(snapshot_.uav.pose.zCm, 0, 'f', 0));

        if (snapshot_.uav.targetLocked) {
            painter.setPen(QPen(QColor("#f59e0b"), 2.0, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(uavPoint, 18, 18);
        }
    }

    const QPointF wp = fieldToCanvas({gcs::kLandingPadCenterXcm, gcs::kLandingPadCenterYcm});
    painter.setPen(QPen(QColor("#16a34a"), 1.5));
    painter.setBrush(QColor(22, 163, 74, 28));
    painter.drawEllipse(wp, 20, 20);

    if (snapshot_.phase == gcs::MissionPhase::Emergency) {
        painter.setPen(QColor("#b91c1c"));
        painter.setFont(QFont("Microsoft YaHei", 14, QFont::Bold));
        painter.drawText(fieldRect().adjusted(12, 12, -12, -12), Qt::AlignTop | Qt::AlignRight, "EMERGENCY");
    }
    painter.restore();
}
