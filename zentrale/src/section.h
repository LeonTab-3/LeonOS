#pragma once

#include <QWidget>

// Abschnitt einer Spalte: Überschrift links, Zusatz rechts, Haarlinie als Abschluss.
class Section : public QWidget
{
    Q_OBJECT

public:
    explicit Section(const QString &title, QWidget *parent = nullptr);
    void setDetail(const QString &detail);
    QRect contentRect() const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    virtual void paintContent(QPainter &painter) = 0;
    // Klartext zum Messwert unter der Maus, leer wenn dort keiner ist
    virtual QString describe(const QPoint &position) const;

private:
    QString m_title;
    QString m_detail;
};
