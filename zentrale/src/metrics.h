#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

#include <optional>

// Messwerte aus /proc. Die parse-Funktionen sind frei von Seiteneffekten.
namespace metrics {

struct CpuTimes {
    quint64 busy = 0;
    quint64 total = 0;
};

struct Memory {
    quint64 usedKiB = 0;
    quint64 totalKiB = 0;
};

struct Traffic {
    quint64 received = 0;
    quint64 sent = 0;
};

struct Process {
    int pid = 0;
    QString name;
    quint64 residentKiB = 0;
};

struct Battery {
    int percent = 0;
    bool discharging = false;
};

QList<CpuTimes> parseCpu(const QByteArray &stat);
double load(const CpuTimes &before, const CpuTimes &after);
Memory parseMemory(const QByteArray &meminfo);
Traffic parseTraffic(const QByteArray &netDev);
Process parseProcess(int pid, const QByteArray &status);

// Takt des schnellsten Kerns in MHz, 0 wenn unbekannt.
double parseClock(const QByteArray &cpuinfo);

QByteArray readFile(const QString &path);
QList<Process> largestProcesses(int count);
std::optional<int> temperature(const QString &folder = QStringLiteral("/sys/class/hwmon"));
std::optional<Battery> battery(const QString &folder = QStringLiteral("/sys/class/power_supply"));
QString formatUptime(const QByteArray &uptime);
QString formatRate(double bytesPerSecond);
QString formatMemory(quint64 kibibytes);

}
