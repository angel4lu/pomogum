#include "desktop/ScreenScale.h"

#include <QTest>

class TestScreenScale : public QObject
{
    Q_OBJECT
private slots:
    void everyWholePixel_data()
    {
        QTest::addColumn<double>("scale");
        QTest::addColumn<int>("freeHeight");
        QTest::addColumn<QList<int>>("sizes");
        QTest::newRow("Full HD") << 1. << 1040 << QList<int>{75, 100};
        QTest::newRow("1440") << 1. << 1400 << QList<int>{75, 100, 125, 150};
        QTest::newRow("small laptop") << 1. << 735 << QList<int>{75};
        QTest::newRow("scaled by 2") << 2. << 2096 << QList<int>{63, 75, 88, 100, 113};
        QTest::newRow("167%") << 5 / 3. << 2096 << QList<int>{60, 75, 90, 105, 120, 135};
    }
    void everyWholePixel()
    {
        QFETCH(double, scale);
        QFETCH(int, freeHeight);
        QList<int> sizes;
        for (int cell = ScreenScale::smallest(scale);; ++cell) {
            sizes << ScreenScale::percent(cell, scale);
            QCOMPARE(ScreenScale::bunnyPixel(sizes.last(), scale), cell);  // what is remembered gives the same size again
            if (ScreenScale::largestFitting(cell + 1, scale, freeHeight) == cell)
                break;
        }
        QTEST(sizes, "sizes");
    }
    void smallerScreen()
    {
        QCOMPARE(ScreenScale::largestFitting(6, 1, 1040), 4);
        QCOMPARE(ScreenScale::largestFitting(3, 1, 1040), 3);
        QCOMPARE(ScreenScale::largestFitting(4, 1, 600), 3);
        QCOMPARE(ScreenScale::largestFitting(1, 1, 1040), 3);
    }
};

QTEST_GUILESS_MAIN(TestScreenScale)
#include "tst_screenscale.moc"
