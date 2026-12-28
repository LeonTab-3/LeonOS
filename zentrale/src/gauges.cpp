#include "gauges.h"

#include "theme.h"

#include <QPainter>

#include <algorithm>
#include <numeric>

namespace {
constexpr int historyLength = 240;
constexpr int pitch = 5;
constexpr int dot = 4;
constexpr int tallestBand = 12;
constexpr double quietLoad = 0.02;
constexpr double alertLoad = 0.9;
constexpr double minimumScale = 64 * 1024;
constexpr int rowHeight = 26;
constexpr int usageHeight = 46;
constexpr int valueHeight = 52;

template<typename T>
void remember(QList<T> &samples, const T &sample)
{
    samples.append(sample);
    if (samples.size() > historyLength) {
        samples.removeFirst();
    }
}

double average(const QList<double> &values)
{
    return values.isEmpty() ? 0.0 : std::accumulate(values.begin(), values.end(), 0.0) / double(values.size());
}

// Fasst Kerne zusammen, wenn nicht jeder ein eigenes Band bekommen kann.
QList<double> grouped(const QList<double> &loads, int bands)
{
    QList<double> result;
    for (int band = 0; band < bands; ++band) {
        const qsizetype from = band * loads.size() / bands;
        const qsizetype to = std::max(from + 1, (band + 1) * loads.size() / bands);
        result.append(average(loads.mid(from, to - from)));
    }
    return result;
}

// Die Zentrale misst einmal je Sekunde, Messungen zurück sind also Sekunden.
QString age(qsizetype samples)
{
    return samples == 0 ? QStringLiteral("jetzt") : QStringLiteral("vor %1 s").arg(samples);
}

// Große Zahl mit kleiner Einheit dahinter
void drawValue(QPainter &painter, const QRect &area, const QString &number, const QString &unit)
{
    const Palette &colors = Theme::instance().palette();
    painter.setFont(Theme::font(48, QFont::Light));
    painter.setPen(colors.text);
    painter.drawText(area, Qt::AlignLeft | Qt::AlignVCenter, number);
    const int width = painter.fontMetrics().horizontalAdvance(number);
    painter.setFont(Theme::font(18));
    painter.setPen(colors.muted);
    painter.drawText(area.adjusted(width + 5, 0, 0, -8), Qt::AlignLeft | Qt::AlignBottom, unit);
}
}

CoreMap::CoreMap(QWidget *parent)
    : Section(QStringLiteral("Prozessor"), parent)
{
}

void CoreMap::addSample(const QList<double> &loads)
{
    remember(m_samples, loads);
    setAccessibleName(QStringLiteral("Prozessor %1 %").arg(qRound(average(loads) * 100)));
    update();
}

CoreMap::Grid CoreMap::grid() const
{
    if (m_samples.isEmpty() || m_samples.last().isEmpty()) {
        return {};
    }
    Grid grid;
    grid.area = contentRect().adjusted(0, valueHeight + 6, 0, 0);
    grid.columns = grid.area.width() / pitch;
    const int cores = int(m_samples.last().size());
    const int rows = grid.area.height() / pitch;
    // Zwischen zwei Bändern bleibt eine Zeile frei, sofern der Platz reicht.
    grid.height = std::clamp((rows + 1) / cores - 1, 1, tallestBand);
    grid.gap = grid.height > 1 ? 1 : 0;
    grid.bands = std::min(cores, (rows + grid.gap) / (grid.height + grid.gap));
    return grid;
}

