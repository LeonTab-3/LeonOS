#pragma once

#include "metrics.h"

#include <QElapsedTimer>
#include <QWidget>

class ManeGauge;
class MemoryBar;
class NetworkGraph;
class ProcessList;
class QLabel;
class QPushButton;
class Terminals;

// Die Kommandozentrale: Startleiste links, Terminals in der Mitte, Messwerte rechts.
class Window : public QWidget
{
    Q_OBJECT

public:
    explicit Window(const QList<struct Shell> &shells, QWidget *parent = nullptr);
    Terminals *terminals() const;
    void refresh();

Q_SIGNALS:
    void launch(const QString &program, const QStringList &arguments);

protected:
    void paintEvent(QPaintEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QWidget *createHeader();
    QWidget *createGauges();
    void updateClock();
    void restyle();

    Terminals *m_terminals = nullptr;
    ManeGauge *m_mane = nullptr;
    MemoryBar *m_memory = nullptr;
    NetworkGraph *m_network = nullptr;
    ProcessList *m_processes = nullptr;
    QLabel *m_brand = nullptr;
    QLabel *m_clock = nullptr;
    QLabel *m_date = nullptr;
    QPushButton *m_color = nullptr;

    QList<metrics::CpuTimes> m_lastCpu;
    metrics::Traffic m_lastTraffic;
    QElapsedTimer m_sinceSample;
};
