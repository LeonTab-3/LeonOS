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
        {QStringLiteral("Blut"), QColor(0, 0, 0), 0x120b0c, 0xece7e7, 0x9a8f90, 0xff2e3e, 0xffb020,
         {0x1a0507, 0x5c0b14, 0xb31324, 0xff2e3e, 0xfff1ef}},
        {QStringLiteral("Eis"), 0x07090c, 0x0f151a, 0xe6eef2, 0x82929c, 0x8fe3ff, 0xff6b3d,
         {0x0e1b26, 0x123f5c, 0x1f86b0, 0x8fe3ff, 0xffffff}},
        {QStringLiteral("Phosphor"), 0x060a08, 0x0d1612, 0xe2f2e8, 0x7d9688, 0x6df2a0, 0xffb020,
         {0x0b1f15, 0x0f4a2e, 0x1f9a5c, 0x6df2a0, 0xf4fff8}},
        {QStringLiteral("Mono"), 0x08080a, 0x121215, 0xeeeef0, 0x8a8a92, 0xffffff, 0xff5a4f,
         {0x16161a, 0x36363d, 0x6d6d76, 0xb9b9c2, 0xffffff}},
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

QString Theme::terminalScheme() const
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(folder);
    const QString path = QStringLiteral("%1/farbe-%2.colorscheme").arg(folder).arg(m_index);

    const Palette &colors = palette();
    const QList<QColor> ansi = {
        QColor(0x2a1f21), QColor(0xf2706b), QColor(0x7fd99a), QColor(0xe9c46a),
        QColor(0x74a9f7), QColor(0xc49bf2), QColor(0x6cc7d4), QColor(0xd6cdce),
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
    QFont font(QStringLiteral("IBM Plex Mono"));
    font.setStyleHint(QFont::Monospace);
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
