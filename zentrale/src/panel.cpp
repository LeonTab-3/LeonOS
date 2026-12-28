#include "panel.h"

#include "theme.h"

#include <QPainter>
#include <QPainterPath>

namespace {
constexpr int titleHeight = 30;
constexpr int padding = 14;
constexpr int corner = 18;
}

Panel::Panel(const QString &title, QWidget *parent)
    : QWidget(parent)
    , m_title(title)
{
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void Panel::setNote(const QString &note)
{
    m_note = note;
    update();
}

QRect Panel::contentRect() const
{
    return rect().adjusted(padding, titleHeight + 8, -padding, -padding);
}

void Panel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const Theme &theme = Theme::instance();
    const QRectF area = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    QPainterPath frame;
    frame.moveTo(area.topLeft());
    frame.lineTo(area.right() - corner, area.top());
    frame.lineTo(area.right(), area.top() + corner);
    frame.lineTo(area.bottomRight());
    frame.lineTo(area.left() + corner, area.bottom());
    frame.lineTo(area.left(), area.bottom() - corner);
    frame.closeSubpath();
    painter.fillPath(frame, theme.faded(0.045));
    painter.setPen(QPen(theme.faded(0.38), 1));
    painter.drawPath(frame);
    painter.fillRect(QRectF(area.left(), area.top(), 4, titleHeight), theme.palette().accent);

    const QRect head(padding, 0, width() - 2 * padding - corner / 2, titleHeight);
    painter.setFont(Theme::font(9, true));
    painter.setPen(theme.palette().accent);
    painter.drawText(head, Qt::AlignVCenter | Qt::AlignLeft, m_title);
    painter.setFont(Theme::font(9));
    painter.setPen(theme.palette().bright);
    painter.drawText(head, Qt::AlignVCenter | Qt::AlignRight, m_note);
    paintContent(painter);
}

void Panel::paintContent(QPainter &) {}
