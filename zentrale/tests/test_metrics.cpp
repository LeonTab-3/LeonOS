#include "metrics.h"

#include <QDir>
#include <QLocale>
#include <QTemporaryDir>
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

    void trafficThroughATunnelCountsOnce()
    {
        // Dieselben Bytes laufen durch das VPN und durch die Netzwerkkarte.
        const QByteArray table = " wlan0: 100 0 0 0 0 0 0 0 50 0\n  tun0: 90 0 0 0 0 0 0 0 40 0\n";
        QCOMPARE(parseTraffic(table, {QByteArrayLiteral("wlan0")}).received, 100u);
        QCOMPARE(parseTraffic(table, {QByteArrayLiteral("wlan0")}).sent, 50u);
        // Ohne bekannte Netzwerkkarte zählt alles, damit die Anzeige nicht tot ist.
        QCOMPARE(parseTraffic(table, {}).received, 190u);
    }

    void networkCardsAreTheOnesWithADevice()
    {
        const QTemporaryDir folder;
        QVERIFY(QDir(folder.path()).mkpath(QStringLiteral("wlan0/device")));
        QVERIFY(QDir(folder.path()).mkpath(QStringLiteral("tun0")));
        QCOMPARE(networkCards(folder.path()), QList<QByteArray>({QByteArrayLiteral("wlan0")}));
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

    void clockIsTheFastestCore()
    {
        QCOMPARE(parseClock("processor: 0\ncpu MHz\t\t: 1800.000\nprocessor: 1\ncpu MHz\t\t: 4200.500\n"), 4200.5);
        QCOMPARE(parseClock(""), 0.0);
    }

    void temperatureComesFromTheProcessorSensor()
    {
        QTemporaryDir folder;
        const auto write = [&folder](const QString &path, const QByteArray &text) {
            QDir(folder.path()).mkpath(QFileInfo(path).path());
            QFile file(folder.filePath(path));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(text);
        };
        QVERIFY(!temperature(folder.path()));
        write(QStringLiteral("hwmon0/name"), "nvme\n");
        write(QStringLiteral("hwmon0/temp1_input"), "31000\n");
        QVERIFY(!temperature(folder.path()));
        write(QStringLiteral("hwmon1/name"), "k10temp\n");
        write(QStringLiteral("hwmon1/temp1_input"), "52400\n");
        QCOMPARE(temperature(folder.path()).value(), 52);
    }

    void batteryIsMissingOnDesktops()
    {
        QTemporaryDir folder;
        QVERIFY(!battery(folder.path()));
        QVERIFY(QDir(folder.path()).mkpath(QStringLiteral("BAT0")));
        QFile file(folder.filePath(QStringLiteral("BAT0/capacity")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("87\n");
        file.close();
        QCOMPARE(battery(folder.path()).value().percent, 87);
        QVERIFY(!battery(folder.path())->discharging);
        QFile status(folder.filePath(QStringLiteral("BAT0/status")));
        QVERIFY(status.open(QIODevice::WriteOnly));
        status.write("Discharging\n");
        status.close();
        QVERIFY(battery(folder.path())->discharging);
    }

    void twoBatteriesCountTogether()
    {
        const QTemporaryDir folder;
        const auto write = [&folder](const QString &path, const QByteArray &text) {
            QDir(folder.path()).mkpath(QFileInfo(path).path());
            QFile file(folder.filePath(path));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(text);
        };
        write(QStringLiteral("BAT0/capacity"), "80\n");
        write(QStringLiteral("BAT0/status"), "Not charging\n");
        write(QStringLiteral("BAT1/capacity"), "41\n");
        write(QStringLiteral("BAT1/status"), "Discharging\n");
        const auto both = battery(folder.path());
        QVERIFY(both && both->discharging);
        QCOMPARE(both->percent, 61);
    }

    void uptimeIsShort()
    {
        QCOMPARE(formatUptime("59.1 3"), QStringLiteral("0 min"));
        QCOMPARE(formatUptime("4980 3"), QStringLiteral("1 h 23 min"));
        QCOMPARE(formatUptime("190000 3"), QStringLiteral("2 T 4 h"));
    }

    void valuesAreReadable()
    {
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        QCOMPARE(formatRate(2048), QStringLiteral("2 KB/s"));
        QCOMPARE(formatRate(3.5 * 1024 * 1024), QStringLiteral("3,5 MB/s"));
        QCOMPARE(formatMemory(2048), QStringLiteral("2 MB"));
        QCOMPARE(formatMemory(1536 * 1024), QStringLiteral("1,5 GB"));
    }

    void missingFileIsEmpty() { QVERIFY(readFile(QStringLiteral("/gibt/es/nicht")).isEmpty()); }
};

QTEST_GUILESS_MAIN(TestMetrics)
#include "test_metrics.moc"
