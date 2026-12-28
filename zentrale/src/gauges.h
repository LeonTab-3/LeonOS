#pragma once

#include "metrics.h"
#include "panel.h"

// Prozessorlast als Löwenmähne: Jeder Kern ist ein Blatt.
class ManeGauge : public Panel
{
    Q_OBJECT

public:
    explicit ManeGauge(QWidget *parent = nullptr);
    void setLoads(const QList<double> &loads);

protected:
    void paintContent(QPainter &painter) override;

private:
    QList<double> m_loads;
};

class MemoryBar : public Panel
{
    Q_OBJECT

public:
    explicit MemoryBar(QWidget *parent = nullptr);
    void setMemory(const metrics::Memory &memory);

protected:
    void paintContent(QPainter &painter) override;

private:
    double m_share = 0;
};

// Verlauf des Netzverkehrs: Empfang nach oben, Versand nach unten.
class NetworkGraph : public Panel
{
    Q_OBJECT

public:
    explicit NetworkGraph(QWidget *parent = nullptr);
    void addSample(double received, double sent);

protected:
    void paintContent(QPainter &painter) override;

private:
    QList<QPointF> m_samples;
};

class ProcessList : public Panel
{
    Q_OBJECT

public:
    explicit ProcessList(QWidget *parent = nullptr);
    int capacity() const;
    void setProcesses(const QList<metrics::Process> &processes);

protected:
    void paintContent(QPainter &painter) override;

private:
    QList<metrics::Process> m_processes;
};
