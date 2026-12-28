#include "gauges.h"

#include "theme.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <numeric>

namespace {
// Ein Wert je Sekunde, die Verläufe zeigen also die letzten zwei Minuten.
constexpr int historyLength = 120;
constexpr double alertLoad = 0.9;
constexpr double minimumScale = 64 * 1024;
constexpr int processorBubble = 112;
constexpr int usageBubble = 58;
constexpr int usageHeight = 72;
constexpr int rowHeight = 30;
constexpr int capsuleWidth = 8;
constexpr int capsuleGap = 5;
constexpr int historyHeight = 64;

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

// Fasst Kerne zusammen, wenn nicht jeder eine eigene Kapsel bekommen kann.
QList<double> grouped(const QList<double> &loads, int groups)
{
    QList<double> result;
    for (int group = 0; group < groups; ++group) {
        const qsizetype from = group * loads.size() / groups;
        const qsizetype to = std::max(from + 1, (group + 1) * loads.size() / groups);
        result.append(average(loads.mid(from, to - from)));
    }
    return result;
}

// Die Zentrale misst einmal je Sekunde, Messungen zurück sind also Sekunden.
QString age(qsizetype samples)
{
    return samples == 0 ? QStringLiteral("jetzt") : QStringLiteral("vor %1 s").arg(samples);
}

qsizetype sampleAt(const QRect &area, int x, qsizetype count)
{
    const double share = double(x - area.left()) / std::max(1, area.width() - 1);
    return count - historyLength + qRound(share * (historyLength - 1));
}

// Weiche Fläche unter einer Kurve. Werte liegen zwischen 0 und 1, der neueste steht rechts.
void paintCurve(QPainter &painter, const QRectF &area, const QList<double> &values, const QColor &color, bool downwards)
{
    if (values.size() < 2) {
        return;
    }
    const double step = area.width() / (historyLength - 1);
    const double base = downwards ? area.top() : area.bottom();
    const auto point = [&](qsizetype index) {
        const double reach = std::clamp(values[index], 0.0, 1.0) * (area.height() - 2);
        return QPointF(area.right() - double(values.size() - 1 - index) * step, downwards ? base + 1 + reach : base - 1 - reach);
    };
    QPainterPath line(point(0));
    for (qsizetype index = 1; index < values.size(); ++index) {
        const QPointF from = point(index - 1);
        const QPointF to = point(index);
        const double middle = (from.x() + to.x()) / 2;
        line.cubicTo({middle, from.y()}, {middle, to.y()}, to);
    }
    QPainterPath body = line;
    body.lineTo(area.right(), base);
    body.lineTo(point(0).x(), base);
    body.closeSubpath();
    QLinearGradient shade(0, downwards ? area.bottom() : area.top(), 0, base);
    QColor strong = color;
    strong.setAlphaF(0.50F);
    QColor weak = color;
    weak.setAlphaF(0.04F);
    shade.setColorAt(0, strong);
    shade.setColorAt(1, weak);
    painter.fillPath(body, shade);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(line);
}
}

CoreMap::CoreMap(QWidget *parent)
    : Section(QStringLiteral("Prozessor"), parent)
    , m_level(this)
{
}

QSize CoreMap::sizeHint() const
{
    return {0, height() - contentRect().height() + processorBubble + historyHeight + 16};
}

QSize CoreMap::minimumSizeHint() const
{
    return {0, height() - contentRect().height() + processorBubble};
}

void CoreMap::addSample(const QList<double> &loads)
{
    m_loads = loads;
    const double load = average(loads);
    remember(m_history, load);
    m_level.set(load);
    setAccessibleName(QStringLiteral("Prozessor %1 %").arg(qRound(load * 100)));
    update();
}

QRect CoreMap::coreArea() const
{
    return contentRect().adjusted(processorBubble + 20, 62, 0, 0).intersected({0, 0, width(), contentRect().top() + processorBubble - 2});
}

QRect CoreMap::historyArea() const
{
    return contentRect().adjusted(0, processorBubble + 14, 0, 0);
}

