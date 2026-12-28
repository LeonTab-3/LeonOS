#pragma once

#include <QHash>
#include <QStackedLayout>
#include <QWidget>

class QTermWidget;
class TabBar;

struct Shell {
    QString title;
    QString program;
    QStringList arguments;
    // Paket, das ein fehlendes Programm nachliefert
    QString package;
    // Umgebungsvariablen, die das Programm nicht erben darf
    QStringList unset = {};
    // Hält die letzte Meldung fest, wenn das Programm gleich nach dem Start scheitert
    bool showsFailure = false;
};

// Terminal-Bereich mit einem Reiter je Welt. Ein Terminal startet erst,
// wenn sein Reiter geöffnet wird, und beim nächsten Klick neu, falls es endete.
class Terminals : public QWidget
{
    Q_OBJECT

public:
    explicit Terminals(const QList<Shell> &shells, QWidget *parent = nullptr);
    static QList<Shell> defaultShells();

    void open(int index);
    int current() const;
    int runningCount() const;

private:
    QWidget *createNotice(const Shell &shell);
    QTermWidget *start(int index);
    void close(int index);
    void restyle();

    QList<Shell> m_shells;
    QHash<int, QTermWidget *> m_running;
    TabBar *m_tabs;
    QStackedLayout *m_stack;
    QWidget *m_notice = nullptr;
};
