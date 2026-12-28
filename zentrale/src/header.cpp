#include "header.h"

#include "bubble.h"
#include "glass.h"
#include "icons.h"
#include "metrics.h"
#include "theme.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QSysInfo>

namespace {
constexpr int headerHeight = 48;
constexpr int markSize = 26;
constexpr int swatchArea = 40;
constexpr int swatchSize = 20;
constexpr int lowBattery = 15;
constexpr int roomForMachine = 1200;

QLabel *label(int pixels, QFont::Weight weight)
{
    auto *result = new QLabel;
    result->setFont(Theme::font(pixels, weight));
    return result;
}

// Kapsel aus Glas mit nebeneinanderliegendem Inhalt
QWidget *capsule(QList<QWidget *> content, int left, int right, int spacing)
{
    auto *pill = new QWidget;
    glass::mark(pill, 0);
    auto *layout = new QHBoxLayout(pill);
    layout->setContentsMargins(left, 0, right, 0);
    layout->setSpacing(spacing);
    for (QWidget *widget : content) {
        layout->addWidget(widget);
    }
    return pill;
}
}

Swatch::Swatch(int index, QWidget *parent)
    : Button({}, parent)
    , m_index(index)
{
    setFixedSize(swatchArea, swatchArea);
    setToolTip(Theme::palettes()[index].name);
    setAccessibleName(QStringLiteral("Farbe %1").arg(Theme::palettes()[index].name));
    setCheckable(true);
    setAutoExclusive(true);
    const auto sync = [this] { setChecked(Theme::instance().index() == m_index); };
    sync();
    connect(&Theme::instance(), &Theme::changed, this, sync);
    connect(this, &QPushButton::clicked, &Theme::instance(), [index] { Theme::instance().select(index); });
}

void Swatch::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QList<QColor> &hues = Theme::palettes()[m_index].ramp;
    const bool chosen = Theme::instance().index() == m_index;
    const double size = swatchSize * (chosen ? 1 : 0.8 + 0.2 * glow());
    const QRectF ball((width() - size) / 2, (height() - size) / 2, size, size);
    QLinearGradient fill(ball.topLeft(), ball.bottomRight());
    fill.setColorAt(0, hues[0]);
    fill.setColorAt(1, hues[1]);
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    painter.drawEllipse(ball);
    QRadialGradient gloss(ball.center() - QPointF(size * 0.16, size * 0.22), size * 0.3);
    gloss.setColorAt(0, QColor(255, 255, 255, 170));
    gloss.setColorAt(1, QColor(255, 255, 255, 0));
    painter.setBrush(gloss);
    painter.drawEllipse(ball);
    if (chosen) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Theme::instance().palette().text, 2));
        painter.drawEllipse(ball.adjusted(-4, -4, 4, 4));
    }
    paintFocus(painter, Theme::instance().palette().text);
}

Mark::Mark(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(markSize, markSize);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void Mark::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    drawMark(painter, rect(), Theme::instance().palette().text);
}

Header::Header(QWidget *parent)
    : QWidget(parent)
    , m_brand(label(17, QFont::Bold))
    , m_machine(label(13, QFont::Medium))
    , m_battery(label(13, QFont::DemiBold))
    , m_date(label(13, QFont::Medium))
    , m_clock(label(20, QFont::DemiBold))
{
    setFixedHeight(headerHeight);
    m_brand->setText(QStringLiteral("LeonOS"));
    m_machine->setMinimumWidth(1);

    QList<QWidget *> swatches;
    for (int index = 0; index < Theme::palettes().size(); ++index) {
        swatches.append(new Swatch(index));
    }
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addWidget(capsule({new Mark, m_brand, m_machine}, 14, 20, 12));
    layout->addStretch();
    layout->addWidget(capsule(swatches, 8, 8, 0));
    layout->addWidget(capsule({m_battery, m_date, m_clock}, 20, 20, 16));

    connect(&Theme::instance(), &Theme::changed, this, &Header::restyle);
    restyle();
    refresh();
}

void Header::refresh()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_clock->setText(now.toString(QStringLiteral("HH:mm")));
    m_date->setText(QLocale().toString(now, QStringLiteral("dddd, d. MMMM")));
    m_machine->setText(QStringLiteral("%1     Kernel %2     läuft seit %3")
                           .arg(QSysInfo::machineHostName(), QSysInfo::kernelVersion(),
                                metrics::formatUptime(metrics::readFile(QStringLiteral("/proc/uptime")))));
    const auto charge = metrics::battery();
    m_battery->setVisible(charge.has_value());
    if (charge) {
        m_battery->setText(QStringLiteral("Akku %1 %").arg(charge->percent));
        const Palette &colors = Theme::instance().palette();
        m_battery->setStyleSheet(QStringLiteral("color: %1;").arg((charge->percent <= lowBattery ? colors.alert : colors.muted).name()));
    }
}

void Header::restyle()
{
    const Palette &colors = Theme::instance().palette();
    for (QLabel *quiet : {m_machine, m_date}) {
        quiet->setStyleSheet(QStringLiteral("color: %1;").arg(colors.muted.name()));
    }
    for (QLabel *strong : {m_brand, m_clock}) {
        strong->setStyleSheet(QStringLiteral("color: %1;").arg(colors.text.name()));
    }
}

void Header::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_machine->setVisible(width() >= roomForMachine);
}
