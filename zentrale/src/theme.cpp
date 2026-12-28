#include "theme.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

namespace {
constexpr double lineStrength = 0.16;
// Helles Cyan (Farbe 14) trägt die Akzentfarbe: Eingabezeile und Begrüßung nutzen sie.
constexpr int accentSlot = 6;

QStringList rgb(const QColor &color)
{
    return {QString::number(color.red()), QString::number(color.green()), QString::number(color.blue())};
}
}

Theme::Theme()
{
    const QString saved = QSettings().value(QStringLiteral("farbe")).toString();
    const auto &all = palettes();
    const auto found = std::find_if(all.begin(), all.end(), [&saved](const Palette &entry) { return entry.name == saved; });
    m_index = found == all.end() ? 0 : int(found - all.begin());
}

Theme &Theme::instance()
{
    static Theme theme;
    return theme;
}

const QList<Palette> &Theme::palettes()
{
    static const QList<Palette> all = {
        {QStringLiteral("Aurora"), QStringLiteral("LeonOS"), 0x05070f, 0x111830, 0xeef2ff, 0x9aa6c8, 0x5cc8ff, 0xffb454,
         {0x5cc8ff, 0xa58bff, 0xff7ab8}},
        {QStringLiteral("Blut"), QStringLiteral("LeonOS-Blut"), 0x0a0405, 0x1f1113, 0xf6ecec, 0xb09b9d, 0xff5a64, 0xffb020,
         {0xff5a64, 0xff4f8f, 0xffa24c}},
        {QStringLiteral("Phosphor"), QStringLiteral("LeonOS-Phosphor"), 0x030a07, 0x0f1f18, 0xe6f6ed, 0x8fac9d, 0x5ff0a0, 0xffb020,
         {0x5ff0a0, 0x35c8d0, 0xc4f266}},
        {QStringLiteral("Mono"), QStringLiteral("LeonOS-Mono"), 0x08080a, 0x18181c, 0xf0f0f2, 0x9c9ca6, 0xffffff, 0xff6a5f,
         {0xffffff, 0x8f98ad, 0xd9d2c6}},
    };
    return all;
}

const Palette &Theme::palette() const
{
    return palettes()[m_index];
}

int Theme::index() const
{
    return m_index;
}

void Theme::select(int index)
{
    if (index == m_index || index < 0 || index >= palettes().size()) {
        return;
    }
    Q_EMIT aboutToChange();
    m_index = index;
    QSettings().setValue(QStringLiteral("farbe"), palette().name);
    Q_EMIT changed();
}

QColor Theme::heat(double value) const
{
    const QList<QColor> &ramp = palette().ramp;
    const double position = std::clamp(value, 0.0, 1.0) * double(ramp.size() - 1);
    const int lower = std::min(int(position), int(ramp.size()) - 2);
    return mix(ramp[lower], ramp[lower + 1], position - lower);
}

QColor Theme::mix(const QColor &from, const QColor &to, double share)
{
    const auto blend = [share](int a, int b) { return int(a + (b - a) * share); };
    return {blend(from.red(), to.red()), blend(from.green(), to.green()), blend(from.blue(), to.blue())};
}

QColor Theme::line() const
{
    return mix(palette().background, palette().text, lineStrength);
}

QColor Theme::lift(double strength) const
{
    QColor color = palette().text;
    color.setAlphaF(float(strength));
    return color;
}

QString Theme::wallpaper() const
{
    return QStringLiteral("/usr/share/wallpapers/%1/contents/images/3840x2160.jpg").arg(palette().picture);
}

QString Theme::terminalScheme() const
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(folder);
    const QString path = QStringLiteral("%1/farbe-%2.colorscheme").arg(folder).arg(m_index);

    const Palette &colors = palette();
    const QList<QColor> ansi = {
        QColor(0x1e2740), QColor(0xff7d8a), QColor(0x6fe3b4), QColor(0xffd27a),
        QColor(0x7fb0ff), QColor(0xb9a2ff), QColor(0x62d9f0), QColor(0xd5dcf2),
    };
    QSettings scheme(path, QSettings::IniFormat);
    scheme.setValue(QStringLiteral("General/Description"), colors.name);
    const auto write = [&scheme](const QString &group, const QColor &color) {
        scheme.setValue(group + QStringLiteral("/Color"), rgb(color));
    };
    write(QStringLiteral("Background"), colors.background);
    write(QStringLiteral("BackgroundIntense"), colors.raised);
    write(QStringLiteral("Foreground"), colors.text);
    write(QStringLiteral("ForegroundIntense"), colors.text);
    for (int index = 0; index < ansi.size(); ++index) {
        write(QStringLiteral("Color%1").arg(index), ansi[index]);
        write(QStringLiteral("Color%1Intense").arg(index), index == 0 ? colors.muted : index == accentSlot ? colors.accent : ansi[index].lighter(118));
    }
    scheme.sync();
    return path;
}

QFont Theme::font(int pixels, QFont::Weight weight)
{
    QFont font(QStringLiteral("Manrope"));
    font.setStyleHint(QFont::SansSerif);
    // Ziffern gleicher Breite, sonst zittern laufende Werte.
    font.setFeature("tnum", 1);
    font.setPixelSize(pixels);
    font.setWeight(weight);
    return font;
}

QFont Theme::monospace(double points)
{
    QFont font(QStringLiteral("JetBrains Mono"));
    font.setStyleHint(QFont::Monospace);
    font.setPointSizeF(points);
    return font;
}
