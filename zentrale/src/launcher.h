#pragma once

#include "button.h"
#include "icons.h"

#include <QWidget>

struct LaunchItem {
    QString title;
    // Name im Symbolthema. Leer heißt: die Schaltfläche bringt ihr Zeichen selbst mit.
    QString symbol;
    QString hint;
    QString program;
    QStringList arguments;
};

// App als Kachel: großes Symbol, Name darunter
class AppTile : public Button
{
    Q_OBJECT

public:
    explicit AppTile(const LaunchItem &item, QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    double radius() const override;

private:
    LaunchItem m_item;
};

// Kapsel mit Zeichen, Name und Tastenkürzel. Die Hauptaktion ist farbig gefüllt.
class LaunchButton : public Button
{
    Q_OBJECT

public:
    LaunchButton(Icon icon, const LaunchItem &item, bool primary, QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Icon m_icon;
    LaunchItem m_item;
    bool m_primary;
};

// Ablagefläche für Programme von Windows, Linux und Mac. Ist Platz, wird daraus eine große Blase.
class DropButton : public Button
{
    Q_OBJECT

public:
    explicit DropButton(QWidget *parent = nullptr);
    void setActive(bool active);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    double radius() const override;

private:
    void paintLarge(QPainter &painter) const;
    void paintSmall(QPainter &painter) const;

    bool m_active = false;
    // Schwillt an, solange eine Datei darüber schwebt
    QVariantAnimation m_swell;
};

// Linke Spalte: suchen, Apps starten, Programme öffnen, sperren und ausschalten.
class Launcher : public QWidget
{
    Q_OBJECT

public:
    explicit Launcher(QWidget *parent = nullptr);
    static QList<LaunchItem> items();
    static LaunchItem searchItem();
    static LaunchItem installItem();
    static QList<LaunchItem> systemItems();
    void focusFirst();
    void setDropActive(bool active);

Q_SIGNALS:
    void requested(const QString &program, const QStringList &arguments);
    // Mit Escape geht es zurück ins Terminal.
    void dismissed();

private:
    QWidget *createTiles();
    void connectLaunch(QPushButton *button, const LaunchItem &item);
    void chooseProgramFile();

    QPushButton *m_first = nullptr;
    DropButton *m_drop;
};
