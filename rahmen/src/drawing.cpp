#include "drawing.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double reach = 52;
constexpr double drop = 14;
// Mittelstück, das KWin auf die Fensterbreite dehnt
constexpr int core = 2;

// Abstand eines Punkts zum Rand eines runden Rechtecks, innen negativ
double distanceTo(const QPointF &point, const QRectF &area, double radius)
{
    const QPointF away = point - area.center();
    const double x = std::abs(away.x()) - area.width() / 2 + radius;
    const double y = std::abs(away.y()) - area.height() / 2 + radius;
    return std::hypot(std::max(x, 0.0), std::max(y, 0.0)) + std::min(std::max(x, y), 0.0) - radius;
}

// Weich auslaufende Deckkraft: 1 am Rand des Fensters, 0 in der Entfernung width
double falloff(double distance, double width)
{
    const double share = std::clamp(1 - distance / width, 0.0, 1.0);
    return share * share * share;
}
}

QPainterPath drawing::rounded(const QRectF &area, const Corners &corners)
{
    const auto corner = [](QPainterPath &path, const QPointF &at, double radius, int start) {
        if (radius <= 0) {
            path.lineTo(at);
            return;
        }
        const QPointF inward(start == 180 || start == 270 ? 0 : -2 * radius, start == 180 || start == 90 ? 0 : -2 * radius);
        path.arcTo(QRectF(at + inward, QSizeF(2 * radius, 2 * radius)), start, -90);
    };
    QPainterPath path;
    path.moveTo(area.left(), area.top() + corners.topLeft);
    corner(path, area.topLeft(), corners.topLeft, 180);
    corner(path, area.topRight(), corners.topRight, 90);
    corner(path, area.bottomRight(), corners.bottomRight, 0);
    corner(path, area.bottomLeft(), corners.bottomLeft, 270);
    path.closeSubpath();
    return path;
}

drawing::Shadow drawing::shadow(double radius, double strength)
{
    const QMarginsF padding(reach, reach - drop, reach, reach + drop);
    const double body = 2 * std::ceil(radius + drop) + core;
    const QRectF window(padding.left(), padding.top(), body, body);
    QImage image(QSizeF(window.width() + padding.left() + padding.right(), window.height() + padding.top() + padding.bottom()).toSize(),
                 QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < image.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QPointF point(x + 0.5, y + 0.5);
            // Ein weiter, tiefer Schatten und ein enger direkt an der Kante
            const double wide = falloff(distanceTo(point, window.translated(0, drop), radius), reach);
            const double close = falloff(distanceTo(point, window, radius), reach / 5);
            const double outside = std::clamp(distanceTo(point, window, radius) + 0.5, 0.0, 1.0);
            const double alpha = strength * std::min(1.0, 0.72 * wide + 0.34 * close) * outside;
            line[x] = qRgba(0, 0, 0, int(std::lround(alpha * 255)));
        }
    }
    const QPointF middle = window.center();
    return {image, QRectF(middle.x() - core / 2.0, middle.y() - core / 2.0, core, core), padding};
}

QPainterPath drawing::glyph(Glyph kind)
{
    QPainterPath path;
    const auto line = [&path](double x1, double y1, double x2, double y2) {
        path.moveTo(x1, y1);
        path.lineTo(x2, y2);
    };
    const auto chevron = [&path](double y, double height) {
        path.moveTo(3, y);
        path.lineTo(6, y + height);
        path.lineTo(9, y);
    };
    switch (kind) {
    case Glyph::None:
        break;
    case Glyph::Menu:
        line(2.5, 4, 9.5, 4);
        line(2.5, 8, 9.5, 8);
        break;
    case Glyph::AllDesktops:
        path.addEllipse(QPointF(6, 6), 2.2, 2.2);
        break;
    case Glyph::Minimize:
        line(3, 6, 9, 6);
        break;
    case Glyph::Maximize:
        path.addRoundedRect(QRectF(3, 3, 6, 6), 1.6, 1.6);
        break;
    case Glyph::Restore:
        path.addRoundedRect(QRectF(2.4, 4.4, 5.2, 5.2), 1.4, 1.4);
        path.moveTo(5, 2.4);
        path.lineTo(8.2, 2.4);
        path.quadTo(9.6, 2.4, 9.6, 3.8);
        path.lineTo(9.6, 7);
        break;
    case Glyph::Close:
        line(3.3, 3.3, 8.7, 8.7);
        line(8.7, 3.3, 3.3, 8.7);
        break;
    case Glyph::Help:
        path.moveTo(4, 4.4);
        path.cubicTo(4, 1.8, 8, 1.8, 8, 4.4);
        path.cubicTo(8, 6, 6, 6, 6, 7.4);
        line(6, 9.6, 6, 9.7);
        break;
    case Glyph::Shade:
        line(3, 3, 9, 3);
        chevron(8.6, -3);
        break;
    case Glyph::Below:
        chevron(3, 3);
        chevron(6.2, 3);
        break;
    case Glyph::Above:
        chevron(9, -3);
        chevron(5.8, -3);
        break;
    }
    return path;
}

QColor drawing::mixed(const QColor &from, const QColor &to, double share)
{
    const auto blend = [share](float a, float b) { return float(a + (b - a) * share); };
    return QColor::fromRgbF(blend(from.redF(), to.redF()), blend(from.greenF(), to.greenF()), blend(from.blueF(), to.blueF()), blend(from.alphaF(), to.alphaF()));
}
