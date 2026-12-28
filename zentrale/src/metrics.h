#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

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

QList<CpuTimes> parseCpu(const QByteArray &stat);
double load(const CpuTimes &before, const CpuTimes &after);
Memory parseMemory(const QByteArray &meminfo);
Traffic parseTraffic(const QByteArray &netDev);
Process parseProcess(int pid, const QByteArray &status);

QByteArray readFile(const QString &path);
QList<Process> largestProcesses(int count);
QString formatRate(double bytesPerSecond);
QString formatMemory(quint64 kibibytes);

}
