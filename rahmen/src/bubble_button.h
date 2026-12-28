#pragma once

#include "drawing.h"

#include <KDecoration3/DecorationButton>

#include <QVariantAnimation>

// Knopf im Fensterrahmen: eine kleine Glasblase, die unter dem Mauszeiger Farbe bekommt
class BubbleButton : public KDecoration3::DecorationButton
{
    Q_OBJECT

public:
    BubbleButton(KDecoration3::DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent);

    void paint(QPainter *painter, const QRectF &repaintArea) override;

private:
    drawing::Glyph glyph() const;
    QColor glow() const;
    void follow(bool hovered);

    QVariantAnimation m_hover;
};
