#include "reveal.h"

#include "motion.h"
#include "theme.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace {
constexpr double rim = 5;
}

Reveal::Reveal(const QPixmap &previous, const QPointF &origin, QWidget *parent)
    : QWidget(parent)
    , m_previous(previous)
    , m_origin(origin)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setGeometry(parent->rect());
    m_progress.setDuration(motion::slow);
    m_progress.setEasingCurve(QEasingCurve::InOutCubic);
    m_progress.setStartValue(0.0);
    m_progress.setEndValue(1.0);
    connect(&m_progress, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    connect(&m_progress, &QVariantAnimation::finished, this, &QObject::deleteLater);
    show();
    raise();
    m_progress.start();
}

void Reveal::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const double reach = std::hypot(std::max(m_origin.x(), width() - m_origin.x()), std::max(m_origin.y(), height() - m_origin.y()));
    const double radius = m_progress.currentValue().toDouble() * (reach + rim);
    QPainterPath outside;
    outside.addRect(rect());
    QPainterPath hole;
    hole.addEllipse(m_origin, radius, radius);
    painter.setClipPath(outside.subtracted(hole));
    painter.drawPixmap(0, 0, m_previous);
    painter.setClipping(false);

    const QList<QColor> &hues = Theme::instance().palette().ramp;
    QConicalGradient film(m_origin, 90);
    for (int step = 0; step <= 6; ++step) {
        film.setColorAt(step / 6.0, hues[step % hues.size()]);
    }
    film.setColorAt(1, hues.first());
    painter.setPen(QPen(film, rim));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(m_origin, radius, radius);
}
