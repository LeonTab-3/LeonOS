#include "metrics.h"

#include <QDir>
#include <QFile>
#include <QLocale>

#include <algorithm>

namespace metrics {

namespace {
constexpr int idleColumn = 4;
constexpr int ioWaitColumn = 5;
constexpr int lastCpuColumn = 8; // danach folgen Gastzeiten, die schon enthalten sind
constexpr int sentColumn = 8;
constexpr double step = 1024.0;

quint64 leadingNumber(const QByteArray &text)
{
    return text.simplified().split(' ').value(0).toULongLong();
}
}

QList<CpuTimes> parseCpu(const QByteArray &stat)
{
    QList<CpuTimes> cores;
    for (const QByteArray &line : stat.split('\n')) {
        const QList<QByteArray> fields = line.simplified().split(' ');
        const bool isCore = line.startsWith("cpu") && fields[0].size() > 3;
        if (!isCore || fields.size() <= ioWaitColumn) {
            continue;
        }
        CpuTimes times;
        for (int column = 1; column <= std::min<int>(lastCpuColumn, fields.size() - 1); ++column) {
            const quint64 value = fields[column].toULongLong();
            times.total += value;
            if (column != idleColumn && column != ioWaitColumn) {
                times.busy += value;
            }
        }
        cores.append(times);
    }
    return cores;
}

double load(const CpuTimes &before, const CpuTimes &after)
{
    if (after.total <= before.total || after.busy < before.busy) {
        return 0.0;
    }
    return std::min(1.0, double(after.busy - before.busy) / double(after.total - before.total));
}

Memory parseMemory(const QByteArray &meminfo)
{
    quint64 total = 0;
    quint64 available = 0;
    for (const QByteArray &line : meminfo.split('\n')) {
        const int colon = line.indexOf(':');
        if (line.startsWith("MemTotal:")) {
            total = leadingNumber(line.mid(colon + 1));
        } else if (line.startsWith("MemAvailable:")) {
            available = leadingNumber(line.mid(colon + 1));
        }
    }
    return {total - std::min(available, total), total};
}

Traffic parseTraffic(const QByteArray &netDev, const QList<QByteArray> &devices)
{
    Traffic sum;
    for (const QByteArray &line : netDev.split('\n')) {
        const int colon = line.indexOf(':');
        const QByteArray device = line.left(colon).trimmed();
        if (colon < 0 || device == "lo" || (!devices.isEmpty() && !devices.contains(device))) {
            continue;
        }
        const QList<QByteArray> fields = line.mid(colon + 1).simplified().split(' ');
        sum.received += fields.value(0).toULongLong();
        sum.sent += fields.value(sentColumn).toULongLong();
    }
    return sum;
}

Process parseProcess(int pid, const QByteArray &status)
{
    Process process;
    process.pid = pid;
    for (const QByteArray &line : status.split('\n')) {
        if (line.startsWith("Name:")) {
            process.name = QString::fromUtf8(line.mid(5).trimmed());
        } else if (line.startsWith("VmRSS:")) {
            process.residentKiB = leadingNumber(line.mid(6));
        }
    }
    return process;
}

double parseClock(const QByteArray &cpuinfo)
{
    double fastest = 0;
    for (const QByteArray &line : cpuinfo.split('\n')) {
        if (line.startsWith("cpu MHz")) {
            fastest = std::max(fastest, line.mid(line.indexOf(':') + 1).trimmed().toDouble());
        }
    }
    return fastest;
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QList<Process> largestProcesses(int count)
{
    QList<Process> all;
    const QStringList entries = QDir(QStringLiteral("/proc")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool isNumber = false;
        const int pid = entry.toInt(&isNumber);
        if (isNumber) {
            all.append(parseProcess(pid, readFile(QStringLiteral("/proc/%1/status").arg(pid))));
        }
    }
    const auto end = all.begin() + std::min<qsizetype>(count, all.size());
    std::partial_sort(all.begin(), end, all.end(), [](const Process &a, const Process &b) {
        return a.residentKiB > b.residentKiB;
    });
    return {all.begin(), end};
}

QList<QByteArray> networkCards(const QString &folder)
{
    QList<QByteArray> cards;
    for (const QString &name : QDir(folder).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (QFile::exists(QStringLiteral("%1/%2/device").arg(folder, name))) {
            cards.append(name.toUtf8());
        }
    }
    return cards;
}

std::optional<int> temperature(const QString &folder)
{
    static const QList<QByteArray> processorSensors = {"coretemp", "k10temp", "zenpower"};
    for (const QString &entry : QDir(folder).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString sensor = QStringLiteral("%1/%2/").arg(folder, entry);
        if (!processorSensors.contains(readFile(sensor + QStringLiteral("name")).trimmed())) {
            continue;
        }
        const int milli = readFile(sensor + QStringLiteral("temp1_input")).trimmed().toInt();
        if (milli > 0) {
            return milli / 1000;
        }
    }
    return std::nullopt;
}

std::optional<Battery> battery(const QString &folder)
{
    int sum = 0;
    int count = 0;
    bool discharging = false;
    for (const QString &entry : QDir(folder).entryList({QStringLiteral("BAT*")}, QDir::Dirs)) {
        const QString path = QStringLiteral("%1/%2/").arg(folder, entry);
        bool isNumber = false;
        const int percent = readFile(path + QStringLiteral("capacity")).trimmed().toInt(&isNumber);
        if (isNumber) {
            sum += percent;
            ++count;
            discharging |= readFile(path + QStringLiteral("status")).trimmed() == "Discharging";
        }
    }
    if (count == 0) {
        return std::nullopt;
    }
    return Battery{qRound(double(sum) / count), discharging};
}

QString formatUptime(const QByteArray &uptime)
{
    const int minutes = int(uptime.split(' ').value(0).toDouble()) / 60;
    const int hours = minutes / 60;
    if (hours >= 24) {
        return QStringLiteral("%1 T %2 h").arg(hours / 24).arg(hours % 24);
    }
    return hours > 0 ? QStringLiteral("%1 h %2 min").arg(hours).arg(minutes % 60) : QStringLiteral("%1 min").arg(minutes);
}

QString formatRate(double bytesPerSecond)
{
    if (bytesPerSecond >= step * step) {
        return QLocale().toString(bytesPerSecond / step / step, 'f', 1) + QStringLiteral(" MB/s");
    }
    return QStringLiteral("%1 KB/s").arg(bytesPerSecond / step, 0, 'f', 0);
}

QString formatMemory(quint64 kibibytes)
{
    const double mebibytes = double(kibibytes) / step;
    return mebibytes >= step ? QLocale().toString(mebibytes / step, 'f', 1) + QStringLiteral(" GB")
                             : QStringLiteral("%1 MB").arg(mebibytes, 0, 'f', 0);
}

}
