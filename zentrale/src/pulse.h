#pragma once

#include <QBasicTimer>
#include <QWidget>

// Das Wellenbild aus dem Hintergrund, angetrieben von der Auslastung:
// Im Leerlauf ist es fast still, unter Last schlägt es hell und schnell aus.
class Pulse : public QWidget
{
    Q_OBJECT

public:
    explicit Pulse(QWidget *parent = nullptr);
    void setLoad(double load);
    // Im Akkubetrieb steht das Bild zwischen zwei Messungen still.
    void setSaving(bool saving);

protected:
    void paintEvent(QPaintEvent *event) override;
    void timerEvent(QTimerEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void schedule();

    QBasicTimer m_timer;
    double m_load = 0;
    double m_shown = 0;
    double m_phase = 0;
    bool m_saving = false;
};
