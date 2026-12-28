#pragma once

#include "button.h"

#include <QVariantAnimation>
#include <QWidget>

class Tab : public Button
{
    Q_OBJECT

public:
    explicit Tab(const QString &title, QWidget *parent = nullptr);
    void setRunning(bool running);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_running = false;
};

// Reiterleiste. Die Markierung gleitet zum gewählten Reiter.
class TabBar : public QWidget
{
    Q_OBJECT

public:
    explicit TabBar(const QStringList &titles, QWidget *parent = nullptr);
    void setCurrent(int index);
    int current() const;
    void setRunning(int index, bool running);

Q_SIGNALS:
    void selected(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QRect target() const;

    QList<Tab *> m_tabs;
    QVariantAnimation m_marker;
    int m_current = -1;
};
