#include "bubble.h"

#include "motion.h"
#include "theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr double waveHeight = 0.045;
constexpr double smallestStep = 0.004;

QColor faded(QColor color, double strength)
{
    color.setAlphaF(float(strength));
    return color;
}

// Lichtfleck, der nach allen Seiten weich ausläuft
void paintGloss(QPainter &painter, const QPointF &center, double width, double height, double strength)
{
    QRadialGradient light(QPointF(), 1);
    light.setColorAt(0, faded(Qt::white, strength));
    light.setColorAt(0.45, faded(Qt::white, strength * 0.45));
    light.setColorAt(1, faded(Qt::white, 0));
    painter.save();
    painter.translate(center);
    painter.scale(width, height);
    painter.setBrush(light);
    painter.drawEllipse(QPointF(), 1, 1);
    painter.restore();
}

QPainterPath liquid(const QRectF &area, double level, double phase)
{
    const double surface = area.bottom() - level * area.height();
    // Fast leer oder fast voll bleibt kaum Platz für Wellen.
    const double height = area.height() * waveHeight * std::sin(std::numbers::pi * std::clamp(level, 0.0, 1.0));
    QPainterPath path(area.bottomLeft());
    for (int step = 0; step <= 40; ++step) {
        const double share = step / 40.0;
        path.lineTo(area.left() + share * area.width(), surface + height * std::sin(share * 5.2 + phase));
    }
    path.lineTo(area.bottomRight());
    path.closeSubpath();
    return path;
}
}

void paintBubble(QPainter &painter, const QRectF &area, double level, double phase, double glow)
{
    const Theme &theme = Theme::instance();
    const QList<QColor> &hues = theme.palette().ramp;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    const QPointF center = area.center();
    const double radius = area.width() / 2;
    QPainterPath ball;
    ball.addEllipse(area);

    // Glaskörper: in der Mitte klar, zum Rand hin farbig
    QRadialGradient body(center, radius);
    body.setColorAt(0, faded(theme.palette().background, 0.25));
    body.setColorAt(0.72, faded(hues.first(), 0.05 + 0.10 * glow));
    body.setColorAt(0.94, faded(hues[1], 0.24 + 0.16 * glow));
    body.setColorAt(1, faded(hues.last(), 0.40));
    painter.fillPath(ball, body);

    if (level > 0.001) {
        const QRectF inner = area.adjusted(radius * 0.09, radius * 0.09, -radius * 0.09, -radius * 0.09);
        QPainterPath hollow;
        hollow.addEllipse(inner);
        QLinearGradient depth(inner.topLeft(), inner.bottomLeft());
        depth.setColorAt(0, theme.heat(1));
        depth.setColorAt(0.45, theme.heat(0.5));
        depth.setColorAt(1, theme.heat(0));
        painter.setOpacity(0.35);
        painter.fillPath(liquid(inner, level, phase + 2.4).intersected(hollow), depth);
        painter.setOpacity(0.92);
        painter.fillPath(liquid(inner, level, phase).intersected(hollow), depth);
        painter.setOpacity(1);
    }

    // Schillernder Rand wie bei einer Seifenblase
    QConicalGradient film(center, 70);
    for (int step = 0; step <= 6; ++step) {
        film.setColorAt(step / 6.0, faded(hues[step % hues.size()], step % 2 ? 0.95 : 0.55));
    }
    film.setColorAt(1, faded(hues.first(), 0.55));
    const double line = std::max(1.2, radius * 0.035);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(film, line));
    painter.drawEllipse(area.adjusted(line / 2, line / 2, -line / 2, -line / 2));

    // Lichtreflexe
    painter.setPen(Qt::NoPen);
    painter.translate(center);
    painter.rotate(-38);
    paintGloss(painter, {0, -radius * 0.72}, radius * 0.46, radius * 0.17, 0.85);
    paintGloss(painter, {0, radius * 0.78}, radius * 0.22, radius * 0.06, 0.6);
    painter.restore();
}

Level::Level(QWidget *owner)
    : m_motion(new QVariantAnimation(owner))
{
    // Der Realteil ist der Füllstand, der zweite Wert die Lage der Welle.
    m_motion->setStartValue(QPointF());
    m_motion->setEndValue(QPointF());
    m_motion->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_motion, &QVariantAnimation::valueChanged, owner, qOverload<>(&QWidget::update));
}

void Level::set(double level)
{
    const QPointF from = m_motion->currentValue().toPointF();
    if (std::abs(from.x() - level) < smallestStep) {
        return;
    }
    m_motion->stop();
    m_motion->setStartValue(from);
    m_motion->setEndValue(QPointF(level, from.y() + 2.6));
    m_motion->setDuration(motion::duration(motion::flow));
    m_motion->start();
}

double Level::value() const
{
    return m_motion->currentValue().toPointF().x();
}

double Level::phase() const
{
    return m_motion->currentValue().toPointF().y();
}
