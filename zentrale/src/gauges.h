#pragma once

#include "metrics.h"
#include "section.h"

// Prozessorlast als Punktbild: Jeder Kern ist ein Band, die Zeit läuft nach links.
class CoreMap : public Section
{
    Q_OBJECT

public:
    explicit CoreMap(QWidget *parent = nullptr);
    void addSample(const QList<double> &loads);

protected:
    void paintContent(QPainter &painter) override;
    QString describe(const QPoint &position) const override;

private:
    // Aufteilung der Fläche in Bänder, abhängig von Kernzahl und Platz
    struct Grid {
        QRect area;
        int columns = 0;
        int bands = 0;
        int height = 0;
        int gap = 0;
    };
    Grid grid() const;

    QList<QList<double>> m_samples;
};

struct Usage {
    QString label;
    quint64 usedKiB = 0;
    quint64 totalKiB = 0;
};

// Belegung von Arbeitsspeicher und Datenträger.
class UsageList : public Section
{
    Q_OBJECT

public:
    explicit UsageList(QWidget *parent = nullptr);
    void setUsages(const QList<Usage> &usages);
    QSize sizeHint() const override;

protected:
    void paintContent(QPainter &painter) override;

private:
    QList<Usage> m_usages;
};

// Netzverkehr als Punktbild: Empfang nach oben, Versand nach unten.
class NetworkGraph : public Section
{
    Q_OBJECT

public:
    explicit NetworkGraph(QWidget *parent = nullptr);
    void addSample(double received, double sent);

protected:
    void paintContent(QPainter &painter) override;
    QString describe(const QPoint &position) const override;

private:
    QList<QPointF> m_samples;
};

class ProcessList : public Section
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
