#pragma once

#include "panel.h"

#include <QButtonGroup>
#include <QHash>
#include <QStackedLayout>

class QTermWidget;

struct Shell {
    QString title;
    QString program;
    QStringList arguments;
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
    QTermWidget *start(int index);
    void close(int index);
    void restyle();

    QList<Shell> m_shells;
    QHash<int, QTermWidget *> m_running;
    QButtonGroup *m_tabs;
    QStackedLayout *m_stack;
};
