#include "window.h"

#include "gauges.h"
#include "launcher.h"
#include "terminals.h"
#include "theme.h"

#include <QDateTime>
#include <QDragEnterEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMimeData>
#include <QPainter>
#include <QPushButton>
#include <QSysInfo>
#include <QTimer>
#include <QVBoxLayout>

namespace {
constexpr int refreshInterval = 1500;
constexpr int gridSize = 48;
constexpr int sideWidth = 290;
constexpr int spacing = 16;
}

Window::Window(const QList<Shell> &shells, QWidget *parent)
    : QWidget(parent)
{
    setAcceptDrops(true);
    setWindowTitle(QStringLiteral("LeonOS Zentrale"));

    auto *launcher = new Launcher;
    launcher->setFixedWidth(sideWidth - 40);
    connect(launcher, &Launcher::requested, this, &Window::launch);
    m_terminals = new Terminals(shells);

    auto *columns = new QHBoxLayout;
    columns->setSpacing(spacing);
    columns->addWidget(launcher);
    columns->addWidget(m_terminals, 1);
    columns->addWidget(createGauges());

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(spacing + 4, spacing, spacing + 4, spacing);
    layout->setSpacing(spacing);
    layout->addWidget(createHeader());
    layout->addLayout(columns, 1);

    connect(&Theme::instance(), &Theme::changed, this, &Window::restyle);
    restyle();

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Window::refresh);
    timer->start(refreshInterval);
    refresh();
    m_terminals->open(0);
}

Terminals *Window::terminals() const
{
    return m_terminals;
}

QWidget *Window::createHeader()
{
    auto *header = new QWidget;
    auto *layout = new QHBoxLayout(header);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    m_brand = new QLabel(QStringLiteral("LEON<b>OS</b>"));
    m_brand->setFont(Theme::font(20));
    m_date = new QLabel;
    m_date->setFont(Theme::font(10));
    m_clock = new QLabel;
    m_clock->setFont(Theme::font(20, true));
    m_color = new QPushButton;
    m_color->setFont(Theme::font(9, true));
    m_color->setFocusPolicy(Qt::NoFocus);
    m_color->setToolTip(QStringLiteral("Farbe wechseln"));
    connect(m_color, &QPushButton::clicked, &Theme::instance(), &Theme::next);

    auto *machine = new QLabel(QStringLiteral("%1  ·  KERNEL %2").arg(QSysInfo::machineHostName().toUpper(), QSysInfo::kernelVersion()));
    machine->setFont(Theme::font(10));

    layout->addWidget(m_brand);
    layout->addWidget(machine);
    layout->addStretch();
    layout->addWidget(m_color);
    layout->addWidget(m_date);
    layout->addWidget(m_clock);
    return header;
}

QWidget *Window::createGauges()
{
    auto *column = new QWidget;
    column->setFixedWidth(sideWidth + 20);
    auto *layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(spacing);
    m_mane = new ManeGauge;
    m_memory = new MemoryBar;
    m_memory->setFixedHeight(84);
    m_network = new NetworkGraph;
    m_processes = new ProcessList;
    layout->addWidget(m_mane, 5);
    layout->addWidget(m_memory);
    layout->addWidget(m_network, 3);
    layout->addWidget(m_processes, 4);
    return column;
}

void Window::refresh()
{
    updateClock();

    const QList<metrics::CpuTimes> cpu = metrics::parseCpu(metrics::readFile(QStringLiteral("/proc/stat")));
    QList<double> loads;
    for (int core = 0; core < cpu.size(); ++core) {
        loads.append(core < m_lastCpu.size() ? metrics::load(m_lastCpu[core], cpu[core]) : 0.0);
    }
    m_lastCpu = cpu;
    m_mane->setLoads(loads);
    m_memory->setMemory(metrics::parseMemory(metrics::readFile(QStringLiteral("/proc/meminfo"))));

    const metrics::Traffic traffic = metrics::parseTraffic(metrics::readFile(QStringLiteral("/proc/net/dev")));
    if (m_sinceSample.isValid() && m_sinceSample.elapsed() > 0) {
        const double seconds = double(m_sinceSample.elapsed()) / 1000;
        // Zähler springen zurück, wenn ein Netzwerkgerät verschwindet.
        const auto rate = [seconds](quint64 before, quint64 after) {
            return after > before ? double(after - before) / seconds : 0.0;
        };
        m_network->addSample(rate(m_lastTraffic.received, traffic.received), rate(m_lastTraffic.sent, traffic.sent));
    }
    m_lastTraffic = traffic;
    m_sinceSample.restart();
    m_processes->setProcesses(metrics::largestProcesses(m_processes->capacity()));
}

void Window::updateClock()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_clock->setText(now.toString(QStringLiteral("HH:mm")));
    m_date->setText(QLocale().toString(now, QStringLiteral("dddd, d. MMMM")).toUpper());
}

void Window::restyle()
{
    const Palette &colors = Theme::instance().palette();
    m_color->setText(QStringLiteral("◆ ") + colors.name);
    const QString accent = colors.accent.name();
    for (QLabel *label : {m_brand, m_clock}) {
        label->setStyleSheet(QStringLiteral("color: %1;").arg(accent));
    }
    setStyleSheet(QStringLiteral("QLabel { color: %1; }").arg(colors.bright.name()));
    m_color->setStyleSheet(QStringLiteral("QPushButton { color: %1; background: transparent; border: 1px solid %2; padding: 5px 12px; }"
                                          "QPushButton:hover { background: %2; }")
                               .arg(accent, Theme::instance().faded(0.4).name(QColor::HexArgb)));
    update();
}

void Window::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Theme::instance().palette().background);
    painter.setPen(QPen(Theme::instance().faded(0.16), 2));
    for (int x = gridSize / 2; x < width(); x += gridSize) {
        for (int y = gridSize / 2; y < height(); y += gridSize) {
            painter.drawPoint(x, y);
        }
    }
}

void Window::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void Window::dropEvent(QDropEvent *event)
{
    QStringList arguments = {QStringLiteral("--gui"), QStringLiteral("open")};
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            arguments.append(url.toLocalFile());
        }
    }
    if (arguments.size() > 2) {
        event->acceptProposedAction();
        Q_EMIT launch(QStringLiteral("leon"), arguments);
    }
}
