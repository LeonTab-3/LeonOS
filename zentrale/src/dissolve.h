#pragma once

#include <QPixmap>
#include <QVariantAnimation>
#include <QWidget>

// Löst ein Bild von der Mitte aus in Quadrate auf und gibt frei, was darunter liegt.
class Dissolve : public QWidget
{
    Q_OBJECT

public:
    Dissolve(const QPixmap &image, QWidget *parent);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_image;
    QVariantAnimation m_progress;
};
