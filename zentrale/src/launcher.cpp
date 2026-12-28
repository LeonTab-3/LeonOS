#include "launcher.h"

#include "pulse.h"
#include "theme.h"

#include <QFile>
#include <QFileDialog>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace {
constexpr int margin = 20;
constexpr int rowHeight = 42;
constexpr int primaryHeight = 48;
constexpr int dropHeight = 124;
constexpr int symbolSize = 20;
constexpr int pitch = 8;
constexpr int dot = 2;
constexpr int keyHeight = 20;
}

LaunchButton::LaunchButton(const LaunchItem &item, QWidget *parent)
    : Button(item.title, parent)
    , m_item(item)
{
    setAccessibleDescription(item.hint);
}

QSize LaunchButton::sizeHint() const
{
    return {0, m_item.primary ? primaryHeight : rowHeight};
}

void LaunchButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const Palette &colors = Theme::instance().palette();
    const QColor ink = m_item.primary ? colors.background : colors.text;
    QColor symbol = colors.background;
    if (m_item.primary) {
        painter.fillRect(rect(), Theme::mix(colors.accent, colors.text, glow()));
    } else {
        painter.fillRect(rect(), isDown() ? Theme::instance().line() : Theme::mix(colors.background, colors.raised, glow()));
        painter.fillRect(QRectF(0, 0, 2 * glow(), height()), colors.accent);
        symbol = Theme::mix(colors.muted, colors.accent, glow());
    }
    drawIcon(painter, m_item.icon, QRectF(margin, (height() - symbolSize) / 2.0, symbolSize, symbolSize), symbol);

    const QRect line = rect().adjusted(margin + symbolSize + 12, 0, m_item.hint.isEmpty() ? 0 : -margin, 0);
    painter.setFont(Theme::font(15, m_item.primary ? QFont::DemiBold : QFont::Normal));
    painter.setPen(ink);
    painter.drawText(line, Qt::AlignVCenter | Qt::AlignLeft, m_item.title);
    painter.setPen(colors.muted);
    if (m_item.keys) {
        paintKeys(painter, line);
    } else if (!m_item.primary) {
        painter.setFont(Theme::font(13));
        painter.drawText(line, Qt::AlignVCenter | Qt::AlignRight, m_item.hint);
    }
    paintFocus(painter, ink);
}

void LaunchButton::paintKeys(QPainter &painter, const QRect &line) const
{
    painter.setFont(Theme::font(12));
    int right = line.right() + 1;
    const QStringList keys = m_item.hint.split(QLatin1Char(' '));
    for (auto key = keys.crbegin(); key != keys.crend(); ++key) {
        const int width = painter.fontMetrics().horizontalAdvance(*key) + 12;
        const QRect cap(right - width, line.center().y() - keyHeight / 2 + 1, width, keyHeight);
        painter.fillRect(cap, Theme::instance().line());
        painter.fillRect(cap.adjusted(1, 1, -1, -2), Theme::instance().palette().raised);
        painter.drawText(cap.adjusted(0, 0, 0, -1), Qt::AlignCenter, *key);
        right = cap.left() - 4;
    }
}

DropButton::DropButton(QWidget *parent)
    : Button(QStringLiteral("Programm öffnen"), parent)
{
    setAccessibleDescription(QStringLiteral("Datei von Windows, Linux oder Mac auswählen"));
}

void DropButton::setActive(bool active)
{
    m_active = active;
    update();
}

QSize DropButton::sizeHint() const
{
    return {0, dropHeight};
}

void DropButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const Palette &colors = Theme::instance().palette();
    painter.fillRect(rect(), m_active ? colors.accent : Theme::mix(colors.background, colors.raised, isDown() ? 0 : glow()));
    // Rahmen aus einzelnen Bildpunkten
    const QColor frame = m_active ? colors.background : Theme::mix(colors.muted, colors.accent, glow());
    const int columns = (width() - dot) / pitch;
    const int rows = (height() - dot) / pitch;
    const double stepX = double(width() - dot) / columns;
    const double stepY = double(height() - dot) / rows;
    for (int column = 0; column <= columns; ++column) {
        const int x = qRound(column * stepX);
        painter.fillRect(x, 0, dot, dot, frame);
        painter.fillRect(x, height() - dot, dot, dot, frame);
    }
    for (int row = 1; row < rows; ++row) {
        const int y = qRound(row * stepY);
        painter.fillRect(0, y, dot, dot, frame);
        painter.fillRect(width() - dot, y, dot, dot, frame);
    }

    const QRect area = rect().adjusted(16, 14, -16, -14);
    painter.setFont(Theme::font(17, QFont::DemiBold));
    painter.setPen(m_active ? colors.background : colors.text);
    painter.drawText(area, Qt::AlignTop | Qt::AlignLeft, m_active ? QStringLiteral("Loslassen zum Öffnen") : text());
    painter.setFont(Theme::font(13));
    painter.setPen(m_active ? colors.background : colors.muted);
    painter.drawText(area.adjusted(0, 28, 0, 0), Qt::AlignTop | Qt::AlignLeft | Qt::TextWordWrap,
                     QStringLiteral("Ablegen oder klicken"));
    painter.setFont(Theme::font(11));
    painter.drawText(area, Qt::AlignBottom | Qt::AlignLeft, QStringLiteral("exe msi deb rpm dmg AppImage"));
    paintFocus(painter, m_active ? colors.background : colors.text);
}

