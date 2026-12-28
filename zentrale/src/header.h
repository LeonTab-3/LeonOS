#pragma once

#include "button.h"

#include <QWidget>

class QLabel;

// Farbige Blase zum Umschalten der Farbwelt
class Swatch : public Button
{
    Q_OBJECT

public:
    explicit Swatch(int index, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_index;
};

// Das Zeichen von LeonOS
class Mark : public QWidget
{
    Q_OBJECT

public:
    explicit Mark(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

// Kopfzeile aus schwebenden Kapseln: links Zeichen und Rechner, rechts Farbwelt, Akku, Datum und Uhrzeit.
class Header : public QWidget
{
    Q_OBJECT

public:
    explicit Header(QWidget *parent = nullptr);
    void refresh();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void restyle();

    QLabel *m_brand;
    QLabel *m_machine;
    QLabel *m_battery;
    QLabel *m_date;
    QLabel *m_clock;
};
