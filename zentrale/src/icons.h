#pragma once

#include <QColor>
#include <QRectF>

class QPainter;

enum class Icon { Search, Install, Lock, Power, Plus };

// Zeichnet ein Symbol im gemeinsamen Raster von 24 Einheiten.
void drawIcon(QPainter &painter, Icon icon, const QRectF &area, const QColor &color);

// Das LeonOS-Zeichen: ein weiches L, über dessen Fuß eine Blase schwebt.
void drawMark(QPainter &painter, const QRectF &area, const QColor &stroke);
