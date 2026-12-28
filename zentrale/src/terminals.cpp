#include "terminals.h"

#include "glass.h"
#include "tabs.h"
#include "theme.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>
#include <qtermwidget.h>

#include <utility>

namespace {
constexpr int scrollback = 10000;
constexpr double fontSize = 11;
constexpr int terminalMargin = 6;
constexpr int frame = 14;
// Hintergrundbild auf die Größe des Terminals ziehen, siehe TerminalDisplay::BackgroundMode
constexpr int stretch = 1;

// Scheitert ein Programm kurz nach dem Start, bleibt seine Meldung stehen, bis jemand sie gelesen hat.
// Bash und Zsh brauchen das nicht: Sie enden mit dem Fehler des letzten Befehls, den man schon gesehen hat.
constexpr auto keepFailure = R"(begin=$SECONDS
"$@"
code=$?
if ((code != 0 && SECONDS - begin < 60)); then
  printf '\n\033[2mBeendet mit Fehler %d. Die Eingabetaste führt zurück.\033[0m\n' "$code"
  stty sane
  read -r
fi)";
}

Terminals::Terminals(const QList<Shell> &shells, QWidget *parent)
    : QWidget(parent)
    , m_shells(shells)
    , m_stack(new QStackedLayout)
{
    glass::mark(this, glass::cardRadius, glass::deep);
    QStringList titles;
    for (int index = 0; index < m_shells.size(); ++index) {
        titles.append(m_shells[index].title);
        auto *shortcut = new QAction(this);
        shortcut->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+%1").arg(index + 1)));
        connect(shortcut, &QAction::triggered, this, [this, index] { open(index); });
        addAction(shortcut);
    }
    m_tabs = new TabBar(titles);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(frame, frame, frame, frame);
    layout->setSpacing(frame - terminalMargin);
    layout->addWidget(m_tabs);
    layout->addLayout(m_stack, 1);

    connect(m_tabs, &TabBar::selected, this, &Terminals::open);
    connect(&Theme::instance(), &Theme::changed, this, &Terminals::restyle);
}

QList<Shell> Terminals::defaultShells()
{
    return {
        {QStringLiteral("Linux"), QStringLiteral("/bin/bash"),
         {QStringLiteral("--rcfile"), QStringLiteral("/usr/share/leonos/bashrc"), QStringLiteral("-i")}, {}},
        {QStringLiteral("Windows CMD"), QStringLiteral("/usr/bin/wine"), {QStringLiteral("cmd")}, QStringLiteral("wine"),
         {QStringLiteral("TMPDIR")}, true},
        {QStringLiteral("PowerShell"), QStringLiteral("/usr/bin/pwsh"), {QStringLiteral("-NoLogo")}, QStringLiteral("powershell"), {}, true},
        {QStringLiteral("Mac Zsh"), QStringLiteral("/usr/bin/zsh"), {}, QStringLiteral("zsh")},
        {QStringLiteral("Claude Code"), QStringLiteral("/usr/bin/claude"), {}, QStringLiteral("claude-code"), {}, true},
    };
}

void Terminals::open(int index)
{
    if (index < 0 || index >= m_shells.size()) {
        return;
    }
    delete m_notice;
    m_notice = nullptr;
    m_tabs->setCurrent(index);
    QTermWidget *terminal = m_running.value(index);
    if (!terminal && !QFileInfo(m_shells[index].program).isExecutable()) {
        m_notice = createNotice(m_shells[index]);
        m_stack->addWidget(m_notice);
        m_stack->setCurrentWidget(m_notice);
        return;
    }
    if (!terminal) {
        terminal = start(index);
    }
    m_stack->setCurrentWidget(terminal);
    terminal->setFocus();
}

int Terminals::current() const
{
    return m_tabs->current();
}

int Terminals::runningCount() const
{
    return int(m_running.size());
}

QWidget *Terminals::createNotice(const Shell &shell)
{
    const Palette &colors = Theme::instance().palette();
    auto *notice = new QLabel(QStringLiteral("<p style='color:%1; font-size:22px'>%2 ist nicht installiert</p>"
                                             "<p style='color:%3; font-size:15px'>Im Reiter %4 nachholen:</p>"
                                             "<p style='color:%5; font-size:15px; font-family:JetBrains Mono'>sudo apt install %6</p>")
                                  .arg(colors.text.name(), shell.title, colors.muted.name(), m_shells.first().title,
                                       colors.accent.name(), shell.package));
    notice->setTextFormat(Qt::RichText);
    notice->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    notice->setMargin(terminalMargin);
    notice->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return notice;
}

