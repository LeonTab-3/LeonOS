#include "section.h"

#include "theme.h"

#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

namespace {
constexpr int margin = 20;
constexpr int titleHeight = 20;
constexpr int gap = 10;
constexpr int bottom = 18;
constexpr int top = 16;
}

Section::Section(const QString &title, QWidget *parent)
    : QWidget(parent)
    , m_title(title)
{
    setAccessibleName(title);
    setMouseTracking(true);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void Section::setDetail(const QString &detail)
{
    m_detail = detail;
    setAccessibleDescription(detail);
    update();
}

QRect Section::contentRect() const
{
    return rect().adjusted(margin, top + titleHeight + gap, -margin, -bottom);
}

QString Section::describe(const QPoint &) const
{
    return {};
}

void Section::mouseMoveEvent(QMouseEvent *event)
{
    QToolTip::showText(event->globalPosition().toPoint(), describe(event->position().toPoint()), this);
}

void Section::leaveEvent(QEvent *event)
{
    QToolTip::hideText();
    QWidget::leaveEvent(event);
}

void Section::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const Palette &colors = Theme::instance().palette();
    const QRect head(margin, top, width() - 2 * margin, titleHeight);
    painter.setFont(Theme::font(13, QFont::DemiBold));
    painter.setPen(colors.text);
    painter.drawText(head, Qt::AlignVCenter | Qt::AlignLeft, m_title);
    painter.setFont(Theme::font(13));
    painter.setPen(colors.muted);
    painter.drawText(head, Qt::AlignVCenter | Qt::AlignRight, m_detail);
    painter.fillRect(0, height() - 1, width(), 1, Theme::instance().line());
    paintContent(painter);
}
