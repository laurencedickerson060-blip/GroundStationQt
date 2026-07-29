#pragma once

#include <QWidget>
#include "TelemetryTypes.h"

class FieldMapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FieldMapWidget(QWidget *parent = nullptr);

    void setSnapshot(const gcs::FieldSnapshot &snapshot);
    gcs::FieldSnapshot snapshot() const;

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize minimumSizeHint() const override;

private:
    QRectF fieldRect() const;
    QPointF fieldToCanvas(const QPointF &pointCm) const;
    void drawField(QPainter &painter);
    void drawTrack(QPainter &painter);
    void drawLandingPad(QPainter &painter);
    void drawMarkers(QPainter &painter);
    void drawTrail(QPainter &painter, const QVector<QPointF> &pointsCm, const QColor &color, qreal width);
    void drawVehicleGlyph(QPainter &painter, const QPointF &center, const QColor &color, const QString &label, double yawDeg, bool filledCircle);
    void drawPointLabel(QPainter &painter, const QPointF &center, const QString &text);

    gcs::FieldSnapshot snapshot_;
};

