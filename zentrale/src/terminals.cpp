#include "terminals.h"

#include "theme.h"

#include <QAction>
#include <QDir>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <qtermwidget.h>

namespace {
constexpr int scrollback = 10000;
constexpr double fontSize = 11;
}

Terminals::Terminals(const QList<Shell> &shells, QWidget *parent)
    : QWidget(parent)
    , m_shells(shells)
    , m_tabs(new QButtonGroup(this))
    , m_stack(new QStackedLayout)
{
    auto *bar = new QHBoxLayout;
    bar->setSpacing(6);
    for (int index = 0; index < m_shells.size(); ++index) {
        auto *tab = new QPushButton(m_shells[index].title);
        tab->setCheckable(true);
        tab->setFocusPolicy(Qt::NoFocus);
        tab->setFont(Theme::font(10, true));
        tab->setToolTip(QStringLiteral("Strg+Alt+%1").arg(index + 1));
        m_tabs->addButton(tab, index);
        bar->addWidget(tab);

        auto *shortcut = new QAction(this);
        shortcut->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+%1").arg(index + 1)));
        connect(shortcut, &QAction::triggered, this, [this, index] { open(index); });
        addAction(shortcut);
    }
    bar->addStretch();

    auto *screen = new QWidget;
    screen->setObjectName(QStringLiteral("schirm"));
    screen->setAttribute(Qt::WA_StyledBackground);
    auto *border = new QVBoxLayout(screen);
    border->setContentsMargins(1, 1, 1, 1);
    border->addLayout(m_stack);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addLayout(bar);
    layout->addWidget(screen, 1);

    connect(m_tabs, &QButtonGroup::idClicked, this, &Terminals::open);
    connect(&Theme::instance(), &Theme::changed, this, &Terminals::restyle);
    restyle();
}

QList<Shell> Terminals::defaultShells()
{
    return {
        {QStringLiteral("LINUX"), QStringLiteral("/bin/bash"),
         {QStringLiteral("--rcfile"), QStringLiteral("/usr/share/leonos/bashrc"), QStringLiteral("-i")}},
        {QStringLiteral("WINDOWS CMD"), QStringLiteral("/usr/bin/wine"), {QStringLiteral("cmd")}},
        {QStringLiteral("POWERSHELL"), QStringLiteral("/usr/bin/pwsh"), {QStringLiteral("-NoLogo")}},
        {QStringLiteral("MAC ZSH"), QStringLiteral("/usr/bin/zsh"), {}},
        {QStringLiteral("CLAUDE CODE"), QStringLiteral("/usr/bin/claude"), {}},
    };
}

void Terminals::open(int index)
{
    if (index < 0 || index >= m_shells.size()) {
        return;
    }
    QTermWidget *terminal = m_running.value(index);
    if (!terminal) {
        terminal = start(index);
    }
    m_tabs->button(index)->setChecked(true);
    m_stack->setCurrentWidget(terminal);
    terminal->setFocus();
}

int Terminals::current() const
{
    return m_tabs->checkedId();
}

int Terminals::runningCount() const
{
    return int(m_running.size());
}

QTermWidget *Terminals::start(int index)
{
    const Shell &shell = m_shells[index];
    auto *terminal = new QTermWidget(0, this);
    terminal->setShellProgram(shell.program);
    terminal->setArgs(shell.arguments);
    terminal->setWorkingDirectory(QDir::homePath());
    terminal->setEnvironment({QStringLiteral("TERM=xterm-256color"), QStringLiteral("COLORTERM=truecolor"),
                              QStringLiteral("WINEDEBUG=-all"), QStringLiteral("LEONOS_ZENTRALE=1")});
    terminal->setTerminalFont(Theme::font(fontSize));
    terminal->setColorScheme(Theme::instance().terminalScheme());
    terminal->setHistorySize(scrollback);
    terminal->setScrollBarPosition(QTermWidget::ScrollBarRight);
    terminal->setMargin(10);

    const auto addShortcut = [terminal](const char *keys, auto slot) {
        auto *action = new QAction(terminal);
        action->setShortcut(QKeySequence(QLatin1String(keys)));
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        connect(action, &QAction::triggered, terminal, slot);
        terminal->addAction(action);
    };
    addShortcut("Ctrl+Shift+C", &QTermWidget::copyClipboard);
    addShortcut("Ctrl+Shift+V", &QTermWidget::pasteClipboard);

    // Erst nach dem Signal aufräumen: Das Terminal ist dann noch selbst aktiv.
    connect(terminal, &QTermWidget::finished, this, [this, index] { close(index); }, Qt::QueuedConnection);
    m_running.insert(index, terminal);
    m_stack->addWidget(terminal);
    terminal->startShellProgram();
    return terminal;
}

void Terminals::close(int index)
{
    QTermWidget *terminal = m_running.take(index);
    if (!terminal) {
        return;
    }
    const bool wasVisible = current() == index;
    m_stack->removeWidget(terminal);
    terminal->deleteLater();
    if (wasVisible) {
        // Kurze Pause, damit ein sofort scheiterndes Programm keine Endlosschleife auslöst.
        QTimer::singleShot(500, this, [this] { open(0); });
    }
}

void Terminals::restyle()
{
    const Palette &colors = Theme::instance().palette();
    setStyleSheet(QStringLiteral(
        "QPushButton { color: %1; background: transparent; border: 1px solid %2; padding: 7px 16px; }"
        "QPushButton:hover { background: %3; }"
        "QPushButton:checked { color: %4; background: %1; border-color: %1; }"
        "QWidget#schirm { border: 1px solid %2; }"
        "QScrollBar:vertical { background: transparent; width: 8px; margin: 0; }"
        "QScrollBar::handle:vertical { background: %2; min-height: 40px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }"
        "QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }")
            .arg(colors.accent.name(), Theme::instance().faded(0.4).name(QColor::HexArgb),
                 Theme::instance().faded(0.15).name(QColor::HexArgb), colors.background.name()));
    const QString scheme = Theme::instance().terminalScheme();
    for (QTermWidget *terminal : std::as_const(m_running)) {
        terminal->setColorScheme(scheme);
    }
}
