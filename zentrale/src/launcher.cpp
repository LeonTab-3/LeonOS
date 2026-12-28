#include "launcher.h"

#include "bubble.h"
#include "glass.h"
#include "motion.h"
#include "theme.h"

#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QIcon>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QStandardPaths>
#include <QVBoxLayout>

#include <algorithm>

namespace {
constexpr int margin = 14;
constexpr int columns = 3;
constexpr int tileHeight = 88;
constexpr int tileRadius = 20;
constexpr int symbolSize = 44;
constexpr int pillHeight = 44;
constexpr int glyphSize = 18;
constexpr int dropHeight = 92;
constexpr int roomForBubble = 190;
constexpr int largestBubble = 230;
constexpr int dropRadius = 20;
constexpr double grow = 0.06;
}

AppTile::AppTile(const LaunchItem &item, QWidget *parent)
    : Button(item.title, parent)
    , m_item(item)
{
    setAccessibleDescription(item.hint);
    setToolTip(item.hint);
}

QSize AppTile::sizeHint() const
{
    return {symbolSize, tileHeight};
}

double AppTile::radius() const
{
    return tileRadius;
}

void AppTile::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    paintPill(painter, 0);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    // Beim Überfahren hebt sich das Symbol leicht, beim Drücken sinkt es ein.
    const double size = symbolSize * (isDown() ? 1 - grow : 1 + grow * glow());
    const QRectF symbol((width() - size) / 2, 10 + (symbolSize - size) / 2, size, size);
    const QPixmap image = QIcon::fromTheme(m_item.symbol).pixmap(QSize(symbolSize, symbolSize) * 2, devicePixelRatio());
    if (!image.isNull()) {
        painter.drawPixmap(symbol, image, image.rect());
    }
    painter.setFont(Theme::font(12, QFont::DemiBold));
    painter.setPen(Theme::instance().palette().text);
    painter.drawText(rect().adjusted(0, 0, 0, -8), Qt::AlignBottom | Qt::AlignHCenter, text());
    paintFocus(painter, Theme::instance().palette().text);
}

LaunchButton::LaunchButton(Icon icon, const LaunchItem &item, bool primary, QWidget *parent)
    : Button(item.title, parent)
    , m_icon(icon)
    , m_item(item)
    , m_primary(primary)
{
    setAccessibleDescription(item.hint);
}

QSize LaunchButton::sizeHint() const
{
    return {0, pillHeight};
}

void LaunchButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const Palette &colors = Theme::instance().palette();
    const QColor ink = m_primary ? colors.background : colors.text;
    if (m_primary) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::mix(colors.accent, colors.text, 0.4 * glow()));
        painter.drawRoundedRect(rect(), radius(), radius());
        glass::edge(painter, rect(), radius(), 1.6);
    } else {
        paintPill(painter, 0.06);
    }
    drawIcon(painter, m_icon, QRectF(margin + 2, (height() - glyphSize) / 2.0, glyphSize, glyphSize),
             m_primary ? ink : Theme::mix(colors.muted, colors.accent, glow()));
    const QRect line = rect().adjusted(margin + glyphSize + 12, 0, -margin - 2, 0);
    painter.setFont(Theme::font(14, QFont::DemiBold));
    painter.setPen(ink);
    painter.drawText(line, Qt::AlignVCenter | Qt::AlignLeft, text());
    if (!m_primary) {
        painter.setFont(Theme::font(12, QFont::Medium));
        painter.setPen(colors.muted);
        painter.drawText(line, Qt::AlignVCenter | Qt::AlignRight, m_item.hint);
    }
    paintFocus(painter, ink);
}

