#include "glass.h"

#include "theme.h"

#include <QImageReader>
#include <QScreen>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace {
constexpr auto radiusProperty = "glas";
constexpr auto tintProperty = "glasTiefe";
constexpr int blurSteps = 5;
constexpr int shadowScale = 4;
constexpr int shadowSteps = 3;
constexpr int shadowDrop = 10;
constexpr double shadowStrength = 0.55;
constexpr double sheen = 0.07;

QColor white(double strength)
{
    return QColor::fromRgbF(1, 1, 1, float(strength));
}

QList<const QWidget *> panels(const QWidget *window)
{
    QList<const QWidget *> found;
    for (const QWidget *widget : window->findChildren<QWidget *>()) {
        if (glass::isMarked(widget) && widget->isVisibleTo(window)) {
            found.append(widget);
        }
    }
    return found;
}

QRectF areaOf(const QWidget *panel, const QWidget *window)
{
    return QRectF(panel->mapTo(window, QPoint()), panel->size());
}

// Ohne Bilddatei, etwa beim Testen, genügt ein weicher Farbschein.
QImage fallback(QSize size)
{
    const Palette &colors = Theme::instance().palette();
    QImage image(size, QImage::Format_RGB32);
    image.fill(colors.background);
    QPainter painter(&image);
    for (const auto &[x, y, color] : {std::tuple(0.2, 0.2, colors.ramp.first()), std::tuple(0.85, 0.55, colors.ramp[1])}) {
        QRadialGradient light(QPointF(size.width() * x, size.height() * y), size.width() * 0.45);
        QColor start = color;
        start.setAlphaF(0.35F);
        QColor end = color;
        end.setAlpha(0);
        light.setColorAt(0, start);
        light.setColorAt(1, end);
        painter.fillRect(image.rect(), light);
    }
    return image;
}
}

void glass::mark(QWidget *widget, int radius, double tint)
{
    widget->setProperty(radiusProperty, radius);
    widget->setProperty(tintProperty, tint);
}

bool glass::isMarked(const QWidget *widget)
{
    return widget->property(radiusProperty).isValid();
}

int glass::radiusOf(const QWidget *widget)
{
    const int radius = widget->property(radiusProperty).toInt();
    return radius > 0 ? radius : std::min(widget->width(), widget->height()) / 2;
}

QImage glass::soften(const QImage &image, int steps)
{
    QImage result = image;
    QList<QSize> sizes;
    for (int step = 0; step < steps; ++step) {
        sizes.append(result.size());
        result = result.scaled((result.size() / 2).expandedTo({1, 1}), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    while (!sizes.isEmpty()) {
        result = result.scaled(sizes.takeLast(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    return result;
}

void glass::edge(QPainter &painter, const QRectF &area, double radius, double strength)
{
    QLinearGradient light(area.topLeft(), area.bottomLeft());
    light.setColorAt(0, white(0.30 * strength));
    light.setColorAt(0.35, white(0.10 * strength));
    light.setColorAt(1, white(0.06 * strength));
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(light, 1));
    painter.drawRoundedRect(area.adjusted(0.5, 0.5, -0.5, -0.5), radius - 0.5, radius - 0.5);
}

void Scene::invalidateBackground()
{
    m_sharp = {};
}

const QPixmap &Scene::pixmap() const
{
    return m_scene;
}

QPixmap Scene::background() const
{
    QPixmap result = QPixmap::fromImage(m_sharp);
    result.setDevicePixelRatio(m_ratio);
    return result;
}

// Zugeschnitten wird wie beim Hintergrund von Plasma auf den ganzen Bildschirm, sonst
// entsteht an der Leiste eine sichtbare Kante.
void Scene::loadBackground(QSize pixels, QSize screen)
{
    if (m_sharp.size() == pixels) {
        return;
    }
    QImageReader reader(Theme::instance().wallpaper());
    if (reader.canRead()) {
        const QSize filled = reader.size().scaled(screen, Qt::KeepAspectRatioByExpanding);
        const QImage image = reader.read().scaled(filled, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const QPoint corner((filled.width() - screen.width()) / 2, (filled.height() - screen.height()) / 2);
        m_sharp = image.copy(QRect(corner, pixels)).convertToFormat(QImage::Format_RGB32);
    } else {
        m_sharp = fallback(pixels);
    }
    m_soft = glass::soften(m_sharp, blurSteps);
}

void Scene::render(const QWidget *window)
{
    m_ratio = window->devicePixelRatio();
    const QSize pixels = (QSizeF(window->size()) * m_ratio).toSize().expandedTo({1, 1});
    const QSize screen = window->screen() ? (QSizeF(window->screen()->size()) * m_ratio).toSize() : pixels;
    loadBackground(pixels, screen.expandedTo(pixels));
    const QList<const QWidget *> glassy = panels(window);

    // Alle Schatten zusammen, klein gemalt und dann weichgezeichnet
    QImage shade((window->size() / shadowScale).expandedTo({1, 1}), QImage::Format_ARGB32_Premultiplied);
    shade.fill(Qt::transparent);
    {
        QPainter painter(&shade);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(1.0 / shadowScale, 1.0 / shadowScale);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor::fromRgbF(0, 0, 0, float(shadowStrength)));
        for (const QWidget *panel : glassy) {
            const int radius = glass::radiusOf(panel);
            painter.drawRoundedRect(areaOf(panel, window).translated(0, shadowDrop), radius, radius);
        }
    }
    shade = glass::soften(shade, shadowSteps);

    m_scene = QPixmap::fromImage(m_sharp);
    m_scene.setDevicePixelRatio(m_ratio);
    QPainter painter(&m_scene);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    painter.drawImage(QRectF(QPointF(), window->size()), shade);
    QBrush soft(m_soft);
    soft.setTransform(QTransform::fromScale(1 / m_ratio, 1 / m_ratio));
    QColor veil = Theme::instance().palette().background;
    for (const QWidget *panel : glassy) {
        veil.setAlphaF(panel->property(tintProperty).toFloat());
        const QRectF area = areaOf(panel, window);
        const double radius = glass::radiusOf(panel);
        QPainterPath shape;
        shape.addRoundedRect(area, radius, radius);
        painter.fillPath(shape, soft);
        painter.fillPath(shape, veil);
        QLinearGradient light(area.topLeft(), area.topLeft() + QPointF(0, std::min(area.height(), 160.0)));
        light.setColorAt(0, white(sheen));
        light.setColorAt(1, white(sheen / 5));
        painter.fillPath(shape, light);
        glass::edge(painter, area, radius);
    }
}
