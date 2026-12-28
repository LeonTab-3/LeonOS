#include "button.h"
#include "dissolve.h"
#include "gauges.h"
#include "header.h"
#include "launcher.h"
#include "terminals.h"
#include "theme.h"
#include "window.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QLabel>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <qtermwidget.h>

#include <algorithm>
#include <cmath>

class TestWindow : public QObject
{
    Q_OBJECT

    const QList<Shell> shells = {
        {QStringLiteral("A"), QStringLiteral("/bin/sh"), {}, {}},
        {QStringLiteral("B"), QStringLiteral("/bin/sh"), {QStringLiteral("-c"), QStringLiteral("exit 0")}, {}},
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

    void finishedTerminalDoesNotPullTheUserBack()
    {
        Terminals terminals({shells.first(), shells.last(), {QStringLiteral("C"), QStringLiteral("/gibt/es/nicht"), {}, {}}});
        terminals.show();
        terminals.open(1);
        QTRY_COMPARE_WITH_TIMEOUT(terminals.runningCount(), 0, 5000);
        terminals.open(2);
        QTest::qWait(700);
        QCOMPARE(terminals.current(), 2);
    }

    void failureStaysReadableUntilConfirmed()
    {
        // Claude Code beendet sich zum Beispiel ohne Internet. Die Meldung darf nicht wegspringen.
        Terminals terminals({shells.first(), {QStringLiteral("F"), QStringLiteral("/bin/sh"), {QStringLiteral("-c"), QStringLiteral("exit 3")}, {}, {}, true}});
        terminals.show();
        terminals.open(1);
        QTest::qWait(1200);
        QCOMPARE(terminals.current(), 1);
        QCOMPARE(terminals.runningCount(), 1);
        terminals.findChild<QTermWidget *>()->sendText(QStringLiteral("\r"));
        QTRY_COMPARE_WITH_TIMEOUT(terminals.current(), 0, 5000);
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

    void tabsShowWhichTerminalIsOpen()
    {
        Terminals terminals(shells);
        const auto tabs = terminals.findChildren<QPushButton *>();
        QCOMPARE(tabs.size(), shells.size());
        tabs[0]->click();
        QCOMPARE(terminals.current(), 0);
        QVERIFY(tabs[0]->isChecked());
        QVERIFY(!tabs[1]->isChecked());
    }

    void missingProgramIsExplained()
    {
        Terminals terminals({shells.first(), {QStringLiteral("Fremd"), QStringLiteral("/gibt/es/nicht"), {}, QStringLiteral("fremd-paket")}});
        terminals.open(1);
        QCOMPARE(terminals.runningCount(), 0);
        QCOMPARE(terminals.current(), 1);
        const auto explained = [&terminals] {
            const auto labels = terminals.findChildren<QLabel *>();
            return std::any_of(labels.begin(), labels.end(), [](QLabel *label) { return label->text().contains(QStringLiteral("fremd-paket")); });
        };
        QVERIFY(explained());
        Theme::instance().select(1);
        Theme::instance().select(0);
        terminals.open(0);
        QCOMPARE(terminals.runningCount(), 1);
        QVERIFY(!explained());
    }

    void shellDoesNotInheritUnwantedVariables()
    {
        // Wine stürzt beim Start ab, wenn TMPDIR gesetzt ist.
        const QTemporaryDir folder;
        const QString report = folder.filePath(QStringLiteral("bericht"));
        qputenv("TMPDIR", folder.path().toUtf8());
        const QString command = QStringLiteral("printf '%s' \"${TMPDIR-leer}\" > '%1.neu'; mv '%1.neu' '%1'").arg(report);
        Terminals terminals({shells.first(),
                             {QStringLiteral("W"), QStringLiteral("/bin/sh"), {QStringLiteral("-c"), command}, {}, {QStringLiteral("TMPDIR")}}});
        terminals.open(1);
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(report), 5000);
        qunsetenv("TMPDIR");
        QFile file(report);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("leer"));

        const auto all = Terminals::defaultShells();
        const auto wine = std::find_if(all.begin(), all.end(), [](const Shell &shell) { return shell.package == QStringLiteral("wine"); });
        QVERIFY(wine != all.end());
        QCOMPARE(wine->unset, QStringList(QStringLiteral("TMPDIR")));
    }

