#include "icons.h"

#include "bubble.h"

#include <QPainter>
#include <QPainterPath>

namespace {
constexpr double grid = 24;
constexpr double strokeWidth = 1.8;

void line(QPainterPath &path, std::initializer_list<QPointF> points)
{
    auto point = points.begin();
    path.moveTo(*point);
    while (++point != points.end()) {
        path.lineTo(*point);
    }
}

QPainterPath outline(Icon icon)
{
    QPainterPath path;
    switch (icon) {
    case Icon::Search:
        path.addEllipse(QPointF(10.5, 10.5), 6, 6);
        line(path, {{15, 15}, {19.5, 19.5}});
        break;
    case Icon::Install:
        line(path, {{12, 4}, {12, 14.5}});
        line(path, {{7.5, 10}, {12, 14.5}, {16.5, 10}});
        path.moveTo(4.5, 15.5);
        path.arcTo(QRectF(4.5, 14, 6, 6), 180, 90);
        path.lineTo(16.5, 20);
        path.arcTo(QRectF(13.5, 14, 6, 6), 270, 90);
        path.lineTo(19.5, 15.5);
        break;
    case Icon::Lock:
        path.addRoundedRect(QRectF(5, 10.5, 14, 9.5), 3, 3);
        path.moveTo(8, 10.5);
        path.lineTo(8, 8);
        path.arcTo(QRectF(8, 4, 8, 8), 180, -180);
        path.lineTo(16, 10.5);
        break;
    case Icon::Power:
        path.arcMoveTo(QRectF(4.5, 5, 15, 15), 125);
        path.arcTo(QRectF(4.5, 5, 15, 15), 125, 290);
        line(path, {{12, 3.5}, {12, 11.5}});
        break;
    case Icon::Plus:
        line(path, {{12, 4}, {12, 20}});
        line(path, {{4, 12}, {20, 12}});
        break;
    }
    return path;
}
}

void drawIcon(QPainter &painter, Icon icon, const QRectF &area, const QColor &color)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(area.topLeft());
    painter.scale(area.width() / grid, area.height() / grid);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(color, strokeWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(outline(icon));
    painter.restore();
}

void drawMark(QPainter &painter, const QRectF &area, const QColor &stroke)
{
    // Dieselben Maße wie in assets/generate.py
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(area.topLeft());
    painter.scale(area.width() / grid, area.height() / grid);
    QPainterPath letter(QPointF(5.5, 4.5));
    letter.lineTo(5.5, 14.5);
    letter.quadTo(5.5, 19.5, 10.5, 19.5);
    letter.lineTo(19, 19.5);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(stroke, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(letter);
    paintBubble(painter, QRectF(11.5, 3, 10, 10), 0.55, 0.6, 1);
    painter.restore();
}
