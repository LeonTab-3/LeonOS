#pragma once

#include <QImage>
#include <QPixmap>
#include <QWidget>

class QPainter;

// Schwebende Glasflächen über dem Hintergrund. Alles Ruhende wird einmal in ein
// Bild gemalt, danach kostet das Glas nichts mehr.
namespace glass {
constexpr int cardRadius = 24;

// Tönung des Glases. Unter viel Text ist es dunkler.
constexpr double clear = 0.52;
constexpr double deep = 0.78;

// Macht ein Widget zur Glasfläche. Radius 0 heißt: Enden rund wie bei einer Kapsel.
void mark(QWidget *widget, int radius = cardRadius, double tint = clear);
int radiusOf(const QWidget *widget);
bool isMarked(const QWidget *widget);

// Weichzeichnen durch schrittweises Verkleinern und Vergrößern
QImage soften(const QImage &image, int steps);

// Feine Lichtkante, oben hell und unten fast unsichtbar
void edge(QPainter &painter, const QRectF &area, double radius, double strength = 1);
}

// Hintergrundbild der gewählten Farbwelt mit allen Glasflächen eines Fensters
class Scene
{
public:
    void render(const QWidget *window);
    void invalidateBackground();
    const QPixmap &pixmap() const;
    // Nur das Hintergrundbild, für den Auftritt beim Start
    QPixmap background() const;

private:
    void loadBackground(QSize pixels, QSize screen);

    QImage m_sharp;
    QImage m_soft;
    QPixmap m_scene;
    double m_ratio = 1;
};
