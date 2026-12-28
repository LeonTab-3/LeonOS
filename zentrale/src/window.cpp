#include "window.h"

#include "dissolve.h"
#include "gauges.h"
#include "header.h"
#include "launcher.h"
#include "motion.h"
#include "pulse.h"
#include "terminals.h"
#include "theme.h"

#include <QDragEnterEvent>
#include <QHBoxLayout>
#include <QLocale>
#include <QMimeData>
#include <QPainter>
#include <QShortcut>
#include <QStorageInfo>
#include <QTimer>
#include <QVBoxLayout>

#include <numeric>

namespace {
constexpr int refreshInterval = 1000;
constexpr int launcherWidth = 264;
constexpr int gaugeWidth = 340;
constexpr double megahertzPerGigahertz = 1000;

// Senkrechte Haarlinie zwischen zwei Spalten
class Divider : public QWidget
{
public:
    Divider() { setFixedWidth(1); }

protected:
    void paintEvent(QPaintEvent *) override { QPainter(this).fillRect(rect(), Theme::instance().line()); }
};
}

Window::Window(const QList<Shell> &shells, QWidget *parent)
    : QWidget(parent)
    , m_header(new Header)
    , m_launcher(new Launcher)
    , m_terminals(new Terminals(shells))
{
    setAcceptDrops(true);
    setWindowTitle(QStringLiteral("LeonOS Zentrale"));
    m_launcher->setFixedWidth(launcherWidth);
    connect(m_launcher, &Launcher::requested, this, &Window::launch);
    connect(m_launcher, &Launcher::dismissed, this, [this] { m_terminals->open(m_terminals->current()); });
    addShortcuts();

    auto *columns = new QHBoxLayout;
    columns->setSpacing(0);
    columns->addWidget(m_launcher);
    columns->addWidget(new Divider);
    columns->addWidget(m_terminals, 1);
    columns->addWidget(new Divider);
    columns->addWidget(createGauges());

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_header);
    layout->addLayout(columns, 1);

    connect(&Theme::instance(), &Theme::aboutToChange, this, [this] {
        if (isVisible() && !motion::reduced()) {
            new Dissolve(grab(), this);
        }
    });
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Window::refresh);
    timer->start(refreshInterval);
    refresh();
    m_terminals->open(0);
}

void Window::addShortcuts()
{
    // Das Terminal braucht die Tabulatortaste selbst, deshalb ein eigener Weg zur Startspalte.
    auto *start = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+0")), this);
    connect(start, &QShortcut::activated, m_launcher, &Launcher::focusFirst);
}

Terminals *Window::terminals() const
{
    return m_terminals;
}

QWidget *Window::createGauges()
{
    auto *column = new QWidget;
    column->setFixedWidth(gaugeWidth);
    auto *layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    m_cores = new CoreMap;
    m_usages = new UsageList;
    m_network = new NetworkGraph;
    m_processes = new ProcessList;
    layout->addWidget(m_cores, 5);
    layout->addWidget(m_usages);
    layout->addWidget(m_network, 3);
    layout->addWidget(m_processes, 4);
    return column;
}

void Window::refresh()
{
    m_header->refresh();
    const auto battery = metrics::battery();
    m_launcher->pulse()->setSaving(battery && battery->discharging);
    refreshProcessor();
    refreshNetwork();

    const metrics::Memory memory = metrics::parseMemory(metrics::readFile(QStringLiteral("/proc/meminfo")));
    const QStorageInfo disk(QStringLiteral("/"));
    const quint64 total = quint64(disk.bytesTotal()) / 1024;
    m_usages->setUsages({{QStringLiteral("Arbeitsspeicher"), memory.usedKiB, memory.totalKiB},
                         {QStringLiteral("Festplatte"), total - quint64(disk.bytesFree()) / 1024, total}});
    m_processes->setProcesses(metrics::largestProcesses(m_processes->capacity()));
}

void Window::refreshProcessor()
{
    const QList<metrics::CpuTimes> cpu = metrics::parseCpu(metrics::readFile(QStringLiteral("/proc/stat")));
    QList<double> loads;
    for (int core = 0; core < cpu.size(); ++core) {
        loads.append(core < m_lastCpu.size() ? metrics::load(m_lastCpu[core], cpu[core]) : 0.0);
    }
    m_lastCpu = cpu;
    m_cores->addSample(loads);
    if (!loads.isEmpty()) {
        m_launcher->pulse()->setLoad(std::accumulate(loads.begin(), loads.end(), 0.0) / double(loads.size()));
    }

    QStringList details = {QStringLiteral("%1 Kerne").arg(cpu.size())};
    if (const double clock = metrics::parseClock(metrics::readFile(QStringLiteral("/proc/cpuinfo"))); clock > 0) {
        details.append(QLocale().toString(clock / megahertzPerGigahertz, 'f', 1) + QStringLiteral(" GHz"));
    }
    if (const auto celsius = metrics::temperature()) {
        details.append(QStringLiteral("%1 °C").arg(*celsius));
    }
    m_cores->setDetail(details.join(QStringLiteral("   ")));
}

void Window::refreshNetwork()
{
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
}

void Window::paintEvent(QPaintEvent *)
{
    QPainter(this).fillRect(rect(), Theme::instance().palette().background);
}

void Window::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_revealed || motion::reduced()) {
        return;
    }
    // Beim Anmelden setzt sich die Zentrale aus Quadraten zusammen.
    m_revealed = true;
    QPixmap cover(size());
    cover.fill(Theme::instance().palette().background);
    new Dissolve(cover, this);
}

void Window::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
        m_launcher->setDropActive(true);
    }
}

void Window::dragLeaveEvent(QDragLeaveEvent *)
{
    m_launcher->setDropActive(false);
}

void Window::dropEvent(QDropEvent *event)
{
    m_launcher->setDropActive(false);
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
