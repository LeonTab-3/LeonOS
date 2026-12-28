#include "drawing.h"

#include <QTest>

class TestDrawing : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cornersAreRoundOnlyWhereAsked()
    {
        const QPainterPath path = drawing::rounded(QRectF(0, 0, 200, 40), {14, 14, 0, 0});
        QCOMPARE(path.boundingRect(), QRectF(0, 0, 200, 40));
        QVERIFY(!path.contains(QPointF(1, 1)));
        QVERIFY(!path.contains(QPointF(199, 1)));
        QVERIFY(path.contains(QPointF(1, 39)));
        QVERIFY(path.contains(QPointF(199, 39)));
    }

    void shadowLeavesTheWindowClear()
    {
        const drawing::Shadow shadow = drawing::shadow(14, 0.6);
        const QRectF window = QRectF(shadow.image.rect()).marginsRemoved(shadow.padding);
        QCOMPARE(shadow.image.pixelColor(window.center().toPoint()).alpha(), 0);
        QCOMPARE(shadow.image.pixelColor(int(window.center().x()), int(window.top()) + 2).alpha(), 0);
        QVERIFY(shadow.image.pixelColor(int(window.center().x()), int(window.bottom()) + 2).alpha() > 60);
    }

    void shadowFadesOutBeforeItsEdge()
    {
        const QImage image = drawing::shadow(14, 0.6).image;
        for (int x = 0; x < image.width(); ++x) {
            QCOMPARE_LE(image.pixelColor(x, 0).alpha(), 1);
            QCOMPARE_LE(image.pixelColor(x, image.height() - 1).alpha(), 1);
        }
        for (int y = 0; y < image.height(); ++y) {
            QCOMPARE_LE(image.pixelColor(0, y).alpha(), 1);
            QCOMPARE_LE(image.pixelColor(image.width() - 1, y).alpha(), 1);
        }
    }

    // KWin dehnt diesen Bereich. Lägen die Ecken darin, würden sie verzerrt.
    void stretchedPartIsFreeOfCorners()
    {
        const drawing::Shadow shadow = drawing::shadow(14, 0.6);
        QCOMPARE_GE(shadow.stretch.left(), shadow.padding.left() + 14);
        QCOMPARE_GE(shadow.stretch.top(), shadow.padding.top() + 14);
        const int column = int(shadow.stretch.left());
        for (int y = 0; y < shadow.image.height(); ++y) {
            QCOMPARE(shadow.image.pixel(column, y), shadow.image.pixel(column + 1, y));
        }
    }

    void everyGlyphFitsItsField()
    {
        using enum drawing::Glyph;
        for (const auto kind : {Menu, AllDesktops, Minimize, Maximize, Restore, Close, Help, Shade, Below, Above}) {
            const QPainterPath path = drawing::glyph(kind);
            QVERIFY(!path.isEmpty());
            // Punktweise geprüft: Ein waagerechter Strich hat keine Höhe und gälte sonst als leer.
            const QRectF field(1.5, 1.5, 9, 9);
            QVERIFY(field.contains(path.controlPointRect().topLeft()));
            QVERIFY(field.contains(path.controlPointRect().bottomRight()));
        }
        QVERIFY(drawing::glyph(None).isEmpty());
    }

    void mixingEndsAtBothColors()
    {
        const QColor first(10, 20, 30, 40);
        const QColor second(200, 100, 50, 255);
        QCOMPARE(drawing::mixed(first, second, 0).rgba(), first.rgba());
        QCOMPARE(drawing::mixed(first, second, 1).rgba(), second.rgba());
    }
};

QTEST_GUILESS_MAIN(TestDrawing)
#include "test_drawing.moc"
