#pragma once

#include "panel.h"

struct LaunchItem {
    QString title;
    QString hint;
    QString program;
    QStringList arguments;
};

// Spalte mit Startflächen. Dateien lassen sich darauf ablegen und werden geöffnet.
class Launcher : public Panel
{
    Q_OBJECT

public:
    explicit Launcher(QWidget *parent = nullptr);
    static QList<LaunchItem> items();

Q_SIGNALS:
    void requested(const QString &program, const QStringList &arguments);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void chooseProgramFile();
    void restyle();

    QWidget *m_content;
};
