#include "gauges.h"

#include "theme.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <numeric>

namespace {
constexpr int minimumPetals = 12;
constexpr double alertLoad = 0.85;
constexpr int memorySegments = 32;
constexpr int historyLength = 60;
constexpr double minimumScale = 64 * 1024;
constexpr int rowHeight = 22;

QColor loadColor(double load)
{
    const Palette &colors = Theme::instance().palette();
    return load >= alertLoad ? colors.alert : colors.accent;
}

QPainterPath petal(double inner, double length, double width)
{
    QPainterPath path;
    path.moveTo(0, -inner);
    path.cubicTo(width, -inner - length * 0.3, width * 0.7, -inner - length * 0.85, 0, -inner - length);
    path.cubicTo(-width * 0.7, -inner - length * 0.85, -width, -inner - length * 0.3, 0, -inner);
    return path;
}
}

ManeGauge::ManeGauge(QWidget *parent)
    : Panel(QStringLiteral("PROZESSOR"), parent)
{
}

void ManeGauge::setLoads(const QList<double> &loads)
{
    m_loads = loads;
    setNote(QStringLiteral("%1 KERNE").arg(loads.size()));
}

void ManeGauge::paintContent(QPainter &painter)
{
    if (m_loads.isEmpty()) {
        return;
    }
    const QRectF area = contentRect();
    const double radius = std::min(area.width(), area.height()) / 2;
    const double inner = radius * 0.46;
    const double length = radius - inner;
    // Bei wenigen Kernen bekommt jeder mehrere Blätter, damit die Mähne voll bleibt.
    const int cores = int(m_loads.size());
    const int petals = cores * ((minimumPetals + cores - 1) / cores);
    const double angle = 360.0 / petals;
    const double width = std::min(length * 0.5, inner * 4.2 / petals + 2);
    const double average = std::accumulate(m_loads.begin(), m_loads.end(), 0.0) / double(m_loads.size());

    painter.save();
    painter.translate(area.center());
    for (int index = 0; index < petals; ++index) {
        const double load = m_loads[index % cores];
        painter.setPen(QPen(Theme::instance().faded(0.35), 1));
        painter.setBrush(Theme::instance().faded(0.07));
        painter.drawPath(petal(inner, length, width));
        painter.setPen(Qt::NoPen);
        painter.setBrush(loadColor(load));
        painter.drawPath(petal(inner, length * std::max(load, 0.04), width * (0.35 + 0.65 * load)));
        painter.rotate(angle);
    }
    painter.restore();

    painter.setPen(Theme::instance().palette().bright);
    painter.setFont(Theme::font(std::max(10.0, inner * 0.36), true));
    painter.drawText(area, Qt::AlignCenter, QStringLiteral("%1%").arg(qRound(average * 100)));
}

MemoryBar::MemoryBar(QWidget *parent)
    : Panel(QStringLiteral("SPEICHER"), parent)
{
}

void MemoryBar::setMemory(const metrics::Memory &memory)
{
    m_share = memory.totalKiB ? double(memory.usedKiB) / double(memory.totalKiB) : 0;
    setNote(QStringLiteral("%1 / %2").arg(metrics::formatMemory(memory.usedKiB), metrics::formatMemory(memory.totalKiB)));
}

void MemoryBar::paintContent(QPainter &painter)
{
    const QRectF area = contentRect();
    const double pitch = area.width() / memorySegments;
    for (int index = 0; index < memorySegments; ++index) {
        const double position = double(index) / memorySegments;
        const QRectF segment(area.left() + index * pitch, area.top(), pitch - 3, area.height());
        painter.fillRect(segment, position < m_share ? loadColor(position) : Theme::instance().faded(0.12));
    }
}

NetworkGraph::NetworkGraph(QWidget *parent)
    : Panel(QStringLiteral("NETZ"), parent)
{
}

void NetworkGraph::addSample(double received, double sent)
{
    m_samples.append(QPointF(received, sent));
    if (m_samples.size() > historyLength) {
        m_samples.removeFirst();
    }
    setNote(QStringLiteral("↓ %1  ↑ %2").arg(metrics::formatRate(received), metrics::formatRate(sent)));
}

void NetworkGraph::paintContent(QPainter &painter)
{
    const QRectF area = contentRect();
    const double middle = area.center().y();
    painter.setPen(QPen(Theme::instance().faded(0.3), 1));
    painter.drawLine(QPointF(area.left(), middle), QPointF(area.right(), middle));

    double peak = minimumScale;
    for (const QPointF &sample : std::as_const(m_samples)) {
        peak = std::max({peak, sample.x(), sample.y()});
    }
    const double pitch = area.width() / historyLength;
    const double start = area.right() - double(m_samples.size()) * pitch;
    for (int index = 0; index < m_samples.size(); ++index) {
        const double x = start + index * pitch;
        const double up = m_samples[index].x() / peak * area.height() / 2;
        const double down = m_samples[index].y() / peak * area.height() / 2;
        painter.fillRect(QRectF(x, middle - up, pitch - 1.5, up), Theme::instance().palette().accent);
        painter.fillRect(QRectF(x, middle, pitch - 1.5, down), Theme::instance().palette().alert);
    }
}

ProcessList::ProcessList(QWidget *parent)
    : Panel(QStringLiteral("GRÖSSTE PROZESSE"), parent)
{
}

int ProcessList::capacity() const
{
    return std::max(0, contentRect().height() / rowHeight);
}

void ProcessList::setProcesses(const QList<metrics::Process> &processes)
{
    m_processes = processes;
    update();
}

void ProcessList::paintContent(QPainter &painter)
{
    const QRect area = contentRect();
    painter.setFont(Theme::font(9));
    for (int index = 0; index < std::min<int>(capacity(), m_processes.size()); ++index) {
        const QRect row(area.left(), area.top() + index * rowHeight, area.width(), rowHeight);
        const metrics::Process &process = m_processes[index];
        painter.setPen(Theme::instance().palette().bright);
        painter.drawText(row, Qt::AlignVCenter | Qt::AlignLeft, process.name);
        painter.setPen(Theme::instance().palette().accent);
        painter.drawText(row, Qt::AlignVCenter | Qt::AlignRight, metrics::formatMemory(process.residentKiB));
    }
}
