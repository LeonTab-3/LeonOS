#include "tabs.h"

#include "motion.h"
#include "theme.h"

#include <QHBoxLayout>
#include <QPainter>

namespace {
constexpr int barHeight = 48;
constexpr int padding = 18;
constexpr int markerHeight = 2;
constexpr int dot = 5;
constexpr int narrowest = 60;
constexpr int hintMargin = 20;
}

Tab::Tab(const QString &title, QWidget *parent)
    : Button(title, parent)
{
    setCheckable(true);
    setAutoExclusive(true);
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
}

void Tab::setRunning(bool running)
{
    m_running = running;
    setAccessibleDescription(running ? QStringLiteral("läuft") : QString());
    update();
}

QSize Tab::sizeHint() const
{
    // Breite der fetten Schrift, damit beim Umschalten nichts springt
    return {QFontMetrics(Theme::font(15, QFont::DemiBold)).horizontalAdvance(text()) + 2 * padding + dot + 8, barHeight};
}

QSize Tab::minimumSizeHint() const
{
    return {narrowest, barHeight};
}

void Tab::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const Palette &colors = Theme::instance().palette();
    const int middle = (height() - markerHeight) / 2;
    if (m_running) {
        painter.fillRect(padding, middle - dot / 2, dot, dot, isChecked() ? colors.accent : colors.muted);
    }
    painter.setFont(Theme::font(15, isChecked() ? QFont::DemiBold : QFont::Normal));
    painter.setPen(isChecked() ? colors.text : Theme::mix(colors.muted, colors.text, glow()));
    const QRect line = QRect(0, 0, width(), 2 * middle).adjusted(padding + dot + 8, 0, -padding / 2, 0);
    painter.drawText(line, Qt::AlignVCenter | Qt::AlignLeft, painter.fontMetrics().elidedText(text(), Qt::ElideRight, line.width()));
    paintFocus(painter, colors.text);
}

TabBar::TabBar(const QStringList &titles, QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->setSpacing(0);
    for (const QString &title : titles) {
        const int index = int(m_tabs.size());
        auto *tab = new Tab(title);
        tab->setToolTip(QStringLiteral("Strg+Alt+%1").arg(index + 1));
        connect(tab, &QPushButton::clicked, this, [this, index] { Q_EMIT selected(index); });
        layout->addWidget(tab);
        m_tabs.append(tab);
    }
    layout->addStretch();
    setFixedHeight(barHeight);

    m_marker.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_marker, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void TabBar::setCurrent(int index)
{
    const QVariant from = m_current < 0 ? QVariant() : m_marker.currentValue();
    m_current = index;
    m_tabs[index]->setChecked(true);
    m_marker.stop();
    m_marker.setStartValue(from.isValid() ? from : target());
    m_marker.setEndValue(target());
    m_marker.setDuration(motion::duration(motion::normal));
    m_marker.start();
}

int TabBar::current() const
{
    return m_current;
}

void TabBar::setRunning(int index, bool running)
{
    m_tabs[index]->setRunning(running);
}

QRect TabBar::target() const
{
    const QRect tab = m_tabs[m_current]->geometry();
    return {tab.left() + padding, height() - markerHeight, tab.width() - 2 * padding, markerHeight};
}

void TabBar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_current >= 0) {
        layout()->activate();
        m_marker.stop();
        m_marker.setStartValue(target());
        m_marker.setEndValue(target());
        m_marker.start();
    }
}

void TabBar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(0, height() - 1, width(), 1, Theme::instance().line());
    // Ohne Hinweis findet niemand aus dem Terminal zurück, dort gehört die Tabulatortaste dem Programm.
    const QString hint = QStringLiteral("Strg+Alt+0  Startspalte     1 bis %1  Terminal").arg(m_tabs.size());
    painter.setFont(Theme::font(12));
    const int free = width() - m_tabs.last()->geometry().right() - 2 * hintMargin;
    if (painter.fontMetrics().horizontalAdvance(hint) <= free) {
        painter.setPen(Theme::instance().palette().muted);
        painter.drawText(rect().adjusted(0, 0, -hintMargin, -markerHeight), Qt::AlignVCenter | Qt::AlignRight, hint);
    }
    if (m_current >= 0) {
        painter.fillRect(m_marker.currentValue().toRect(), Theme::instance().palette().accent);
    }
}
