#include "launcher.h"
#include "terminals.h"
#include "theme.h"
#include "window.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

class TestWindow : public QObject
{
    Q_OBJECT

    const QList<Shell> shells = {
        {QStringLiteral("A"), QStringLiteral("/bin/sh"), {}},
        {QStringLiteral("B"), QStringLiteral("/bin/sh"), {QStringLiteral("-c"), QStringLiteral("exit 0")}},
    };

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("leonos-test"));
    }

    void terminalsStartOnlyWhenOpened()
    {
        Terminals terminals(shells);
        QCOMPARE(terminals.runningCount(), 0);
        terminals.open(0);
        terminals.open(0);
        QCOMPARE(terminals.runningCount(), 1);
        terminals.open(99);
        QCOMPARE(terminals.current(), 0);
    }

    void finishedTerminalReturnsToFirstTab()
    {
        Terminals terminals(shells);
        terminals.show();
        terminals.open(1);
        QTRY_COMPARE_WITH_TIMEOUT(terminals.current(), 0, 5000);
        QCOMPARE(terminals.runningCount(), 1);
    }

    void everyWorldHasATerminal()
    {
        QStringList programs;
        for (const Shell &shell : Terminals::defaultShells()) {
            programs.append(shell.program.section(QLatin1Char('/'), -1));
        }
        QCOMPARE(programs, QStringList({QStringLiteral("bash"), QStringLiteral("wine"), QStringLiteral("pwsh"),
                                        QStringLiteral("zsh"), QStringLiteral("claude")}));
    }

    void launcherButtonsRequestTheirProgram()
    {
        Launcher launcher;
        QSignalSpy requested(&launcher, &Launcher::requested);
        const auto buttons = launcher.findChildren<QPushButton *>();
        QCOMPARE(buttons.size(), Launcher::items().size() + 1);
        for (int index = 1; index < buttons.size(); ++index) {
            buttons[index]->click();
        }
        QCOMPARE(requested.size(), Launcher::items().size());
        QCOMPARE(requested.first().first().toString(), Launcher::items().first().program);
        QCOMPARE(Launcher::items().first().program, QStringLiteral("dolphin"));
    }

    void droppedFilesAreOpened()
    {
        Window window(shells);
        QSignalSpy launch(&window, &Window::launch);
        QMimeData data;
        data.setUrls({QUrl::fromLocalFile(QStringLiteral("/tmp/setup.exe")), QUrl(QStringLiteral("https://example.org/x"))});
        // Qt stellt ein Ablegen nur zu, wenn die Datei vorher hereingezogen wurde.
        QDragEnterEvent enter(QPoint(5, 5), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &enter);
        QVERIFY(enter.isAccepted());
        QDropEvent drop(QPointF(5, 5), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &drop);
        QCOMPARE(launch.size(), 1);
        QCOMPARE(launch.first().at(1).toStringList(),
                 QStringList({QStringLiteral("--gui"), QStringLiteral("open"), QStringLiteral("/tmp/setup.exe")}));
    }

    void colorsRotateAndReturn()
    {
        const QString first = Theme::instance().palette().name;
        for (int step = 0; step < Theme::palettes().size(); ++step) {
            Theme::instance().next();
        }
        QCOMPARE(Theme::instance().palette().name, first);
    }

    void rendersInEveryColor()
    {
        Window window(shells);
        window.resize(1920, 1030);
        window.show();
        const QString folder = qEnvironmentVariable("ZENTRALE_BILDER");
        for (const Palette &palette : Theme::palettes()) {
            QTest::qWait(folder.isEmpty() ? 50 : 1700);
            const QImage image = window.grab().toImage();
            QCOMPARE(image.size(), QSize(1920, 1030));
            QCOMPARE(image.pixelColor(2, 2), Theme::instance().palette().background);
            if (!folder.isEmpty()) {
                QVERIFY(image.save(QStringLiteral("%1/%2.png").arg(folder, palette.name.toLower())));
            }
            Theme::instance().next();
        }
    }
};

QTEST_MAIN(TestWindow)
#include "test_window.moc"
