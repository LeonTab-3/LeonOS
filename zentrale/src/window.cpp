#include "window.h"

#include "gauges.h"
#include "header.h"
#include "launcher.h"
#include "motion.h"
#include "reveal.h"
#include "terminals.h"
#include "theme.h"

#include <QApplication>
#include <QCloseEvent>
#include <QCursor>
#include <QDragEnterEvent>
#include <QHBoxLayout>
#include <QLocale>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QProcess>
#include <QShortcut>
#include <QStorageInfo>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>
#include <utility>

namespace {
constexpr int refreshInterval = 1000;
constexpr int launcherWidth = 292;
constexpr int gaugeWidth = 340;
constexpr int roomForGauges = 1200;
constexpr int margin = 16;
constexpr int gap = 14;
constexpr double megahertzPerGigahertz = 1000;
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
    columns->setSpacing(gap);
    columns->addWidget(m_launcher);
    columns->addWidget(m_terminals, 1);
    columns->addWidget(m_gauges = createGauges());

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(margin, margin, margin, margin);
    layout->setSpacing(gap);
    // Die Größe bestimmt der Bildschirm, nicht der Inhalt.
    layout->setSizeConstraint(QLayout::SetNoConstraint);
    layout->addWidget(m_header);
    layout->addLayout(columns, 1);
    watchGlass();
    styleToolTips();

    connect(&Theme::instance(), &Theme::aboutToChange, this, [this] {
        if (isVisible() && !motion::reduced()) {
            new Reveal(grab(), mapFromGlobal(QCursor::pos()), this);
        }
    });
    connect(&Theme::instance(), &Theme::changed, this, [this] {
        m_scene.invalidateBackground();
        m_sceneOutdated = true;
        styleToolTips();
        update();
        // Der Hintergrund hinter der Leiste gehört zu Plasma und wechselt mit.
        if (QGuiApplication::platformName() == QLatin1String("wayland")) {
            QProcess::startDetached(QStringLiteral("plasma-apply-wallpaperimage"), {Theme::instance().wallpaper()});
        }
    });

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Window::refresh);
    timer->start(refreshInterval);
    refresh();
}

// Hinweise sind eigene Fenster und hätten sonst eckige Kästen.
void Window::styleToolTips()
{
    const Palette &colors = Theme::instance().palette();
    qApp->setStyleSheet(QStringLiteral("QToolTip { color: %1; background-color: %2; border: 1px solid %3;"
                                       " border-radius: 10px; padding: 6px 10px; }")
                            .arg(colors.text.name(), colors.raised.name(), Theme::instance().line().name()));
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
    layout->setSpacing(gap);
    m_cores = new CoreMap;
    m_usages = new UsageList;
    m_network = new NetworkGraph;
    m_processes = new ProcessList;
    layout->addWidget(m_cores, 4);
    layout->addWidget(m_usages);
    layout->addWidget(m_network, 3);
    layout->addWidget(m_processes, 4);
    return column;
}

// Hinter einem Spiel oder Film sieht die Zentrale niemand.
bool Window::isCovered() const
{
    return isVisible() && windowHandle() && !windowHandle()->isExposed();
}

void Window::refresh()
{
    // Der Verlauf braucht jede Sekunde einen Wert, alles andere nur, wenn jemand hinsieht.
    refreshProcessor();
    refreshNetwork();
    if (!isCovered()) {
        refreshDetails();
    }
}

void Window::refreshDetails()
{
    m_header->refresh();
    QStringList details = {QStringLiteral("%1 Kerne").arg(m_lastCpu.size())};
    if (const double clock = metrics::parseClock(metrics::readFile(QStringLiteral("/proc/cpuinfo"))); clock > 0) {
        details.append(QLocale().toString(clock / megahertzPerGigahertz, 'f', 1) + QStringLiteral(" GHz"));
    }
    if (const auto celsius = metrics::temperature()) {
        details.append(QStringLiteral("%1 °C").arg(*celsius));
    }
    m_cores->setDetail(details.join(QStringLiteral("   ")));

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
}

void Window::refreshNetwork()
{
    const metrics::Traffic traffic = metrics::parseTraffic(metrics::readFile(QStringLiteral("/proc/net/dev")), metrics::networkCards());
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

// Bewegt sich eine Glasfläche, ändert sich das Bild unter ihr.
void Window::watchGlass()
{
    for (QWidget *widget : findChildren<QWidget *>()) {
        if (glass::isMarked(widget)) {
            widget->installEventFilter(this);
        }
    }
}

bool Window::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::Resize:
    case QEvent::Move:
    case QEvent::Show:
    case QEvent::Hide:
        m_sceneOutdated = true;
        update();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

const QPixmap &Window::scene()
{
    if (m_sceneOutdated || m_scene.pixmap().deviceIndependentSize().toSize() != size()) {
        m_scene.render(this);
        m_sceneOutdated = false;
        const QRectF area(m_terminals->mapTo(this, QPoint()), m_terminals->size());
        const double ratio = m_scene.pixmap().devicePixelRatio();
        m_terminals->setBackdrop(m_scene.pixmap().copy(QRectF(area.topLeft() * ratio, area.size() * ratio).toRect()));
    }
    return m_scene.pixmap();
}

void Window::paintEvent(QPaintEvent *event)
{
    if (!std::exchange(m_started, true)) {
        // Erst jetzt steht die Größe fest. Früher gestartet bräche die Begrüßung im Terminal falsch um.
        QMetaObject::invokeMethod(this, [this] { m_terminals->open(std::max(0, m_terminals->current())); }, Qt::QueuedConnection);
    }
    const QPixmap &image = scene();
    const double ratio = image.devicePixelRatio();
    QPainter painter(this);
    for (const QRect &area : event->region()) {
        painter.drawPixmap(QRectF(area), image, QRectF(area.x() * ratio, area.y() * ratio, area.width() * ratio, area.height() * ratio));
    }
}

void Window::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_revealed || motion::reduced()) {
        return;
    }
    // Beim Anmelden wächst die Zentrale als Blase aus dem Hintergrund.
    m_revealed = true;
    scene();
    new Reveal(m_scene.background(), rect().center(), this);
}

void Window::closeEvent(QCloseEvent *event)
{
    QWidget::closeEvent(event);
    Q_EMIT dismissed();
}

void Window::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // Auf schmalen Bildschirmen gehört der Platz den Terminals.
    m_gauges->setVisible(width() >= roomForGauges);
}

void Window::showStartFailure(const QString &program)
{
    auto *box = new QMessageBox(QMessageBox::Warning, windowTitle(),
                                QStringLiteral("„%1“ lässt sich nicht starten. Vielleicht wurde das Programm entfernt.").arg(program),
                                QMessageBox::Ok, this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->show();
}

void Window::dragEnterEvent(QDragEnterEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (std::any_of(urls.begin(), urls.end(), [](const QUrl &url) { return url.isLocalFile(); })) {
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