QTermWidget *Terminals::start(int index)
{
    const Shell &shell = m_shells[index];
    auto *terminal = new QTermWidget(0, this);
    // QTermWidget kann Variablen nur setzen, nicht entfernen. Das übernimmt env.
    QStringList command = {QStringLiteral("/usr/bin/env")};
    for (const QString &name : shell.unset) {
        command << QStringLiteral("-u") << name;
    }
    if (shell.showsFailure) {
        command << QStringLiteral("/bin/bash") << QStringLiteral("-c") << QString::fromUtf8(keepFailure) << shell.title;
    }
    command << shell.program << shell.arguments;
    terminal->setShellProgram(command.takeFirst());
    terminal->setArgs(command);
    terminal->setWorkingDirectory(QDir::homePath());
    terminal->setEnvironment({QStringLiteral("TERM=xterm-256color"), QStringLiteral("COLORTERM=truecolor"),
                              QStringLiteral("WINEDEBUG=-all"), QStringLiteral("LEONOS_ZENTRALE=1")});
    terminal->setTerminalFont(Theme::monospace(fontSize));
    terminal->setColorScheme(Theme::instance().terminalScheme());
    terminal->setHistorySize(scrollback);
    terminal->setScrollBarPosition(QTermWidget::NoScrollBar);
    terminal->setMargin(terminalMargin);

    const auto addShortcut = [terminal](const char *keys, auto slot) {
        auto *action = new QAction(terminal);
        action->setShortcut(QKeySequence(QLatin1String(keys)));
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        connect(action, &QAction::triggered, terminal, slot);
        terminal->addAction(action);
    };
    addShortcut("Ctrl+Shift+C", &QTermWidget::copyClipboard);
    addShortcut("Ctrl+Shift+V", &QTermWidget::pasteClipboard);

    applyBackdrop(terminal);
    // Erst nach dem Signal aufräumen: Das Terminal ist dann noch selbst aktiv.
    connect(terminal, &QTermWidget::finished, this, [this, index] { close(index); }, Qt::QueuedConnection);
    m_running.insert(index, terminal);
    m_stack->addWidget(terminal);
    m_tabs->setRunning(index, true);
    terminal->startShellProgram();
    return terminal;
}

void Terminals::close(int index)
{
    QTermWidget *terminal = m_running.take(index);
    if (!terminal) {
        return;
    }
    m_tabs->setRunning(index, false);
    const bool wasVisible = current() == index;
    m_stack->removeWidget(terminal);
    terminal->deleteLater();
    if (wasVisible) {
        // Kurze Pause, damit ein sofort scheiterndes Programm keine Endlosschleife auslöst.
        // Wer in der Zeit selbst weitergegangen ist, bleibt, wo er ist.
        QTimer::singleShot(500, this, [this, index] {
            if (current() == index && !m_running.contains(index)) {
                open(0);
            }
        });
    }
}

void Terminals::setBackdrop(const QPixmap &glass)
{
    const double ratio = glass.devicePixelRatio();
    // Beim ersten Bild ist das Innere noch nicht angeordnet, deshalb zählen hier nur feste Maße.
    const QRectF area = rect().adjusted(frame, frame + m_tabs->height() + layout()->spacing(), -frame, -frame);
    const QImage part = glass.copy(QRectF(area.topLeft() * ratio, area.size() * ratio).toRect()).toImage();
    // Jedes Bild bekommt einen neuen Namen, sonst liefert Qt das alte aus seinem Zwischenspeicher.
    const QString path = m_pictures.filePath(QStringLiteral("glas-%1.bmp").arg(m_pictureNumber++));
    if (part.isNull() || !part.save(path)) {
        return;
    }
    const QString outdated = std::exchange(m_backdrop, path);
    for (QTermWidget *terminal : std::as_const(m_running)) {
        applyBackdrop(terminal);
    }
    if (!outdated.isEmpty()) {
        QFile::remove(outdated);
    }
}

// Ohne Bild bleibt der Untergrund einfarbig.
void Terminals::applyBackdrop(QTermWidget *terminal)
{
    if (!m_backdrop.isEmpty()) {
        terminal->setTerminalBackgroundMode(stretch);
        terminal->setTerminalBackgroundImage(m_backdrop);
        terminal->update();
    }
}

void Terminals::restyle()
{
    if (m_notice) {
        open(current());
    }
    const QString scheme = Theme::instance().terminalScheme();
    for (QTermWidget *terminal : std::as_const(m_running)) {
        terminal->setColorScheme(scheme);
    }
}
