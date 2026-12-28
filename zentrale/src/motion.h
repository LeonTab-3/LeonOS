#pragma once

#include <QSettings>
#include <QStandardPaths>

// Gemeinsame Dauer aller Bewegungen in Millisekunden
namespace motion {
constexpr int fast = 140;
constexpr int normal = 260;
constexpr int slow = 620;
constexpr int flow = 900;

// Wer Animationen in den Systemeinstellungen abschaltet, bekommt auch hier keine.
inline bool reduced()
{
    const QString settings = QStandardPaths::locate(QStandardPaths::GenericConfigLocation, QStringLiteral("kdeglobals"));
    return QSettings(settings, QSettings::IniFormat).value(QStringLiteral("KDE/AnimationDurationFactor"), 1.0).toDouble() <= 0;
}

inline int duration(int milliseconds)
{
    return reduced() ? 0 : milliseconds;
}
}
