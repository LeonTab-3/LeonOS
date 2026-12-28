#pragma once

#include <QColor>
#include <QImage>
#include <QMarginsF>
#include <QPainterPath>
#include <QRectF>

// Reine Zeichenarbeit ohne KWin, damit sie sich einzeln testen lässt
namespace drawing {
// Schatten eines Fensters: das Bild, der gedehnte Bereich darin und wie weit es übersteht
struct Shadow {
    QImage image;
    QRectF stretch;
    QMarginsF padding;
};

// Eckenradien im Uhrzeigersinn, angefangen oben links
struct Corners {
    double topLeft = 0;
    double topRight = 0;
    double bottomRight = 0;
    double bottomLeft = 0;
    bool operator==(const Corners &other) const = default;
};

enum class Glyph {
    None,
    Menu,
    AllDesktops,
    Minimize,
    Maximize,
    Restore,
    Close,
    Help,
    Shade,
    Below,
    Above,
};

QPainterPath rounded(const QRectF &area, const Corners &corners);

// Innen bleibt der Schatten leer, sonst schiene er durch das Glas des Fensters.
Shadow shadow(double radius, double strength);

// Zeichen eines Knopfs im Feld 12 × 12
QPainterPath glyph(Glyph kind);

QColor mixed(const QColor &from, const QColor &to, double share);
}
