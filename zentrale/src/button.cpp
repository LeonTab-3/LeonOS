#include "button.h"

#include "glass.h"
#include "motion.h"
#include "theme.h"

#include <QKeyEvent>
#include <QPainter>

namespace {
constexpr double hoverLift = 0.10;
constexpr double pressedLift = 0.05;
}

Button::Button(const QString &title, QWidget *parent)
    : QPushButton(title, parent)
{
    setFocusPolicy(Qt::TabFocus);
    setCursor(Qt::PointingHandCursor);
    m_glow.setStartValue(0.0);
    m_glow.setEndValue(0.0);
    connect(&m_glow, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

double Button::glow() const
{
    return m_glow.currentValue().toDouble();
}

double Button::radius() const
{
    return height() / 2.0;
}

void Button::paintPill(QPainter &painter, double rest) const
{
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::instance().lift(rest + (isDown() ? pressedLift : hoverLift * glow())));
    painter.drawRoundedRect(rect(), radius(), radius());
    glass::edge(painter, rect(), radius(), rest > 0 ? 0.5 + 0.5 * glow() : glow());
}

void Button::paintFocus(QPainter &painter, const QColor &ring) const
{
    if (hasFocus()) {
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(ring, 2));
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), radius() - 1, radius() - 1);
    }
}

void Button::fade()
{
    m_glow.stop();
    m_glow.setStartValue(glow());
    m_glow.setEndValue(underMouse() || hasFocus() ? 1.0 : 0.0);
    m_glow.setDuration(motion::duration(motion::fast));
    m_glow.start();
}

void Button::enterEvent(QEnterEvent *event)
{
    QPushButton::enterEvent(event);
    fade();
}

void Button::leaveEvent(QEvent *event)
{
    QPushButton::leaveEvent(event);
    fade();
}

void Button::focusInEvent(QFocusEvent *event)
{
    QPushButton::focusInEvent(event);
    fade();
}

void Button::focusOutEvent(QFocusEvent *event)
{
    QPushButton::focusOutEvent(event);
    fade();
}

void Button::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        click();
        break;
    case Qt::Key_Down:
    case Qt::Key_Right:
        focusNextPrevChild(true);
        break;
    case Qt::Key_Up:
    case Qt::Key_Left:
        focusNextPrevChild(false);
        break;
    default:
        QPushButton::keyPressEvent(event);
    }
}
