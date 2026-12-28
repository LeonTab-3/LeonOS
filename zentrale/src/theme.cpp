#include "theme.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

namespace {
QString rgb(const QColor &color)
{
    return QStringLiteral("%1,%2,%3").arg(color.red()).arg(color.green()).arg(color.blue());
}
}

Theme::Theme()
{
    const QString saved = QSettings().value(QStringLiteral("farbe")).toString();
    for (int index = 0; index < palettes().size(); ++index) {
        if (palettes()[index].name == saved) {
            m_index = index;
        }
    }
}

Theme &Theme::instance()
{
    static Theme theme;
    return theme;
}

const QList<Palette> &Theme::palettes()
{
    static const QList<Palette> all = {
        {QStringLiteral("BERNSTEIN"), QColor(0xffe2b0), QColor(0xf2a33a), QColor(0xe0562b), QColor(0x0d0a10)},
        {QStringLiteral("GIFTGRÜN"), QColor(0xd6ffd0), QColor(0x4fdc5b), QColor(0xe8d44a), QColor(0x060d08)},
        {QStringLiteral("ALARMROT"), QColor(0xffd9d2), QColor(0xff4a3d), QColor(0xffb02e), QColor(0x100607)},
        {QStringLiteral("NACHTVIOLETT"), QColor(0xeadcff), QColor(0xa877ff), QColor(0xff5c9a), QColor(0x0a0713)},
    };
    return all;
}

const Palette &Theme::palette() const
{
    return palettes()[m_index];
}

QColor Theme::faded(double strength) const
{
    QColor color = palette().accent;
    color.setAlphaF(float(strength));
    return color;
}

void Theme::next()
{
    m_index = (m_index + 1) % palettes().size();
    QSettings().setValue(QStringLiteral("farbe"), palette().name);
    Q_EMIT changed();
}

QString Theme::terminalScheme() const
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(folder);
    const QString path = QStringLiteral("%1/farbe-%2.colorscheme").arg(folder).arg(m_index);

    const Palette &colors = palette();
    const QList<QColor> ansi = {
        QColor(0x2a2430), QColor(0xe5534b), QColor(0x6fcf72), QColor(0xe8c04a),
        QColor(0x6aa5f0), QColor(0xc58af0), QColor(0x5fcfcf), QColor(0xd8d2c8),
    };
    QSettings scheme(path, QSettings::IniFormat);
    scheme.setValue(QStringLiteral("General/Description"), colors.name);
    const auto write = [&scheme](const QString &group, const QColor &color) {
        scheme.setValue(group + QStringLiteral("/Color"), rgb(color).split(QLatin1Char(',')));
    };
    write(QStringLiteral("Background"), colors.background);
    write(QStringLiteral("BackgroundIntense"), colors.background.lighter(160));
    write(QStringLiteral("Foreground"), colors.bright);
    write(QStringLiteral("ForegroundIntense"), colors.accent);
    for (int index = 0; index < ansi.size(); ++index) {
        write(QStringLiteral("Color%1").arg(index), ansi[index]);
        write(QStringLiteral("Color%1Intense").arg(index), ansi[index].lighter(125));
    }
    scheme.sync();
    return path;
}

QFont Theme::font(double size, bool bold)
{
    QFont font(QStringLiteral("JetBrains Mono"));
    font.setStyleHint(QFont::Monospace);
    font.setPointSizeF(size);
    font.setBold(bold);
    return font;
}
