#pragma once

#include "drawing.h"

#include <KDecoration3/Decoration>
#include <KDecoration3/DecorationButtonGroup>

#include <QVariant>

#include <memory>

// Fensterrahmen von LeonOS: runde Ecken an allen vier Seiten, eine Titelzeile aus Glas
// und ein weicher Schatten. Die Farben kommen aus dem Farbschema.
class Frame : public KDecoration3::Decoration
{
    Q_OBJECT

public:
    explicit Frame(QObject *parent = nullptr, const QVariantList &arguments = {});

    void paint(QPainter *painter, const QRectF &repaintArea) override;

public Q_SLOTS:
    bool init() override;

private:
    void arrange();
    void placeButtons();
    void updateShadow();
    drawing::Corners corners() const;
    double titleHeight() const;
    void paintTitle(QPainter &painter) const;

    std::unique_ptr<KDecoration3::DecorationButtonGroup> m_left;
    std::unique_ptr<KDecoration3::DecorationButtonGroup> m_right;
};
