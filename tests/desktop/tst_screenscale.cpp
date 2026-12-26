#include "desktop/ScreenScale.h"

#include <QTest>

class TestScreenScale : public QObject
{
    Q_OBJECT
private slots:
    void wholePixels()
    {
        const auto all = [](double scale) {
            QList<int> out;
            for (const int s : ScreenScale::Sizes)
                out << ScreenScale::bunnyPixel(s, scale);
            return out;
        };
        QCOMPARE(all(1), (QList<int>{3, 4, 5, 6}));
        QCOMPARE(all(1.6666666), (QList<int>{5, 7, 8, 10}));
        QCOMPARE(all(2), (QList<int>{6, 8, 10, 12}));
    }
    void onlySizesThatFit()
    {
        QVERIFY(ScreenScale::fits(75, 1, 735));
        QVERIFY(!ScreenScale::fits(75, 1, 734));
        QVERIFY(ScreenScale::fits(100, 1, 1040));
        QVERIFY(!ScreenScale::fits(125, 1, 1040));
        QVERIFY(ScreenScale::fits(125, 1.6666666, 2096));
        QVERIFY(!ScreenScale::fits(150, 1.6666666, 2096));
    }
    void smallerScreen()
    {
        QCOMPARE(ScreenScale::largestFitting(150, 1, 1040), 100);
        QCOMPARE(ScreenScale::largestFitting(75, 1, 1040), 75);
        QCOMPARE(ScreenScale::largestFitting(100, 1, 600), 75);
    }
};

QTEST_GUILESS_MAIN(TestScreenScale)
#include "tst_screenscale.moc"
