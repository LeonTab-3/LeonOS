#pragma once

#include "bubble.h"
#include "metrics.h"
#include "section.h"

// Prozessorlast: Die Blase füllt sich mit der Gesamtlast, daneben je Kern eine Kapsel,
// darunter der Verlauf der letzten Minuten.
class CoreMap : public Section
{
    Q_OBJECT

public:
    explicit CoreMap(QWidget *parent = nullptr);
    void addSample(const QList<double> &loads);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintContent(QPainter &painter) override;
    QString describe(const QPoint &position) const override;

private:
    QRect coreArea() const;
    QRect historyArea() const;
    int capsules() const;

    QList<double> m_loads;
    QList<double> m_history;
    Level m_level;
};

struct Usage {
    QString label;
    quint64 usedKiB = 0;
    quint64 totalKiB = 0;
};

// Belegung von Arbeitsspeicher und Datenträger als gefüllte Blasen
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
    QList<Level> m_levels;
};

// Netzverkehr: Empfang nach oben, Versand nach unten.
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