    void launcherWorksWithTheKeyboard()
    {
        Launcher launcher;
        launcher.show();
        launcher.activateWindow();
        launcher.focusFirst();
        const auto drop = launcher.findChild<DropButton *>();
        QTRY_VERIFY(drop->hasFocus());
        QTest::keyClick(drop, Qt::Key_Down);
        auto *first = launcher.findChildren<LaunchButton *>().first();
        QVERIFY(first->hasFocus());
        QSignalSpy requested(&launcher, &Launcher::requested);
        QTest::keyClick(first, Qt::Key_Return);
        QCOMPARE(requested.size(), 1);
        QTest::keyClick(first, Qt::Key_Up);
        QVERIFY(drop->hasFocus());
        QSignalSpy dismissed(&launcher, &Launcher::dismissed);
        QTest::keyClick(drop, Qt::Key_Escape);
        QCOMPARE(dismissed.size(), 1);
    }

    void controlsHaveNamesAndRoom()
    {
        Window window(shells);
        window.resize(1366, 720);
        window.show();
        for (const Button *button : window.findChildren<Button *>()) {
            QVERIFY2(!button->text().isEmpty() || !button->accessibleName().isEmpty(), button->metaObject()->className());
            QVERIFY2(button->height() >= 40 && button->width() >= 40, button->metaObject()->className());
        }
    }

    // Ein Notebook mit 1920 × 1080 und 200 % hat 960 × 540 Punkte, davon gehen 44 an die Leiste.
    void everythingIsReachableOnSmallScreens()
    {
        for (const QSize size : {QSize(960, 496), QSize(1024, 724), QSize(1366, 724), QSize(1920, 1036)}) {
            Window window(shells);
            window.resize(size);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QCOMPARE(window.size(), size);
            for (Button *button : window.findChildren<Button *>()) {
                for (QWidget *parent = button->parentWidget(); parent; parent = parent->parentWidget()) {
                    if (auto *scroll = qobject_cast<QScrollArea *>(parent)) {
                        scroll->ensureWidgetVisible(button, 0, 0);
                    }
                }
                const QRect visible = button->visibleRegion().boundingRect();
                QVERIFY2(visible.size() == button->size(),
                         qPrintable(QStringLiteral("%1 bei %2×%3").arg(button->text() + button->accessibleName()).arg(size.width()).arg(size.height())));
            }
            QVERIFY(window.terminals()->width() >= 560);
            // Verborgene Zeilen verrät eine Rolleiste, sonst stört sie nur.
            const auto *bar = window.findChild<Launcher *>()->findChild<QScrollArea *>()->verticalScrollBar();
            QCOMPARE(bar->isVisible(), size.height() < 600);
        }
    }

    void focusRingIsVisibleOnFilledButtons()
    {
        LaunchButton button({Icon::Install, QStringLiteral("LeonOS installieren"), {}, QStringLiteral("x"), {}, true});
        button.resize(264, 48);
        button.show();
        button.activateWindow();
        button.setFocus();
        QTRY_VERIFY(button.hasFocus());
        QTest::qWait(300);
        const QImage image = button.grab().toImage();
        QCOMPARE(image.pixelColor(1, 24), Theme::instance().palette().background);
        QCOMPARE(image.pixelColor(6, 5), Theme::instance().palette().text);
    }

    void screenReadersHearValuesAndStates()
    {
        CoreMap map;
        map.addSample({0.5, 0.1});
        QVERIFY(map.accessibleName().contains(QStringLiteral("30 %")));
        UsageList usages;
        usages.setUsages({{QStringLiteral("Festplatte"), 1024, 2048}});
        QVERIFY(usages.accessibleDescription().contains(QStringLiteral("Festplatte 1 MB von 2 MB")));
        ProcessList processes;
        processes.setProcesses({{7, QStringLiteral("firefox"), 2048}});
        QVERIFY(processes.accessibleDescription().contains(QStringLiteral("firefox 2 MB")));

        Terminals terminals(shells);
        terminals.open(0);
        const auto tabs = terminals.findChildren<QPushButton *>();
        QCOMPARE(tabs[0]->accessibleDescription(), QStringLiteral("läuft"));
        QVERIFY(tabs[1]->accessibleDescription().isEmpty());

        Header header;
        const auto swatches = header.findChildren<Swatch *>();
        QVERIFY(swatches[0]->isChecked());
        swatches[1]->click();
        QVERIFY(swatches[1]->isChecked() && !swatches[0]->isChecked());
        Theme::instance().select(0);
        QVERIFY(swatches[0]->isChecked() && !swatches[1]->isChecked());
    }

    void failedStartIsExplained()
    {
        Window window(shells);
        window.showStartFailure(QStringLiteral("firefox"));
        const auto boxes = window.findChildren<QMessageBox *>();
        QCOMPARE(boxes.size(), 1);
        QVERIFY(boxes.first()->text().contains(QStringLiteral("firefox")));
        boxes.first()->close();
    }

