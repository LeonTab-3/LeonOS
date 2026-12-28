#pragma once

#include <QColor>
#include <QFont>
#include <QList>
#include <QObject>
#include <QString>

struct Palette {
    QString name;
    QColor bright;
    QColor accent;
    QColor alert;
    QColor background;
};

// Die aktuelle Farbwelt der Zentrale. Die Wahl wird gespeichert.
class Theme : public QObject
{
    Q_OBJECT

public:
    static Theme &instance();
    static const QList<Palette> &palettes();

    const Palette &palette() const;
    QColor faded(double strength) const;
    void next();
    // Schreibt das passende Farbschema für die Terminals und liefert dessen Pfad.
    QString terminalScheme() const;

    static QFont font(double size, bool bold = false);

Q_SIGNALS:
    void changed();

private:
    Theme();
    int m_index = 0;
};
