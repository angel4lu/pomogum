#include "desktop/PanelTimer.h"

#include <QTest>

class TestPanelTimer : public QObject
{
    Q_OBJECT
private slots:
    void sharpInEverySize()
    {
        for (const int size : {16, 22, 24, 32, 44, 48}) {
            const QImage image = PanelTimer::picture(false, size);
            QCOMPARE(image.size(), QSize(size, size));
            int left = size, right = -1;
            QSet<QRgb> colours;
            for (int y = 0; y < size; ++y)
                for (int x = 0; x < size; ++x)
                    if (image.pixelColor(x, y).alpha()) {
                        left = std::min(left, x), right = std::max(right, x);
                        colours << image.pixel(x, y);
                    }
            QCOMPARE(left, 0);
            QCOMPARE(right, size - 1);
            QCOMPARE(colours.size(), 3);  // fur, pink and line: no blurred edges
        }
    }
    void pausedIsGrey() { QVERIFY(PanelTimer::picture(true, 24) != PanelTimer::picture(false, 24)); }
};

QTEST_MAIN(TestPanelTimer)
#include "tst_paneltimer.moc"
