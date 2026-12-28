#include "launcher.h"

#include "theme.h"

#include <QFile>
#include <QFileDialog>
#include <QLabel>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

Launcher::Launcher(QWidget *parent)
    : Panel(QStringLiteral("START"), parent)
    , m_content(new QWidget(this))
{
    auto *layout = new QVBoxLayout(m_content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto *openButton = new QPushButton(QStringLiteral("DATEI STARTEN\n.exe .msi .deb .rpm .dmg"));
    openButton->setObjectName(QStringLiteral("haupt"));
    connect(openButton, &QPushButton::clicked, this, &Launcher::chooseProgramFile);
    layout->addWidget(openButton);

    for (const LaunchItem &item : items()) {
        auto *button = new QPushButton(item.title);
        button->setToolTip(item.hint);
        connect(button, &QPushButton::clicked, this, [this, item] { Q_EMIT requested(item.program, item.arguments); });
        layout->addWidget(button);
    }
    layout->addStretch();
    auto *hint = new QLabel(QStringLiteral("Programme von Windows, Linux und Mac hierher ziehen"));
    hint->setFont(Theme::font(9));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    for (QPushButton *button : m_content->findChildren<QPushButton *>()) {
        button->setFocusPolicy(Qt::NoFocus);
        button->setFont(Theme::font(10, true));
    }
    connect(&Theme::instance(), &Theme::changed, this, &Launcher::restyle);
    restyle();
}

QList<LaunchItem> Launcher::items()
{
    const auto leon = QStringLiteral("leon");
    QList<LaunchItem> all;
    // Gibt es nur auf dem Installationsmedium, beim Installieren verschwindet die Datei.
    if (QFile::exists(QStringLiteral("/usr/share/applications/leonos-install.desktop"))) {
        all.append({QStringLiteral("LEONOS INSTALLIEREN"), QStringLiteral("LeonOS auf diesem PC einrichten"),
                    QStringLiteral("sudo"), {QStringLiteral("-E"), QStringLiteral("calamares")}});
    }
    all.append({
        {QStringLiteral("DATEIEN"), QStringLiteral("Dateimanager"), QStringLiteral("dolphin"), {}},
        {QStringLiteral("INTERNET"), QStringLiteral("Firefox"), QStringLiteral("firefox"), {}},
        {QStringLiteral("APP-STORE"), QStringLiteral("Apps von Flathub"), QStringLiteral("plasma-discover"), {}},
        {QStringLiteral("SPIELE"), QStringLiteral("Steam, Heroic, Lutris, Bottles"), leon,
         {QStringLiteral("--gui"), QStringLiteral("games")}},
        {QStringLiteral("BOOST"), QStringLiteral("Höchstleistung an oder aus"), leon,
         {QStringLiteral("--gui"), QStringLiteral("boost")}},
        {QStringLiteral("UPDATE"), QStringLiteral("System und Apps aktualisieren"), QStringLiteral("konsole"),
         {QStringLiteral("--hold"), QStringLiteral("-e"), leon, QStringLiteral("update")}},
        {QStringLiteral("EINSTELLUNGEN"), QStringLiteral("Systemeinstellungen"), QStringLiteral("systemsettings"), {}},
    });
    return all;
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

void Launcher::resizeEvent(QResizeEvent *event)
{
    Panel::resizeEvent(event);
    m_content->setGeometry(contentRect());
}

void Launcher::restyle()
{
    const Palette &colors = Theme::instance().palette();
    m_content->setStyleSheet(QStringLiteral(
        "QPushButton { color: %1; background: %3; border: none; border-left: 3px solid %2; padding: 10px 12px; text-align: left; }"
        "QPushButton:hover { color: %4; background: %2; }"
        "QPushButton#haupt { color: %4; background: %2; padding: 14px 12px; }"
        "QPushButton#haupt:hover { background: %1; }"
        "QLabel { color: %2; }")
            .arg(colors.bright.name(), colors.accent.name(), Theme::instance().faded(0.1).name(QColor::HexArgb),
                 colors.background.name()));
}
