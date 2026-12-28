#pragma once

#include "button.h"
#include "icons.h"

#include <QWidget>

class Pulse;

struct LaunchItem {
    Icon icon;
    QString title;
    QString hint;
    QString program;
    QStringList arguments;
    bool primary = false;
    // Der Zusatz ist ein Tastenkürzel und wird als Tasten gezeichnet.
    bool keys = false;
};

// Zeile mit Symbol, Name und Zusatz. Die Hauptaktion ist farbig gefüllt.
class LaunchButton : public Button
{
    Q_OBJECT

public:
    explicit LaunchButton(const LaunchItem &item, QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void paintKeys(QPainter &painter, const QRect &line) const;

    LaunchItem m_item;
};

// Ablagefläche für Programme von Windows, Linux und Mac
class DropButton : public Button
{
    Q_OBJECT

public:
    explicit DropButton(QWidget *parent = nullptr);
    void setActive(bool active);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_active = false;
};

// Linke Spalte: Programme öffnen, Apps starten, sperren und ausschalten.
class Launcher : public QWidget
{
    Q_OBJECT

public:
    explicit Launcher(QWidget *parent = nullptr);
    static QList<LaunchItem> items();
    static QList<LaunchItem> systemItems();
    void focusFirst();
    Pulse *pulse() const;
    void setDropActive(bool active);

Q_SIGNALS:
    void requested(const QString &program, const QStringList &arguments);
    // Mit Escape geht es zurück ins Terminal.
    void dismissed();

private:
    QWidget *createRows();
    LaunchButton *createButton(const LaunchItem &item);
    void chooseProgramFile();

    DropButton *m_drop;
    Pulse *m_pulse;
};
