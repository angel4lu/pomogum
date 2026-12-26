#include "desktop/PanelTimer.h"

#include <QTest>

class TestPanelTimer : public QObject
{
    Q_OBJECT
private slots:
    void label_data()
    {
        QTest::addColumn<QString>("state");
        QTest::addColumn<int>("left");
        QTest::addColumn<QString>("label");
        QTest::newRow("start") << "running" << 1500 << "25";
        QTest::newRow("rounded up") << "running" << 1499 << "25";
        QTest::newRow("whole minutes") << "running" << 1440 << "24";
        QTest::newRow("just over a minute") << "running" << 61 << "2";
        QTest::newRow("one minute") << "running" << 60 << "1";
        QTest::newRow("seconds") << "running" << 42 << ":42";
        QTest::newRow("two digits") << "running" << 7 << ":07";
        QTest::newRow("paused") << "paused" << 600 << "10";
        QTest::newRow("no session") << "ready" << 1500 << "";
        QTest::newRow("log question") << "asking" << 0 << "";
    }
    void label()
    {
        QFETCH(QString, state);
        QFETCH(int, left);
        QTEST(PanelTimer::labelFor(state, left), "label");
    }
    void picturesFillEverySize()
    {
        for (const QString label : {"", "5", "25", "60", ":42"})
            for (const int size : {16, 22, 24, 32, 48}) {
                const QImage image = PanelTimer::picture(label, false, size);
                QCOMPARE(image.size(), QSize(size, size));
                int left = size, right = -1;
                for (int y = 0; y < size; ++y)
                    for (int x = 0; x < size; ++x)
                        if (image.pixelColor(x, y).alpha())
                            left = std::min(left, x), right = std::max(right, x);
                QCOMPARE(left, 0);
                QCOMPARE(right, size - 1);
            }
        QVERIFY(PanelTimer::picture("25", true, 24) != PanelTimer::picture("25", false, 24));
    }
};

QTEST_MAIN(TestPanelTimer)
#include "tst_paneltimer.moc"
