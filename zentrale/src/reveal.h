#pragma once

#include <QPixmap>
#include <QVariantAnimation>
#include <QWidget>

// Übergang zu einem neuen Bild: Aus der Mitte wächst eine Blase, in ihr liegt das neue Bild.
class Reveal : public QWidget
{
    Q_OBJECT

public:
    Reveal(const QPixmap &previous, const QPointF &origin, QWidget *parent);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_previous;
    QPointF m_origin;
    QVariantAnimation m_progress;
};