void CoreMap::paintContent(QPainter &painter)
{
    const Grid bands = grid();
    if (bands.bands < 1) {
        return;
    }
    const QRect area = contentRect();
    drawValue(painter, {area.left() - 2, area.top() - 6, area.width(), valueHeight},
              QString::number(qRound(average(m_samples.last()) * 100)), QStringLiteral("%"));

    const Theme &theme = Theme::instance();
    for (int column = 0; column < bands.columns; ++column) {
        const qsizetype sample = m_samples.size() - bands.columns + column;
        const QList<double> loads = sample >= 0 ? grouped(m_samples[sample], bands.bands) : QList<double>(bands.bands, 0.0);
        for (int band = 0; band < bands.bands; ++band) {
            const int lit = loads[band] > quietLoad ? std::max(1, qRound(loads[band] * bands.height)) : 0;
            const int bottom = band * (bands.height + bands.gap) + bands.height - 1;
            for (int step = 0; step < bands.height; ++step) {
                // Je höher der Punkt, desto heller. In einer einzelnen Zeile zeigt die Farbe den Wert.
                const double level = bands.height > 1 ? double(step + 1) / bands.height : loads[band];
                painter.fillRect(bands.area.left() + column * pitch, bands.area.top() + (bottom - step) * pitch, dot, dot,
                                 theme.heat(step < lit ? 0.25 + 0.6 * level * level : 0));
            }
        }
    }
}

QString CoreMap::describe(const QPoint &position) const
{
    const Grid bands = grid();
    if (bands.bands < 1 || !bands.area.contains(position)) {
        return {};
    }
    const int column = (position.x() - bands.area.left()) / pitch;
    const int band = (position.y() - bands.area.top()) / pitch / (bands.height + bands.gap);
    const qsizetype sample = m_samples.size() - bands.columns + column;
    if (sample < 0 || sample >= m_samples.size() || band >= bands.bands) {
        return {};
    }
    const QList<double> &loads = m_samples[sample];
    const qsizetype first = band * loads.size() / bands.bands;
    const qsizetype last = std::max(first, (band + 1) * loads.size() / bands.bands - 1);
    const QString cores = first == last ? QStringLiteral("Kern %1").arg(first + 1)
                                        : QStringLiteral("Kerne %1 bis %2").arg(first + 1).arg(last + 1);
    return QStringLiteral("%1: %2 %, %3").arg(cores).arg(qRound(grouped(loads, bands.bands)[band] * 100)).arg(age(m_samples.size() - 1 - sample));
}

