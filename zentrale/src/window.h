#pragma once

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

// Die Kommandozentrale: Startspalte links, Terminals in der Mitte, Messwerte rechts.
class Window : public QWidget
{
    Q_OBJECT

public:
    explicit Window(const QList<Shell> &shells, QWidget *parent = nullptr);
    Terminals *terminals() const;
    void refresh();

Q_SIGNALS:
    void launch(const QString &program, const QStringList &arguments);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QWidget *createGauges();
    void addShortcuts();
    void refreshProcessor();
    void refreshNetwork();

    Header *m_header = nullptr;
    Launcher *m_launcher = nullptr;
    Terminals *m_terminals = nullptr;
    CoreMap *m_cores = nullptr;
    UsageList *m_usages = nullptr;
    NetworkGraph *m_network = nullptr;
    ProcessList *m_processes = nullptr;

    QList<metrics::CpuTimes> m_lastCpu;
    metrics::Traffic m_lastTraffic;
    QElapsedTimer m_sinceSample;
    bool m_revealed = false;
};
