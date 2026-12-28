#pragma once

#include "button.h"

#include <QWidget>

class QLabel;

// Farbfeld zum Umschalten der Farbwelt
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

// Kopfzeile: Zeichen, Rechner, Farbwelt, Akku, Datum und Uhrzeit.
class Header : public QWidget
{
    Q_OBJECT

public:
    explicit Header(QWidget *parent = nullptr);
    void refresh();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void restyle();

    QLabel *m_brand;
    QLabel *m_machine;
    QLabel *m_battery;
    QLabel *m_date;
    QLabel *m_clock;
};
