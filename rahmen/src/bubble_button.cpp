#include "bubble_button.h"

#include <KDecoration3/DecoratedWindow>

#include <QIcon>
#include <QPainter>
#include <QRadialGradient>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

using KDecoration3::ColorGroup;
using KDecoration3::ColorRole;
using KDecoration3::DecoratedWindow;
using KDecoration3::DecorationButtonType;
using drawing::Glyph;

namespace {
constexpr int hoverTime = 140;
constexpr double bubble = 11;
constexpr double iconSize = 18;

QColor faded(QColor color, double strength)
{
    color.setAlphaF(float(color.alphaF() * strength));
    return color;
}

// Wer Animationen in den Systemeinstellungen abschaltet, bekommt auch hier keine.
int hoverDuration()
{
    const QString settings = QStandardPaths::locate(QStandardPaths::GenericConfigLocation, QStringLiteral("kdeglobals"));
    const double factor = QSettings(settings, QSettings::IniFormat).value(QStringLiteral("KDE/AnimationDurationFactor"), 1.0).toDouble();
    return int(hoverTime * std::clamp(factor, 0.0, 4.0));
}
}

BubbleButton::BubbleButton(DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent)
    : DecorationButton(type, decoration, parent)
{
    m_hover.setStartValue(0.0);
    m_hover.setEndValue(1.0);
    m_hover.setDuration(hoverDuration());
    m_hover.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_hover, &QVariantAnimation::valueChanged, this, [this] { update(); });
    connect(this, &DecorationButton::hoveredChanged, this, &BubbleButton::follow);

    // Was ein Fenster nicht kann, zeigt es auch nicht an.
    DecoratedWindow *window = decoration->window();
    const auto showWhile = [this, window](bool possible, auto changed) {
        setVisible(possible);
        connect(window, changed, this, &DecorationButton::setVisible);
    };
    if (type == DecorationButtonType::Close) {
        showWhile(window->isCloseable(), &DecoratedWindow::closeableChanged);
    } else if (type == DecorationButtonType::Maximize) {
        showWhile(window->isMaximizeable(), &DecoratedWindow::maximizeableChanged);
    } else if (type == DecorationButtonType::Minimize) {
        showWhile(window->isMinimizeable(), &DecoratedWindow::minimizeableChanged);
    } else if (type == DecorationButtonType::ContextHelp) {
        showWhile(window->providesContextHelp(), &DecoratedWindow::providesContextHelpChanged);
    } else if (type == DecorationButtonType::Shade) {
        showWhile(window->isShadeable(), &DecoratedWindow::shadeableChanged);
    } else if (type == DecorationButtonType::Menu) {
        connect(window, &DecoratedWindow::iconChanged, this, [this] { update(); });
    }
}

void BubbleButton::follow(bool hovered)
{
    m_hover.setDirection(hovered ? QAbstractAnimation::Forward : QAbstractAnimation::Backward);
    if (m_hover.state() != QAbstractAnimation::Running) {
        m_hover.start();
    }
}

Glyph BubbleButton::glyph() const
{
    switch (type()) {
    case DecorationButtonType::ApplicationMenu:
        return Glyph::Menu;
    case DecorationButtonType::OnAllDesktops:
        return Glyph::AllDesktops;
    case DecorationButtonType::Minimize:
        return Glyph::Minimize;
    case DecorationButtonType::Maximize:
        return isChecked() ? Glyph::Restore : Glyph::Maximize;
    case DecorationButtonType::Close:
        return Glyph::Close;
    case DecorationButtonType::ContextHelp:
        return Glyph::Help;
    case DecorationButtonType::Shade:
        return Glyph::Shade;
    case DecorationButtonType::KeepBelow:
        return Glyph::Below;
    case DecorationButtonType::KeepAbove:
        return Glyph::Above;
    default:
        return Glyph::None;
    }
}

// Schließen warnt, alles andere leuchtet in der Akzentfarbe des Farbschemas.
QColor BubbleButton::glow() const
{
    const DecoratedWindow *window = decoration()->window();
    return type() == DecorationButtonType::Close ? window->color(ColorGroup::Warning, ColorRole::Foreground) : window->palette().color(QPalette::Highlight).lighter(150);
}

void BubbleButton::paint(QPainter *painter, const QRectF &)
{
    if (!isVisible() || type() == DecorationButtonType::Spacer) {
        return;
    }
    const DecoratedWindow *window = decoration()->window();
    const QPointF center = geometry().center();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    if (type() == DecorationButtonType::Menu) {
        const QRectF area(center - QPointF(iconSize, iconSize) / 2, QSizeF(iconSize, iconSize));
        window->icon().paint(painter, area.toRect());
        painter->restore();
        return;
    }

    const QColor text = window->color(window->isActive() ? ColorGroup::Active : ColorGroup::Inactive, ColorRole::Foreground);
    const bool lit = isChecked() && type() != DecorationButtonType::Maximize;
    const double level = lit ? 1.0 : m_hover.currentValue().toDouble();
    const double radius = bubble - (isPressed() ? 1 : 0);
    const QColor body = drawing::mixed(faded(text, 0.10), glow(), level);
    QRadialGradient glass(center - QPointF(radius, radius) * 0.4, radius * 1.7);
    glass.setColorAt(0, drawing::mixed(body, faded(Qt::white, body.alphaF()), 0.35));
    glass.setColorAt(1, body);
    painter->setPen(QPen(faded(drawing::mixed(text, Qt::white, level), 0.20 + 0.25 * level), 1));
    painter->setBrush(glass);
    painter->drawEllipse(center, radius - 0.5, radius - 0.5);

    const QColor ink = window->color(ColorGroup::Active, ColorRole::TitleBar).darker(150);
    painter->translate(center - QPointF(6, 6));
    painter->setPen(QPen(drawing::mixed(faded(text, isEnabled() ? 0.9 : 0.35), ink, level), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(drawing::glyph(glyph()));
    painter->restore();
}