    void closingTheDesktopKeepsTheTerminals()
    {
        Window window(shells);
        window.show();
        QSignalSpy dismissed(&window, &Window::dismissed);
        window.close();
        QCOMPARE(dismissed.size(), 1);
        QCOMPARE(window.terminals()->runningCount(), 1);
        window.show();
        QVERIFY(window.isVisible());
    }

    void onlyFilesPromiseToOpen()
    {
        Window window(shells);
        QMimeData link;
        link.setUrls({QUrl(QStringLiteral("https://example.org/x"))});
        QDragEnterEvent enter(QPoint(5, 5), Qt::CopyAction, &link, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &enter);
        QVERIFY(!enter.isAccepted());
    }

    void launcherButtonsRequestTheirProgram()
    {
        Launcher launcher;
        QSignalSpy requested(&launcher, &Launcher::requested);
        const auto buttons = launcher.findChildren<LaunchButton *>();
        const QList<LaunchItem> expected = Launcher::items() + Launcher::systemItems();
        QCOMPARE(buttons.size(), expected.size());
        for (LaunchButton *button : buttons) {
            button->click();
        }
        QCOMPARE(requested.size(), expected.size());
        for (int index = 0; index < requested.size(); ++index) {
            QCOMPARE(requested[index].first().toString(), expected[index].program);
        }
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

    void selectedColorIsRemembered()
    {
        QSignalSpy changed(&Theme::instance(), &Theme::changed);
        Theme::instance().select(2);
        QCOMPARE(QSettings().value(QStringLiteral("farbe")).toString(), Theme::palettes()[2].name);
        Theme::instance().select(2);
        Theme::instance().select(99);
        QCOMPARE(changed.size(), 1);
        Theme::instance().select(0);
    }

    void heatRunsFromCalmToFull()
    {
        const Theme &theme = Theme::instance();
        QCOMPARE(theme.heat(-1), theme.palette().ramp.first());
        QCOMPARE(theme.heat(0), theme.palette().ramp.first());
        QCOMPARE(theme.heat(1), theme.palette().ramp.last());
        QCOMPARE(theme.heat(5), theme.palette().ramp.last());
    }

    // Texte müssen lesbar sein: Kontrast nach WCAG mindestens 4,5 zu 1.
    void textHasEnoughContrast()
    {
        const auto luminance = [](const QColor &color) {
            const auto linear = [](double value) { return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
            return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) + 0.0722 * linear(color.blueF());
        };
        for (const Palette &palette : Theme::palettes()) {
            for (const QColor &background : {palette.background, palette.raised}) {
                for (const QColor &ink : {palette.text, palette.muted, palette.accent, palette.alert}) {
                    QVERIFY2((luminance(ink) + 0.05) / (luminance(background) + 0.05) >= 4.5, qPrintable(palette.name));
                }
            }
        }
    }

    void coreMapDrawsAnyNumberOfCores()
    {
        CoreMap map;
        map.resize(340, 260);
        for (const int cores : {0, 1, 4, 32, 256}) {
            map.addSample(QList<double>(cores, 1.0));
            const QImage image = map.grab().toImage();
            QCOMPARE(image.size(), QSize(340, 260));
        }
    }

    void rendersInEveryColor()
    {
        // Mit gesetztem Ordner entstehen Bilder für die Dokumentation, mit echten Reitern und Verlauf.
        const QString folder = qEnvironmentVariable("ZENTRALE_BILDER");
        Window window(folder.isEmpty() ? shells : Terminals::defaultShells());
        window.resize(folder.isEmpty() ? QSize(1366, 720) : QSize(1920, 1030));
        window.show();
        QTest::qWait(folder.isEmpty() ? 50 : 25000);
        for (int index = 0; index < Theme::palettes().size(); ++index) {
            Theme::instance().select(index);
            QTRY_VERIFY(!window.findChild<Dissolve *>());
            const QImage image = window.grab().toImage();
            QCOMPARE(image.size(), window.size());
            QCOMPARE(image.pixelColor(2, 2), Theme::instance().palette().background);
            if (!folder.isEmpty()) {
                QVERIFY(image.save(QStringLiteral("%1/%2.png").arg(folder, Theme::instance().palette().name.toLower())));
            }
        }
        Theme::instance().select(0);
        if (!folder.isEmpty()) {
            window.resize(1366, 720);
            QTRY_VERIFY(!window.findChild<Dissolve *>());
            QTest::qWait(1500);
            QVERIFY(window.grab().save(folder + QStringLiteral("/klein.png")));
        }
    }
};

QTEST_MAIN(TestWindow)
#include "test_window.moc"