int CoreMap::capsules() const
{
    return std::min(int(m_loads.size()), (coreArea().width() + capsuleGap) / (capsuleWidth + capsuleGap));
}

void CoreMap::paintContent(QPainter &painter)
{
    painter.setRenderHint(QPainter::Antialiasing);
    const Theme &theme = Theme::instance();
    const Palette &colors = theme.palette();
    const QRect area = contentRect();
    paintBubble(painter, QRectF(area.left(), area.top(), processorBubble, processorBubble), m_level.value(), m_level.phase());

    const QRect value(area.left() + processorBubble + 18, area.top() - 2, area.width() - processorBubble - 18, 56);
    const QString number = QString::number(qRound(m_level.value() * 100));
    painter.setFont(Theme::font(46, QFont::Light));
    painter.setPen(colors.text);
    painter.drawText(value, Qt::AlignLeft | Qt::AlignVCenter, number);
    const int width = painter.fontMetrics().horizontalAdvance(number);
    painter.setFont(Theme::font(18, QFont::Medium));
    painter.setPen(colors.muted);
    painter.drawText(value.adjusted(width + 6, 0, 0, -9), Qt::AlignLeft | Qt::AlignBottom, QStringLiteral("%"));

    const QRect cores = coreArea();
    painter.setPen(Qt::NoPen);
    const QList<double> loads = capsules() > 0 ? grouped(m_loads, capsules()) : QList<double>();
    for (int index = 0; index < loads.size(); ++index) {
        const QRectF shell(cores.left() + index * (capsuleWidth + capsuleGap), cores.top(), capsuleWidth, cores.height());
        painter.setBrush(theme.lift(0.10));
        painter.drawRoundedRect(shell, capsuleWidth / 2.0, capsuleWidth / 2.0);
        const double filled = std::max<double>(capsuleWidth, loads[index] * shell.height());
        painter.setBrush(theme.heat(loads[index]));
        painter.drawRoundedRect(QRectF(shell.left(), shell.bottom() - filled, capsuleWidth, filled), capsuleWidth / 2.0, capsuleWidth / 2.0);
    }
    if (historyArea().height() >= 20) {
        paintCurve(painter, historyArea(), m_history, colors.accent, false);
    }
}

QString CoreMap::describe(const QPoint &position) const
{
    if (const QRect cores = coreArea(); cores.contains(position)) {
        const int groups = capsules();
        const int group = (position.x() - cores.left()) / (capsuleWidth + capsuleGap);
        if (group >= groups) {
            return {};
        }
        const qsizetype first = group * m_loads.size() / groups;
        const qsizetype last = std::max(first, (group + 1) * m_loads.size() / groups - 1);
        const QString name = first == last ? QStringLiteral("Kern %1").arg(first + 1)
                                           : QStringLiteral("Kerne %1 bis %2").arg(first + 1).arg(last + 1);
        return QStringLiteral("%1: %2 %").arg(name).arg(qRound(grouped(m_loads, groups)[group] * 100));
    }
    const QRect history = historyArea();
    const qsizetype sample = sampleAt(history, position.x(), m_history.size());
    if (!history.contains(position) || sample < 0 || sample >= m_history.size()) {
        return {};
    }
    return QStringLiteral("%1 %, %2").arg(qRound(m_history[sample] * 100)).arg(age(m_history.size() - 1 - sample));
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
    while (m_levels.size() < usages.size()) {
        m_levels.append(Level(this));
    }
    QStringList spoken;
    for (int index = 0; index < usages.size(); ++index) {
        const Usage &usage = usages[index];
        m_levels[index].set(usage.totalKiB ? double(usage.usedKiB) / double(usage.totalKiB) : 0);
        spoken.append(QStringLiteral("%1 %2 von %3").arg(usage.label, metrics::formatMemory(usage.usedKiB), metrics::formatMemory(usage.totalKiB)));
    }
    setAccessibleDescription(spoken.join(QStringLiteral(", ")));
    update();
}

