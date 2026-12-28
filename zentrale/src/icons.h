#pragma once

#include <QColor>
#include <QRectF>

class QPainter;

enum class Icon { Search, Install, Files, Web, Store, Games, Boost, Update, Settings, Lock, Power };

// Zeichnet ein Symbol im gemeinsamen Raster von 24 Einheiten.
void drawIcon(QPainter &painter, Icon icon, const QRectF &area, const QColor &color);

// Das LeonOS-Zeichen: ein L, in dessen Ecke der Cursor steht.
void drawMark(QPainter &painter, const QRectF &area, const QColor &stroke, const QColor &cursor);
