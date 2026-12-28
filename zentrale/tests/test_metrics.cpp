#include "metrics.h"

#include <QTest>

using namespace metrics;

class TestMetrics : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cpuSkipsSummaryAndReadsEveryCore()
    {
        const auto cores = parseCpu("cpu  9 9 9 9 9 9 9 9 0 0\ncpu0 10 0 10 70 10 0 0 0 5 0\ncpu1 0 0 0 100 0 0 0 0 0 0\nintr 5\n");
        QCOMPARE(cores.size(), 2);
        QCOMPARE(cores[0].busy, 20u);
        QCOMPARE(cores[0].total, 100u);
    }

    void cpuIgnoresBrokenInput()
    {
        QVERIFY(parseCpu("").isEmpty());
        QVERIFY(parseCpu("cpu0 1 2").isEmpty());
    }

    void loadIsShareOfBusyTime()
    {
        QCOMPARE(load({20, 100}, {70, 200}), 0.5);
        QCOMPARE(load({20, 100}, {20, 100}), 0.0);
        QCOMPARE(load({50, 100}, {20, 200}), 0.0);
    }

    void memoryUsesAvailableInsteadOfFree()
    {
        const auto memory = parseMemory("MemTotal: 1000 kB\nMemFree: 100 kB\nMemAvailable: 600 kB\n");
        QCOMPARE(memory.totalKiB, 1000u);
        QCOMPARE(memory.usedKiB, 400u);
        QCOMPARE(parseMemory("").totalKiB, 0u);
    }

    void trafficSumsDevicesWithoutLoopback()
    {
        const auto traffic = parseTraffic("Inter-| Receive\n face |bytes\n    lo: 999 0 0 0 0 0 0 0 999 0\n  eth0: 100 1 0 0 0 0 0 0 50 1\n wlan0:20 1 0 0 0 0 0 0 5 1\n");
        QCOMPARE(traffic.received, 120u);
        QCOMPARE(traffic.sent, 55u);
    }

    void processReadsNameAndMemory()
    {
        const auto process = parseProcess(7, "Name:\tfirefox\nVmRSS:\t  2048 kB\n");
        QCOMPARE(process.name, QStringLiteral("firefox"));
        QCOMPARE(process.residentKiB, 2048u);
    }

    void largestProcessesAreSortedAndLimited()
    {
        const auto processes = largestProcesses(2);
        QVERIFY(!processes.isEmpty() && processes.size() <= 2);
        QVERIFY(processes.first().residentKiB >= processes.last().residentKiB);
        QVERIFY(largestProcesses(0).isEmpty());
    }

    void valuesAreReadable()
    {
        QCOMPARE(formatRate(2048), QStringLiteral("2 KB/s"));
        QCOMPARE(formatRate(3.5 * 1024 * 1024), QStringLiteral("3.5 MB/s"));
        QCOMPARE(formatMemory(2048), QStringLiteral("2 MB"));
        QCOMPARE(formatMemory(1536 * 1024), QStringLiteral("1.5 GB"));
    }

    void missingFileIsEmpty() { QVERIFY(readFile(QStringLiteral("/gibt/es/nicht")).isEmpty()); }
};

QTEST_GUILESS_MAIN(TestMetrics)
#include "test_metrics.moc"
