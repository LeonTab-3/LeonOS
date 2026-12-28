#pragma once

#include "glass.h"
#include "metrics.h"

#include <QElapsedTimer>
#include <QWidget>

class CoreMap;
class Header;
class Launcher;
class NetworkGraph;
class ProcessList;
class Terminals;
class UsageList;
struct Shell;

// Die Kommandozentrale: schwebende Glasflächen über dem Hintergrund. Startspalte links, Terminals in der Mitte, Messwerte rechts.
class Window : public QWidget
{
    Q_OBJECT

public:
    explicit Window(const QList<Shell> &shells, QWidget *parent = nullptr);
    Terminals *terminals() const;
    void refresh();
    void showStartFailure(const QString &program);

Q_SIGNALS:
    // Geschlossen, etwa weil der Bildschirm abgezogen wurde. Die Terminals laufen weiter.
    void dismissed();
    void launch(const QString &program, const QStringList &arguments);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QWidget *createGauges();
    void watchGlass();
    const QPixmap &scene();
    bool isCovered() const;
    void refreshDetails();
    void addShortcuts();
    static void styleToolTips();
    void refreshProcessor();
    void refreshNetwork();

    Header *m_header = nullptr;
    Launcher *m_launcher = nullptr;
    Terminals *m_terminals = nullptr;
    QWidget *m_gauges = nullptr;
    CoreMap *m_cores = nullptr;
    UsageList *m_usages = nullptr;
    NetworkGraph *m_network = nullptr;
    ProcessList *m_processes = nullptr;

    QList<metrics::CpuTimes> m_lastCpu;
    metrics::Traffic m_lastTraffic;
    QElapsedTimer m_sinceSample;
    Scene m_scene;
    // Eine Glasfläche hat sich bewegt, das Bild darunter muss neu entstehen.
    bool m_sceneOutdated = true;
    bool m_revealed = false;
    bool m_started = false;
};
