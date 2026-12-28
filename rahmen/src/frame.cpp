#include "frame.h"

#include "bubble_button.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecorationShadow>
#include <KDecoration3/ScaleHelpers>
#include <KPluginFactory>

#include <QLinearGradient>
#include <QPainter>

#include <algorithm>
#include <array>
#include <cmath>

using KDecoration3::BorderOutline;
using KDecoration3::BorderRadius;
using KDecoration3::ColorGroup;
using KDecoration3::ColorRole;
using KDecoration3::DecoratedWindow;
using KDecoration3::DecorationButtonGroup;
using KDecoration3::DecorationSettings;
using KDecoration3::DecorationShadow;
using KDecoration3::snapToPixelGrid;

K_PLUGIN_FACTORY_WITH_JSON(FrameFactory, "leonos.json", registerPlugin<Frame>();)

namespace {
constexpr double cornerRadius = 14;
constexpr double titleSpace = 40;
constexpr double buttonWidth = 31;
constexpr double sideMargin = 7;
constexpr double titleGap = 12;
// Dieselbe Deckkraft wie WINDOW_OPACITY in assets/programme.py, sonst sieht man eine Kante zum Fenster.
constexpr float glassOpacity = 0.97F;
constexpr float edgeOpacity = 0.20F;
constexpr double activeShadow = 0.62;
constexpr double restingShadow = 0.36;

// Alle Fenster teilen sich zwei Schatten, einen für das vordere und einen für die übrigen.
std::shared_ptr<DecorationShadow> sharedShadow(bool active)
{
    static std::array<std::weak_ptr<DecorationShadow>, 2> cache;
    if (auto known = cache.at(active).lock()) {
        return known;
    }
    const drawing::Shadow drawn = drawing::shadow(cornerRadius, active ? activeShadow : restingShadow);
    auto fresh = std::make_shared<DecorationShadow>();
    fresh->setPadding(drawn.padding);
    fresh->setInnerShadowRect(drawn.stretch);
    fresh->setShadow(drawn.image);
    cache.at(active) = fresh;
    return fresh;
}
}

Frame::Frame(QObject *parent, const QVariantList &arguments)
    : Decoration(parent, arguments)
{
}

bool Frame::init()
{
    const auto create = [](KDecoration3::DecorationButtonType type, Decoration *decoration, QObject *parent) -> KDecoration3::DecorationButton * {
        return new BubbleButton(type, decoration, parent);
    };
    m_left = std::make_unique<DecorationButtonGroup>(DecorationButtonGroup::Position::Left, this, create);
    m_right = std::make_unique<DecorationButtonGroup>(DecorationButtonGroup::Position::Right, this, create);

    DecoratedWindow *frame = window();
    for (const auto changed : {&DecoratedWindow::widthChanged, &DecoratedWindow::heightChanged}) {
        connect(frame, changed, this, &Frame::arrange);
    }
    connect(frame, &DecoratedWindow::maximizedChanged, this, &Frame::arrange);
    connect(frame, &DecoratedWindow::adjacentScreenEdgesChanged, this, &Frame::arrange);
    connect(frame, &DecoratedWindow::nextScaleChanged, this, &Frame::arrange);
    connect(frame, &DecoratedWindow::paletteChanged, this, &Frame::arrange);
    connect(frame, &DecoratedWindow::captionChanged, this, [this] { update(titleBar()); });
    connect(frame, &DecoratedWindow::activeChanged, this, [this] {
        arrange();
        updateShadow();
    });

    const DecorationSettings *source = settings().get();
    connect(source, &DecorationSettings::reconfigured, this, &Frame::arrange);
    connect(source, &DecorationSettings::fontChanged, this, &Frame::arrange);
    // Die Knopfreihen legen ihre Knöpfe erst nach diesen Signalen neu an.
    connect(source, &DecorationSettings::decorationButtonsLeftChanged, this, &Frame::placeButtons, Qt::QueuedConnection);
    connect(source, &DecorationSettings::decorationButtonsRightChanged, this, &Frame::placeButtons, Qt::QueuedConnection);

    arrange();
    updateShadow();
    return true;
}

double Frame::titleHeight() const
{
    const double text = settings()->fontMetrics().height() + titleGap;
    return snapToPixelGrid(std::max(titleSpace, text), window()->nextScale());
}

// Wo ein Fenster am Bildschirmrand anliegt, bleibt die Ecke gerade.
drawing::Corners Frame::corners() const
{
    const DecoratedWindow *frame = window();
    if (frame->isMaximized()) {
        return {};
    }
    const Qt::Edges edges = frame->adjacentScreenEdges();
    const auto radius = [&edges](Qt::Edge vertical, Qt::Edge horizontal) { return edges & (vertical | horizontal) ? 0.0 : cornerRadius; };
    return {radius(Qt::TopEdge, Qt::LeftEdge), radius(Qt::TopEdge, Qt::RightEdge), radius(Qt::BottomEdge, Qt::RightEdge), radius(Qt::BottomEdge, Qt::LeftEdge)};
}