Launcher::Launcher(QWidget *parent)
    : QWidget(parent)
    , m_drop(new DropButton)
    , m_pulse(new Pulse)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 16, 0, 0);
    layout->setSpacing(0);

    auto *frame = new QVBoxLayout;
    frame->setContentsMargins(margin, 0, margin, 14);
    connect(m_drop, &QPushButton::clicked, this, &Launcher::chooseProgramFile);
    frame->addWidget(m_drop);
    layout->addLayout(frame);

    // Die Startzeilen nehmen sich zuerst Platz, den Rest bekommt der Puls.
    layout->addWidget(createRows(), 1000);
    layout->addSpacing(8);
    layout->addWidget(m_pulse, 1);

    auto *system = new QHBoxLayout;
    system->setSpacing(0);
    for (const LaunchItem &item : systemItems()) {
        system->addWidget(createButton(item));
    }
    layout->addLayout(system);

    auto *leave = new QShortcut(Qt::Key_Escape, this);
    leave->setContext(Qt::WidgetWithChildrenShortcut);
    connect(leave, &QShortcut::activated, this, &Launcher::dismissed);
}

// Auf kleinen Bildschirmen lassen sich die Zeilen rollen, sonst passen sie alle.
QWidget *Launcher::createRows()
{
    auto *rows = new QWidget;
    auto *column = new QVBoxLayout(rows);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    for (const LaunchItem &item : items()) {
        column->addWidget(createButton(item));
    }
    auto *area = new QScrollArea;
    area->setFrameShape(QFrame::NoFrame);
    area->setFocusPolicy(Qt::NoFocus);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setWidgetResizable(true);
    area->setWidget(rows);
    area->viewport()->setAutoFillBackground(false);
    rows->setAutoFillBackground(false);
    area->setMinimumHeight(2 * rowHeight);
    area->setMaximumHeight(rows->sizeHint().height());
    const auto restyle = [bar = area->verticalScrollBar()] {
        bar->setStyleSheet(QStringLiteral("QScrollBar { width: 4px; background: transparent; }"
                                          "QScrollBar::handle { background: %1; min-height: 24px; }"
                                          "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }")
                               .arg(Theme::instance().palette().muted.name()));
    };
    restyle();
    connect(&Theme::instance(), &Theme::changed, area, restyle);
    return area;
}

LaunchButton *Launcher::createButton(const LaunchItem &item)
{
    auto *button = new LaunchButton(item);
    connect(button, &QPushButton::clicked, this, [this, item] { Q_EMIT requested(item.program, item.arguments); });
    return button;
}

void Launcher::focusFirst()
{
    m_drop->setFocus(Qt::ShortcutFocusReason);
}

Pulse *Launcher::pulse() const
{
    return m_pulse;
}

QList<LaunchItem> Launcher::systemItems()
{
    return {
        {Icon::Lock, QStringLiteral("Sperren"), {}, QStringLiteral("loginctl"), {QStringLiteral("lock-session")}},
        {Icon::Power, QStringLiteral("Beenden"), {}, QStringLiteral("busctl"),
         {QStringLiteral("--user"), QStringLiteral("call"), QStringLiteral("org.kde.LogoutPrompt"),
          QStringLiteral("/LogoutPrompt"), QStringLiteral("org.kde.LogoutPrompt"), QStringLiteral("promptAll")}},
    };
}

QList<LaunchItem> Launcher::items()
{
    const auto leon = QStringLiteral("leon");
    QList<LaunchItem> all;
    // Gibt es nur auf dem Installationsmedium, beim Installieren verschwindet die Datei.
    if (QFile::exists(QStringLiteral("/usr/share/applications/leonos-install.desktop"))) {
        all.append({Icon::Install, QStringLiteral("LeonOS installieren"), QString(), QStringLiteral("sudo"),
                    {QStringLiteral("-E"), QStringLiteral("calamares")}, true});
    }
    all.append({
        {Icon::Search, QStringLiteral("Suchen"), QStringLiteral("Alt Leer"), QStringLiteral("krunner"), {}, false, true},
        {Icon::Files, QStringLiteral("Dateien"), {}, QStringLiteral("dolphin"), {}},
        {Icon::Web, QStringLiteral("Internet"), QStringLiteral("Firefox"), QStringLiteral("firefox"), {}},
        {Icon::Store, QStringLiteral("App-Store"), QStringLiteral("Flathub"), QStringLiteral("plasma-discover"), {}},
        {Icon::Games, QStringLiteral("Spiele"), QStringLiteral("Steam"), leon, {QStringLiteral("--gui"), QStringLiteral("games")}},
        {Icon::Boost, QStringLiteral("Boost"), QStringLiteral("an / aus"), leon, {QStringLiteral("--gui"), QStringLiteral("boost")}},
        {Icon::Update, QStringLiteral("Aktualisieren"), {}, QStringLiteral("konsole"),
         {QStringLiteral("--hold"), QStringLiteral("-e"), leon, QStringLiteral("update")}},
        {Icon::Settings, QStringLiteral("Einstellungen"), {}, QStringLiteral("systemsettings"), {}},
    });
    return all;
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
