#include "pulse.h"

#include "motion.h"
#include "theme.h"

#include <QPainter>
#include <QTimerEvent>
#include <QWindow>

#include <algorithm>
#include <cmath>

namespace {
constexpr int frameInterval = 60;
constexpr int pitch = 7;
constexpr double smallest = 1;
constexpr double growth = 5;
constexpr int blades = 4;
constexpr double sharpness = 0.95;
constexpr double tilt = 0.3;
constexpr double calmStep = 0.05;
constexpr double busyStep = 0.4;
constexpr double inertia = 0.12;
constexpr int shortestHeight = 96;
}

Pulse::Pulse(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAccessibleName(QStringLiteral("Puls"));
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void Pulse::setLoad(double load)
{
    m_load = std::clamp(load, 0.0, 1.0);
    setAccessibleDescription(QStringLiteral("Auslastung %1 Prozent").arg(qRound(m_load * 100)));
    if (!m_timer.isActive()) {
        m_shown = m_load;
        update();
    }
}

void Pulse::setSaving(bool saving)
{
    if (saving != m_saving) {
        m_saving = saving;
        schedule();
    }
}

void Pulse::schedule()
{
    if (isVisible() && !m_saving && !motion::reduced()) {
        m_timer.start(frameInterval, this);
    } else {
        m_timer.stop();
    }
}

void Pulse::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    schedule();
}

void Pulse::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    schedule();
}

void Pulse::timerEvent(QTimerEvent *event)
{
    if (event->timerId() != m_timer.timerId()) {
        QWidget::timerEvent(event);
        return;
    }
    const QWindow *surface = window()->windowHandle();
    if (surface && !surface->isExposed()) {
        return;
    }
    m_shown += (m_load - m_shown) * inertia;
    m_phase += calmStep + busyStep * m_shown;
    update();
}

void Pulse::paintEvent(QPaintEvent *)
{
    if (height() < shortestHeight) {
        return;
    }
    QPainter painter(this);
    const double strength = 0.35 + 0.65 * std::sqrt(m_shown);
    const QPointF source(width() * 0.5, height() * 0.5);
    const double reach = std::max(width(), height()) * 0.62;
    // Derselbe Wurfstern wie im Hintergrund. Unter Last laufen die Klingen schneller nach außen.
    for (int y = pitch / 2; y < height(); y += pitch) {
        for (int x = pitch / 2; x < width(); x += pitch) {
            const double across = x - source.x();
            const double down = y - source.y();
            const double turn = (std::atan2(down, across) - tilt) * blades / (2 * M_PI);
            const double valley = 1 - std::abs((turn - std::floor(turn)) * 2 - 1);
            const double distance = std::hypot(across, down) * (1 + sharpness * valley);
            const double wave = 0.5 + 0.5 * std::sin(distance / 9 - m_phase);
            const double falloff = std::exp(-std::pow(distance / reach, 2));
            const double value = std::pow(wave, 2.2) * falloff * strength;
            const double size = std::round(smallest + growth * value);
            painter.fillRect(QRectF(x - std::floor(size / 2), y - std::floor(size / 2), size, size),
                             Theme::instance().heat(0.12 + 0.88 * value));
        }
    }
}
