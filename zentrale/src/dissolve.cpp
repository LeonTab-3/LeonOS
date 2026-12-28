#include "dissolve.h"

#include "motion.h"

#include <QPainter>
#include <QRandomGenerator>

#include <cmath>

namespace {
constexpr int cell = 40;
constexpr double scatter = 0.35;
constexpr quint32 seed = 26;
}

Dissolve::Dissolve(const QPixmap &image, QWidget *parent)
    : QWidget(parent)
    , m_image(image)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setGeometry(parent->rect());
    m_progress.setDuration(motion::slow);
    m_progress.setStartValue(0.0);
    m_progress.setEndValue(1.0);
    connect(&m_progress, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    connect(&m_progress, &QVariantAnimation::finished, this, &QObject::deleteLater);
    show();
    raise();
    m_progress.start();
}

void Dissolve::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    QRandomGenerator random(seed);
    const double progress = m_progress.currentValue().toDouble() * (1 + scatter);
    const double reach = std::hypot(width() / 2.0, height() / 2.0);
    for (int y = 0; y < height(); y += cell) {
        for (int x = 0; x < width(); x += cell) {
            const double distance = std::hypot(x + cell / 2 - width() / 2.0, y + cell / 2 - height() / 2.0) / reach;
            if (distance + random.generateDouble() * scatter > progress) {
                const QRect area(x, y, cell, cell);
                const double ratio = m_image.devicePixelRatio();
                painter.drawPixmap(QRectF(area), m_image, QRectF(x * ratio, y * ratio, cell * ratio, cell * ratio));
            }
        }
    }
}