void Frame::arrange()
{
    const DecoratedWindow *frame = window();
    const double height = titleHeight();
    const drawing::Corners round = corners();
    const double grip = frame->isMaximized() ? 0 : settings()->largeSpacing();

    setBorders(QMarginsF(0, height, 0, 0));
    setResizeOnlyBorders(QMarginsF(grip, 0, grip, grip));
    setTitleBar(QRectF(0, 0, frame->width(), height));
    setOpaque(false);
    // KWin schneidet damit auch den Inhalt des Fensters rund zu.
    setBorderRadius(BorderRadius(0, 0, round.bottomRight, round.bottomLeft));
    setBlurRegion(QRegion(drawing::rounded(QRectF(0, 0, frame->width(), height), {round.topLeft, round.topRight, 0, 0}).toFillPolygon().toPolygon()));

    if (frame->isMaximized()) {
        setBorderOutline(BorderOutline());
    } else {
        QColor edge = frame->color(ColorGroup::Active, ColorRole::Foreground);
        edge.setAlphaF(frame->isActive() ? edgeOpacity : edgeOpacity / 2);
        const double line = std::max(KDecoration3::pixelSize(frame->nextScale()), snapToPixelGrid(1, frame->nextScale()));
        setBorderOutline(BorderOutline(line, edge, BorderRadius(round.topLeft, round.topRight, round.bottomRight, round.bottomLeft)));
    }
    placeButtons();
}

void Frame::placeButtons()
{
    // Jeder Knopf füllt die ganze Höhe, so trifft man ihn auch am Bildschirmrand.
    const double height = titleHeight();
    const double margin = window()->isMaximized() ? 0 : sideMargin;
    for (const auto *group : {m_left.get(), m_right.get()}) {
        for (KDecoration3::DecorationButton *button : group->buttons()) {
            button->setGeometry(QRectF(button->geometry().topLeft(), QSizeF(buttonWidth, height)));
        }
    }
    m_left->setSpacing(0);
    m_right->setSpacing(0);
    m_left->setPos(QPointF(margin, 0));
    m_right->setPos(QPointF(size().width() - margin - m_right->geometry().width(), 0));
    update();
}

void Frame::updateShadow()
{
    setShadow(sharedShadow(window()->isActive()));
}

void Frame::paint(QPainter *painter, const QRectF &repaintArea)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    const drawing::Corners round = corners();
    const QRectF title(0, 0, size().width(), titleHeight());
    const QPainterPath shape = drawing::rounded(title, {round.topLeft, round.topRight, 0, 0});

    QColor glass = window()->color(window()->isActive() ? ColorGroup::Active : ColorGroup::Inactive, ColorRole::TitleBar);
    glass.setAlphaF(glassOpacity);
    painter->fillPath(shape, glass);

    // Licht von oben, wie auf den Karten der Zentrale
    QLinearGradient shine(title.topLeft(), title.bottomLeft());
    shine.setColorAt(0, QColor(255, 255, 255, window()->isActive() ? 20 : 8));
    shine.setColorAt(1, QColor(255, 255, 255, 0));
    painter->fillPath(shape, shine);
    paintTitle(*painter);
    painter->restore();

    m_left->paint(painter, repaintArea);
    m_right->paint(painter, repaintArea);
}

// Der Name steht mittig im Fenster. Reicht der Platz nicht, rückt er zwischen die Knöpfe.
void Frame::paintTitle(QPainter &painter) const
{
    const QRectF title(0, 0, size().width(), titleHeight());
    const double left = m_left->geometry().right() + titleGap;
    const double right = m_right->buttons().isEmpty() ? title.right() - titleGap : m_right->geometry().left() - titleGap;
    const QRectF between(left, 0, std::max(0.0, right - left), title.height());
    const QFontMetricsF metrics = settings()->fontMetrics();
    const QString text = metrics.elidedText(window()->caption(), Qt::ElideMiddle, between.width());
    const double width = std::ceil(metrics.horizontalAdvance(text));
    QRectF area(title.center().x() - width / 2, 0, width, title.height());
    area.moveLeft(std::clamp(area.left(), left, std::max(left, right - width)));

    painter.setFont(settings()->font());
    painter.setPen(window()->color(window()->isActive() ? ColorGroup::Active : ColorGroup::Inactive, ColorRole::Foreground));
    painter.drawText(area, int(Qt::AlignCenter) | Qt::TextSingleLine, text);
}

#include "frame.moc"