QSize UsageList::sizeHint() const
{
    return {0, height() - contentRect().height() + int(m_usages.size()) * usageHeight - (usageHeight - usageBubble)};
}

void UsageList::paintContent(QPainter &painter)
{
    painter.setRenderHint(QPainter::Antialiasing);
    const Palette &colors = Theme::instance().palette();
    const QRect area = contentRect();
    for (int index = 0; index < m_usages.size(); ++index) {
        const Usage &usage = m_usages[index];
        const Level &level = m_levels[index];
        const QRect bubble(area.left(), area.top() + index * usageHeight, usageBubble, usageBubble);
        paintBubble(painter, bubble, level.value(), level.phase());
        const QRect text(bubble.right() + 16, bubble.top() + 8, area.right() - bubble.right() - 16, 22);
        painter.setFont(Theme::font(14, QFont::DemiBold));
        painter.setPen(colors.text);
        painter.drawText(text, Qt::AlignLeft | Qt::AlignVCenter, usage.label);
        painter.setPen(level.value() >= alertLoad ? colors.alert : colors.text);
        painter.drawText(text, Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("%1 %").arg(qRound(level.value() * 100)));
        painter.setFont(Theme::font(13, QFont::Medium));
        painter.setPen(colors.muted);
        painter.drawText(text.translated(0, 22), Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("%1 von %2").arg(metrics::formatMemory(usage.usedKiB), metrics::formatMemory(usage.totalKiB)));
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
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF area = contentRect();
    if (area.height() < 30) {
        return;
    }
    double peak = minimumScale;
    for (const QPointF &sample : std::as_const(m_samples)) {
        peak = std::max({peak, sample.x(), sample.y()});
    }
    QList<double> received;
    QList<double> sent;
    for (const QPointF &sample : std::as_const(m_samples)) {
        received.append(sample.x() / peak);
        sent.append(sample.y() / peak);
    }
    const Palette &colors = Theme::instance().palette();
    // Der Empfang bekommt mehr Platz, dort passiert meist mehr.
    const double middle = area.top() + area.height() * 0.62;
    paintCurve(painter, {area.left(), area.top(), area.width(), middle - area.top() - 1}, received, colors.ramp[0], false);
    paintCurve(painter, {area.left(), middle + 1, area.width(), area.bottom() - middle - 1}, sent, colors.ramp[1], true);
}

QString NetworkGraph::describe(const QPoint &position) const
{
    const QRect area = contentRect();
    const qsizetype sample = sampleAt(area, position.x(), m_samples.size());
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
    painter.setRenderHint(QPainter::Antialiasing);
    const Theme &theme = Theme::instance();
    const QRect area = contentRect();
    const quint64 largest = m_processes.isEmpty() ? 1 : std::max<quint64>(1, m_processes.first().residentKiB);
    painter.setFont(Theme::font(13, QFont::Medium));
    for (int index = 0; index < std::min<int>(capacity(), m_processes.size()); ++index) {
        const metrics::Process &process = m_processes[index];
        const QRect row(area.left(), area.top() + index * rowHeight, area.width(), rowHeight - 4);
        // Die Kapsel hinter dem Namen zeigt den Anteil am größten Prozess.
        const double share = double(process.residentKiB) / double(largest);
        QColor fill = theme.palette().accent;
        fill.setAlphaF(0.22F);
        QPainterPath capsule;
        capsule.addRoundedRect(row, row.height() / 2.0, row.height() / 2.0);
        painter.fillPath(capsule, theme.lift(0.05));
        QPainterPath filled;
        filled.addRect(QRectF(row.left(), row.top(), row.width() * share, row.height()));
        painter.fillPath(capsule.intersected(filled), fill);
        const QRect text = row.adjusted(12, 0, -12, 0);
        painter.setPen(theme.palette().text);
        painter.drawText(text, Qt::AlignVCenter | Qt::AlignLeft, process.name);
        painter.setPen(theme.palette().muted);
        painter.drawText(text, Qt::AlignVCenter | Qt::AlignRight, metrics::formatMemory(process.residentKiB));
    }
}
