#pragma once

#include <QApplication>
#include <QStyle>

// Gemeinsame Dauer aller Bewegungen in Millisekunden
namespace motion {
constexpr int fast = 120;
constexpr int normal = 180;
constexpr int slow = 520;

// Wer Animationen in den Systemeinstellungen abschaltet, bekommt auch hier keine.
inline bool reduced()
{
    return QApplication::style()->styleHint(QStyle::SH_Widget_Animation_Duration) <= 0;
}

inline int duration(int milliseconds)
{
    return reduced() ? 0 : milliseconds;
}
}
