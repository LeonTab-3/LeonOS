#pragma once

#include <QPushButton>
#include <QVariantAnimation>

// Grundlage aller Schaltflächen: weicher Übergang beim Überfahren, Bedienung mit
// Pfeiltasten und Eingabe, sichtbarer Rahmen bei Tastaturbedienung.
// Ein Mausklick nimmt dem Terminal den Fokus nicht weg.
class Button : public QPushButton
{
    Q_OBJECT

public:
    explicit Button(const QString &title, QWidget *parent = nullptr);

protected:
    // 0 in Ruhe, 1 wenn Maus oder Tastatur darauf stehen
    double glow() const;
    // Radius der Ecken, standardmäßig rund wie eine Kapsel
    virtual double radius() const;
    // Leichte Glasfläche, die beim Überfahren aufleuchtet
    void paintPill(QPainter &painter, double rest) const;
    // Auf gefüllten Flächen braucht der Rahmen eine dunkle Farbe.
    void paintFocus(QPainter &painter, const QColor &ring) const;

    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void fade();

    QVariantAnimation m_glow;
};