UsageList::UsageList(QWidget *parent)
    : Section(QStringLiteral("Speicher"), parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void UsageList::setUsages(const QList<Usage> &usages)
{
    if (usages.size() != m_usages.size()) {
        updateGeometry();
    }
    m_usages = usages;
    QStringList spoken;
    for (const Usage &usage : usages) {
        spoken.append(QStringLiteral("%1 %2 von %3").arg(usage.label, metrics::formatMemory(usage.usedKiB), metrics::formatMemory(usage.totalKiB)));
    }
    setAccessibleDescription(spoken.join(QStringLiteral(", ")));
    update();
}

QSize UsageList::sizeHint() const
{
    return {0, height() - contentRect().height() + int(m_usages.size()) * usageHeight - 8};
}

void UsageList::paintContent(QPainter &painter)
{
    const Palette &colors = Theme::instance().palette();
    const QRect area = contentRect();
    for (int index = 0; index < m_usages.size(); ++index) {
        const Usage &usage = m_usages[index];
        const QRect row(area.left(), area.top() + index * usageHeight, area.width(), 22);
        const double share = usage.totalKiB ? double(usage.usedKiB) / double(usage.totalKiB) : 0;
        painter.setFont(Theme::font(14));
        painter.setPen(colors.muted);
        painter.drawText(row, Qt::AlignLeft | Qt::AlignVCenter, usage.label);
        const QString total = QStringLiteral(" / %1").arg(metrics::formatMemory(usage.totalKiB));
        painter.drawText(row, Qt::AlignRight | Qt::AlignVCenter, total);
        painter.setPen(colors.text);
        painter.drawText(row.adjusted(0, 0, -painter.fontMetrics().horizontalAdvance(total), 0), Qt::AlignRight | Qt::AlignVCenter,
                         metrics::formatMemory(usage.usedKiB));

        const int steps = area.width() / pitch;
        const int lit = qRound(share * steps);
        for (int step = 0; step < steps; ++step) {
            const QColor color = share >= alertLoad ? colors.alert : colors.accent;
            painter.fillRect(area.left() + step * pitch, row.bottom() + 5, dot, dot, step < lit ? color : Theme::instance().heat(0));
        }
    }
}

NetworkGraph::NetworkGraph(QWidget *parent)
    : Section(QStringLiteral("Netzwerk"), parent)
{
}

void NetworkGraph::addSample(double received, double sent)
{
    remember(m_samples, QPointF(received, sent));
    setDetail(QStringLiteral("↓ %1   ↑ %2").arg(metrics::formatRate(received), metrics::formatRate(sent)));
}

void NetworkGraph::paintContent(QPainter &painter)
{
    const QRect area = contentRect();
    const int columns = area.width() / pitch;
    const int half = area.height() / pitch / 2;
    if (half < 1) {
        return;
    }
    const QList<QPointF> visible = m_samples.mid(std::max<qsizetype>(0, m_samples.size() - columns));
    double peak = minimumScale;
    for (const QPointF &sample : visible) {
        peak = std::max({peak, sample.x(), sample.y()});
    }
    const Palette &colors = Theme::instance().palette();
    const QColor idle = Theme::instance().heat(0);
    const auto dots = [peak, half](double value) { return value > 0 ? std::max(1, qRound(value / peak * half)) : 0; };
    for (int column = 0; column < columns; ++column) {
        const qsizetype sample = visible.size() - columns + column;
        const QPointF value = sample >= 0 ? visible[sample] : QPointF();
        const int received = dots(value.x());
        const int sent = dots(value.y());
        const int x = area.left() + column * pitch;
        for (int step = 0; step < half; ++step) {
            painter.fillRect(x, area.top() + (half - 1 - step) * pitch, dot, dot, step < received ? colors.accent : idle);
            painter.fillRect(x, area.top() + (half + step) * pitch + 4, dot, dot, step < sent ? colors.muted : idle);
        }
    }
}

QString NetworkGraph::describe(const QPoint &position) const
{
    const QRect area = contentRect();
    const int columns = area.width() / pitch;
    const qsizetype sample = m_samples.size() - columns + (position.x() - area.left()) / pitch;
    if (!area.contains(position) || sample < 0 || sample >= m_samples.size()) {
        return {};
    }
    return QStringLiteral("Empfang %1, Versand %2, %3")
        .arg(metrics::formatRate(m_samples[sample].x()), metrics::formatRate(m_samples[sample].y()), age(m_samples.size() - 1 - sample));
}

ProcessList::ProcessList(QWidget *parent)
    : Section(QStringLiteral("Prozesse"), parent)
{
    setDetail(QStringLiteral("nach Speicher"));
}

int ProcessList::capacity() const
{
    return std::max(0, contentRect().height() / rowHeight);
}

void ProcessList::setProcesses(const QList<metrics::Process> &processes)
{
    m_processes = processes;
    QStringList spoken;
    for (const metrics::Process &process : processes) {
        spoken.append(QStringLiteral("%1 %2").arg(process.name, metrics::formatMemory(process.residentKiB)));
    }
    setAccessibleDescription(spoken.join(QStringLiteral(", ")));
    update();
}

void ProcessList::paintContent(QPainter &painter)
{
    const Palette &colors = Theme::instance().palette();
    const QRect area = contentRect();
    painter.setFont(Theme::font(14));
    for (int index = 0; index < std::min<int>(capacity(), m_processes.size()); ++index) {
        const QRect row(area.left(), area.top() + index * rowHeight, area.width(), rowHeight);
        const metrics::Process &process = m_processes[index];
        painter.setPen(colors.text);
        painter.drawText(row, Qt::AlignVCenter | Qt::AlignLeft, process.name);
        painter.setPen(colors.muted);
        painter.drawText(row, Qt::AlignVCenter | Qt::AlignRight, metrics::formatMemory(process.residentKiB));
    }
}
