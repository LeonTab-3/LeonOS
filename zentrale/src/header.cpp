#include "header.h"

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
constexpr int headerHeight = 60;
constexpr int margin = 20;
constexpr int markSize = 24;
constexpr int swatchArea = 40;
constexpr int swatchInset = 14;
constexpr int lowBattery = 15;
constexpr int roomForMachine = 1200;

QLabel *label(int pixels, QFont::Weight weight = QFont::Normal)
{
    auto *result = new QLabel;
    result->setFont(Theme::font(pixels, weight));
    return result;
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
    const QColor color = Theme::palettes()[m_index].accent;
    const QRect area = rect().adjusted(swatchInset, swatchInset, -swatchInset, -swatchInset);
    painter.fillRect(area, color);
    if (Theme::instance().index() == m_index) {
        painter.setPen(color);
        painter.drawRect(area.adjusted(-4, -4, 3, 3));
    } else {
        QColor veil = Theme::instance().palette().background;
        veil.setAlphaF(float(0.45 * (1 - glow())));
        painter.fillRect(area, veil);
    }
    paintFocus(painter, Theme::instance().palette().text);
}

Header::Header(QWidget *parent)
    : QWidget(parent)
    , m_brand(label(18, QFont::DemiBold))
    , m_machine(label(13))
    , m_battery(label(13))
    , m_date(label(13))
    , m_clock(label(26, QFont::Light))
{
    setFixedHeight(headerHeight);
    m_brand->setText(QStringLiteral("LeonOS"));

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(margin + markSize + 10, 0, margin, 0);
    layout->setSpacing(22);
    layout->addWidget(m_brand);
    m_machine->setMinimumWidth(1);
    layout->addWidget(m_machine);
    layout->addStretch();
    auto *swatches = new QHBoxLayout;
    swatches->setSpacing(0);
    for (int index = 0; index < Theme::palettes().size(); ++index) {
        swatches->addWidget(new Swatch(index));
    }
    layout->addLayout(swatches);
    layout->addWidget(m_battery);
    layout->addWidget(m_date);
    layout->addWidget(m_clock);

    connect(&Theme::instance(), &Theme::changed, this, &Header::restyle);
    restyle();
    refresh();
}

void Header::refresh()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_clock->setText(now.toString(QStringLiteral("HH:mm")));
    m_date->setText(QLocale().toString(now, QStringLiteral("dddd, d. MMMM")));
    m_machine->setText(QStringLiteral("%1   Kernel %2   läuft seit %3")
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
    update();
}

void Header::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_machine->setVisible(width() >= roomForMachine);
}

void Header::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const Palette &colors = Theme::instance().palette();
    drawMark(painter, QRectF(margin, (height() - markSize) / 2, markSize, markSize), colors.text, colors.accent);
    painter.fillRect(0, height() - 1, width(), 1, Theme::instance().line());
}
