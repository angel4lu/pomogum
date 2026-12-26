#include "desktop/PanelTimer.h"

#include <QTest>

class TestPanelTimer : public QObject
{
    Q_OBJECT
private slots:
    void logoInEverySize()
    {
        for (const int size : {16, 22, 24, 32, 37, 44, 48, 96}) {
            const QImage image = PanelTimer::picture(false, size);
            QCOMPARE(image.size(), QSize(size, size));
            int left = size, right = -1;
            for (int y = 0; y < size; ++y)
                for (int x = 0; x < size; ++x)
                    if (image.pixelColor(x, y).alpha())
                        left = std::min(left, x), right = std::max(right, x);
            QCOMPARE(left, 0);
            QCOMPARE(right, size - 1);
            const QColor gum = image.pixelColor(size / 2, size * 6 / 10);
            QVERIFY(gum.red() > gum.green() + 60);
        }
    }
    void fillsTheSquare()
    {
        const QImage image = PanelTimer::picture(false, 40);
        int rows = 0;
        QSet<QRgb> colours;
        for (int y = 0; y < 40; ++y) {
            bool used = false;
            for (int x = 0; x < 40; ++x) {
                colours << image.pixel(x, y);
                used = used || qAlpha(image.pixel(x, y));
            }
            rows += used;
        }
        QVERIFY(rows >= 36);          // it looked small beside other icons
        QCOMPARE(colours.size(), 6);  // nothing, line, white and three pinks: no blurred edges
    }
    void pausedIsGrey()
    {
        const QImage image = PanelTimer::picture(true, 24);
        for (int y = 0; y < 24; ++y)
            for (int x = 0; x < 24; ++x) {
                const QRgb c = image.pixel(x, y);
                QVERIFY(std::abs(qRed(c) - qBlue(c)) < 4 || qAlpha(c) < 40);
            }
        QVERIFY(image != PanelTimer::picture(false, 24));
    }
};

QTEST_MAIN(TestPanelTimer)
#include "tst_paneltimer.moc"