DropButton::DropButton(QWidget *parent)
    : Button(QStringLiteral("Programm öffnen"), parent)
{
    setAccessibleDescription(QStringLiteral("Datei von Windows, Linux oder Mac auswählen"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    m_swell.setStartValue(0.0);
    m_swell.setEndValue(0.0);
    m_swell.setEasingCurve(QEasingCurve::OutBack);
    connect(&m_swell, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
}

void DropButton::setActive(bool active)
{
    m_active = active;
    m_swell.stop();
    m_swell.setStartValue(m_swell.currentValue());
    m_swell.setEndValue(active ? 1.0 : 0.0);
    m_swell.setDuration(motion::duration(motion::normal));
    m_swell.start();
    update();
}

QSize DropButton::sizeHint() const
{
    return {0, dropHeight};
}

QSize DropButton::minimumSizeHint() const
{
    return sizeHint();
}

double DropButton::radius() const
{
    return dropRadius;
}

void DropButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    if (height() >= roomForBubble) {
        paintLarge(painter);
    } else {
        paintSmall(painter);
    }
    paintFocus(painter, Theme::instance().palette().text);
}

// Mitten im Glas schwebt eine Blase, in die man Programme fallen lässt.
void DropButton::paintLarge(QPainter &painter) const
{
    const Palette &colors = Theme::instance().palette();
    const double swell = m_swell.currentValue().toDouble();
    const double room = std::min({double(width()) - 24, double(height()) - 24, double(largestBubble)});
    const double size = room * (0.90 + 0.05 * glow() + 0.05 * swell);
    const QRectF ball((width() - size) / 2, (height() - size) / 2, size, size);
    paintBubble(painter, ball, 0.10 + 0.55 * std::max(0.0, swell), 1.2, std::max(glow(), swell));

    const double middle = ball.center().y();
    drawIcon(painter, Icon::Plus, QRectF(ball.center().x() - 13, middle - 50, 26, 26), colors.text);
    painter.setFont(Theme::font(16, QFont::DemiBold));
    painter.setPen(colors.text);
    painter.drawText(QRectF(0, middle - 16, width(), 24), Qt::AlignCenter, m_active ? QStringLiteral("Jetzt loslassen") : text());
    painter.setFont(Theme::font(12, QFont::Medium));
    painter.setPen(m_active ? colors.text : colors.muted);
    painter.drawText(QRectF(0, middle + 10, width(), 36), Qt::AlignHCenter | Qt::AlignTop, QStringLiteral("Windows, Linux, Mac\nablegen oder klicken"));
}

void DropButton::paintSmall(QPainter &painter) const
{
    const Palette &colors = Theme::instance().palette();
    paintPill(painter, 0.05);
    const double swell = m_swell.currentValue().toDouble();
    const double size = std::min(58.0, height() - 20.0);
    const QRectF ball(16, (height() - size) / 2, size, size);
    paintBubble(painter, ball, 0.12 + 0.55 * std::max(0.0, swell), 1.2, std::max(glow(), swell));
    drawIcon(painter, Icon::Plus, QRectF(ball.center() - QPointF(10, 10), QSizeF(20, 20)), colors.text);
    const QRectF line(ball.right() + 14, height() / 2.0 - 22, width() - ball.right() - 22, 22);
    painter.setFont(Theme::font(14, QFont::DemiBold));
    painter.setPen(colors.text);
    painter.drawText(line, Qt::AlignVCenter | Qt::AlignLeft, m_active ? QStringLiteral("Jetzt loslassen") : text());
    painter.setFont(Theme::font(12, QFont::Medium));
    painter.setPen(colors.muted);
    painter.drawText(line.translated(0, 21), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("Ablegen oder klicken"));
}

Launcher::Launcher(QWidget *parent)
    : QWidget(parent)
    , m_drop(new DropButton)
{
    glass::mark(this);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(margin, margin, margin, margin);
    layout->setSpacing(10);

    // Den Eintrag gibt es nur auf dem Installationsmedium, beim Installieren verschwindet die Datei.
    if (QFile::exists(QStringLiteral("/usr/share/applications/leonos-install.desktop"))) {
        auto *install = new LaunchButton(Icon::Install, installItem(), true);
        connectLaunch(install, installItem());
        layout->addWidget(install);
        m_first = install;
    }
    auto *search = new LaunchButton(Icon::Search, searchItem(), false);
    connectLaunch(search, searchItem());
    layout->addWidget(search);
    m_first = m_first ? m_first : search;
    // Die Kacheln nehmen sich zuerst Platz, den Rest bekommt die Blase.
    layout->addWidget(createTiles(), 1000);
    connect(m_drop, &QPushButton::clicked, this, &Launcher::chooseProgramFile);
    layout->addWidget(m_drop, 1);

    auto *system = new QHBoxLayout;
    system->setSpacing(8);
    const QList<Icon> glyphs = {Icon::Lock, Icon::Power};
    for (int index = 0; index < glyphs.size(); ++index) {
        const LaunchItem item = systemItems()[index];
        auto *button = new LaunchButton(glyphs[index], item, false);
        connectLaunch(button, item);
        system->addWidget(button);
    }
    layout->addLayout(system);

    auto *leave = new QShortcut(Qt::Key_Escape, this);
    leave->setContext(Qt::WidgetWithChildrenShortcut);
    connect(leave, &QShortcut::activated, this, &Launcher::dismissed);
}

// Auf kleinen Bildschirmen lassen sich die Kacheln rollen, sonst passen sie alle.
QWidget *Launcher::createTiles()
{
    auto *tiles = new QWidget;
    auto *raster = new QGridLayout(tiles);
    raster->setContentsMargins(0, 0, 0, 0);
    raster->setSpacing(4);
    const QList<LaunchItem> all = items();
    for (int index = 0; index < all.size(); ++index) {
        auto *tile = new AppTile(all[index]);
        connectLaunch(tile, all[index]);
        raster->addWidget(tile, index / columns, index % columns);
    }
    for (int column = 0; column < columns; ++column) {
        raster->setColumnStretch(column, 1);
    }
    auto *area = new QScrollArea;
    area->setFrameShape(QFrame::NoFrame);
    area->setFocusPolicy(Qt::NoFocus);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setWidgetResizable(true);
    area->setWidget(tiles);
    area->viewport()->setAutoFillBackground(false);
    tiles->setAutoFillBackground(false);
    area->setMinimumHeight(tileHeight);
    area->setMaximumHeight(tiles->sizeHint().height());
    const auto restyle = [bar = area->verticalScrollBar()] {
        bar->setStyleSheet(QStringLiteral("QScrollBar { width: 6px; background: transparent; }"
                                          "QScrollBar::handle { background: %1; min-height: 24px; border-radius: 3px; }"
                                          "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }"
                                          "QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }")
                               .arg(Theme::instance().palette().muted.name()));
    };
    restyle();
    connect(&Theme::instance(), &Theme::changed, area, restyle);
    return area;
}

void Launcher::connectLaunch(QPushButton *button, const LaunchItem &item)
{
    connect(button, &QPushButton::clicked, this, [this, item] { Q_EMIT requested(item.program, item.arguments); });
}

void Launcher::focusFirst()
{
    m_first->setFocus(Qt::ShortcutFocusReason);
}

LaunchItem Launcher::installItem()
{
    return {QStringLiteral("LeonOS installieren"), {}, {}, QStringLiteral("sudo"), {QStringLiteral("-E"), QStringLiteral("calamares")}};
}

LaunchItem Launcher::searchItem()
{
    return {QStringLiteral("Suchen"), {}, QStringLiteral("Alt + Leer"), QStringLiteral("krunner"), {}};
}

QList<LaunchItem> Launcher::systemItems()
{
    return {
        {QStringLiteral("Sperren"), {}, {}, QStringLiteral("loginctl"), {QStringLiteral("lock-session")}},
        {QStringLiteral("Beenden"), {}, {}, QStringLiteral("busctl"),
         {QStringLiteral("--user"), QStringLiteral("call"), QStringLiteral("org.kde.LogoutPrompt"),
          QStringLiteral("/LogoutPrompt"), QStringLiteral("org.kde.LogoutPrompt"), QStringLiteral("promptAll")}},
    };
}

QList<LaunchItem> Launcher::items()
{
    const auto leon = QStringLiteral("leon");
    return {
        {QStringLiteral("Dateien"), QStringLiteral("system-file-manager"), {}, QStringLiteral("dolphin"), {}},
        {QStringLiteral("Internet"), QStringLiteral("firefox"), QStringLiteral("Firefox"), QStringLiteral("firefox"), {}},
        {QStringLiteral("App-Store"), QStringLiteral("plasmadiscover"), QStringLiteral("Programme von Flathub"), QStringLiteral("plasma-discover"), {}},
        {QStringLiteral("Spiele"), QStringLiteral("applications-games"), QStringLiteral("Steam und Co. einrichten"), leon,
         {QStringLiteral("--gui"), QStringLiteral("games")}},
        {QStringLiteral("Claude"), QStringLiteral("leonos-claude"), QStringLiteral("Claude Code im eigenen Fenster"), QStringLiteral("konsole"),
         {QStringLiteral("--separate"), QStringLiteral("-p"), QStringLiteral("tabtitle=Claude"), QStringLiteral("-e"), QStringLiteral("claude")}},
        {QStringLiteral("Einstellungen"), QStringLiteral("systemsettings"), QStringLiteral("Systemeinstellungen"), QStringLiteral("systemsettings"), {}},
        {QStringLiteral("Boost"), QStringLiteral("leonos-boost"), QStringLiteral("Volle Leistung an oder aus"), leon,
         {QStringLiteral("--gui"), QStringLiteral("boost")}},
        {QStringLiteral("Update"), QStringLiteral("system-software-update"), QStringLiteral("System und Apps aktualisieren"), QStringLiteral("konsole"),
         {QStringLiteral("--hold"), QStringLiteral("-e"), leon, QStringLiteral("update")}},
        {QStringLiteral("Alle Apps"), QStringLiteral("leonos-apps"), QStringLiteral("Startmenü öffnen"), QStringLiteral("busctl"),
         {QStringLiteral("--user"), QStringLiteral("call"), QStringLiteral("org.kde.plasmashell"), QStringLiteral("/PlasmaShell"),
          QStringLiteral("org.kde.PlasmaShell"), QStringLiteral("activateLauncherMenu")}},
    };
}

void Launcher::setDropActive(bool active)
{
    m_drop->setActive(active);
}

void Launcher::chooseProgramFile()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString file = QFileDialog::getOpenFileName(
        nullptr, QStringLiteral("Programm auswählen"), folder,
        QStringLiteral("Programme (*.exe *.msi *.deb *.rpm *.AppImage *.appimage *.flatpakref *.flatpak *.dmg *.pkg);;Alle Dateien (*)"));
    if (!file.isEmpty()) {
        Q_EMIT requested(QStringLiteral("leon"), {QStringLiteral("--gui"), QStringLiteral("open"), file});
    }
}
