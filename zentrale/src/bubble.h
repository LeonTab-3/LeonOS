#pragma once

#include <QRectF>
#include <QVariantAnimation>

class QPainter;
class QWidget;

// Schillernde Blase, bis zur angegebenen Höhe (0 bis 1) mit leuchtender Flüssigkeit gefüllt.
void paintBubble(QPainter &painter, const QRectF &area, double level, double phase, double glow = 0);

// Füllstand, der weich zum neuen Wert schwappt und danach zur Ruhe kommt
class Level
{
public:
    explicit Level(QWidget *owner);
    void set(double level);
    double value() const;
    double phase() const;

private:
    QVariantAnimation *m_motion;
};
