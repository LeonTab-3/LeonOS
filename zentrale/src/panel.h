#pragma once

#include <QWidget>

// Rahmen mit abgeschrägter Ecke und Titelzeile. Inhalt liegt in contentRect().
class Panel : public QWidget
{
    Q_OBJECT

public:
    explicit Panel(const QString &title, QWidget *parent = nullptr);
    void setNote(const QString &note);
    QRect contentRect() const;

protected:
    void paintEvent(QPaintEvent *event) override;
    virtual void paintContent(QPainter &painter);

private:
    QString m_title;
    QString m_note;
};
