#include "icons.h"

#include <QPainter>
#include <QPainterPath>

namespace {
constexpr double grid = 24;
constexpr double strokeWidth = 1.5;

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
        line(path, {{15, 15}, {20, 20}});
        break;
    case Icon::Install:
        line(path, {{12, 4}, {12, 15}});
        line(path, {{7.5, 10.5}, {12, 15}, {16.5, 10.5}});
        line(path, {{4, 15}, {4, 20}, {20, 20}, {20, 15}});
        break;
    case Icon::Files:
        line(path, {{3.5, 19}, {3.5, 5}, {9.5, 5}, {11.5, 8}, {20.5, 8}, {20.5, 19}, {3.5, 19}});
        break;
    case Icon::Web:
        path.addEllipse(QPointF(12, 12), 8, 8);
        path.addEllipse(QPointF(12, 12), 3.5, 8);
        line(path, {{4, 12}, {20, 12}});
        break;
    case Icon::Store:
        for (const QPointF corner : {QPointF(4, 4), QPointF(13.5, 4), QPointF(4, 13.5), QPointF(13.5, 13.5)}) {
            path.addRect(QRectF(corner, QSizeF(6.5, 6.5)));
        }
        break;
    case Icon::Games:
        path.addRoundedRect(QRectF(3, 7, 18, 11), 4, 4);
        line(path, {{8, 10.5}, {8, 14.5}});
        line(path, {{6, 12.5}, {10, 12.5}});
        path.addRect(QRectF(15, 11.5, 1.6, 1.6));
        break;
    case Icon::Boost:
        line(path, {{13.5, 3.5}, {5.5, 13.5}, {11.5, 13.5}, {10.5, 20.5}, {18.5, 10.5}, {12.5, 10.5}, {13.5, 3.5}});
        break;
    case Icon::Update:
        path.arcMoveTo(QRectF(4.5, 4.5, 15, 15), 50);
        path.arcTo(QRectF(4.5, 4.5, 15, 15), 50, 290);
        line(path, {{17.5, 2.8}, {17.5, 7}, {13.2, 7}});
        break;
    case Icon::Settings:
        for (const auto &[y, knob] : {std::pair(6.5, 15.0), std::pair(12.0, 7.0), std::pair(17.5, 13.0)}) {
            line(path, {{4, y}, {knob, y}});
            line(path, {{knob + 3.5, y}, {20, y}});
            path.addRect(QRectF(knob, y - 1.75, 3.5, 3.5));
        }
        break;
    case Icon::Lock:
        path.addRect(QRectF(5, 11, 14, 9));
        path.moveTo(8, 11);
        path.lineTo(8, 8);
        path.arcTo(QRectF(8, 4, 8, 8), 180, -180);
        path.lineTo(16, 11);
        break;
    case Icon::Power:
        path.arcMoveTo(QRectF(4.5, 5, 15, 15), 125);
        path.arcTo(QRectF(4.5, 5, 15, 15), 125, 290);
        line(path, {{12, 3.5}, {12, 11.5}});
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
    painter.setPen(QPen(color, strokeWidth, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    painter.drawPath(outline(icon));
    painter.restore();
}

void drawMark(QPainter &painter, const QRectF &area, const QColor &stroke, const QColor &cursor)
{
    // Dieselben Maße wie in assets/generate.py
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(area.topLeft());
    painter.scale(area.width() / grid, area.height() / grid);
    painter.setPen(Qt::NoPen);
    painter.setBrush(stroke);
    painter.drawPolygon(QPolygonF({{3, 2}, {8, 2}, {8, 17}, {21, 17}, {21, 22}, {3, 22}}));
    painter.fillRect(QRectF(12, 2, 9, 11), cursor);
    painter.restore();
}
