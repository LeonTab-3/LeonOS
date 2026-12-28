#pragma once

#include <QColor>
#include <QFont>
#include <QList>
#include <QObject>
#include <QString>

struct Palette {
    QString name;
    // Ordner des Hintergrundbilds
    QString picture;
    QColor background;
    QColor raised;
    QColor text;
    QColor muted;
    QColor accent;
    QColor alert;
    // Drei Farben der schillernden Haut. Zugleich der Verlauf für Messwerte, von ruhig bis ausgelastet.
    QList<QColor> ramp;
};

// Die aktuelle Farbwelt der Zentrale. Die Wahl wird gespeichert.
class Theme : public QObject
{
    Q_OBJECT

public:
    static Theme &instance();
    static const QList<Palette> &palettes();

    const Palette &palette() const;
    int index() const;
    void select(int index);

    // Farbe für einen Messwert zwischen 0 und 1.
    QColor heat(double value) const;
    QColor line() const;
    // Leichte Aufhellung für Flächen auf dem Glas
    QColor lift(double strength) const;
    QString wallpaper() const;
    static QColor mix(const QColor &from, const QColor &to, double share);
    // Schreibt das passende Farbschema für die Terminals und liefert dessen Pfad.
    QString terminalScheme() const;

    static QFont font(int pixels, QFont::Weight weight = QFont::Normal);
    static QFont monospace(double points);

Q_SIGNALS:
    void aboutToChange();
    void changed();

private:
    Theme();
    int m_index = 0;
};
