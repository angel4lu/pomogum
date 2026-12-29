#include "art/BunnyArt.h"

#include <QTest>

using namespace BunnyArt;

class TestBunnyArt : public QObject
{
    Q_OBJECT
private slots:
    void flyingGumIsNeverCut()
    {
        for (int step = 0; step < 12; ++step) {
            const BunnyArt::View view{.mood = BunnyArt::Mood::Popped, .burst = step / 12., .wholeGum = true};
            const QImage picture = BunnyArt::draw(BunnyArt::Light, view);
            // a cut piece would show its pink filling at the very edge, without an outline
            const QRgb pink = qRgb(0xff, 0x9d, 0xbb);
            for (int x = 0; x < picture.width(); ++x)
                QVERIFY2(picture.pixel(x, 0) != pink, qPrintable(QString("step %1, x %2").arg(step).arg(x)));
            for (int y = 0; y < picture.height(); ++y)
                QVERIFY(picture.pixel(0, y) != pink && picture.pixel(picture.width() - 1, y) != pink);
        }
    }

    // the window ends there, so more would be cut off
    void nothingReachesTheEdge()
    {
        for (int step = 0; step < 10; ++step) {
            const QImage picture = draw(Light, {.mood = Mood::Nap, .step = step});
            for (int x = 0; x < picture.width(); ++x)
                QCOMPARE(qAlpha(picture.pixel(x, 0)), 0);
            for (int y = 0; y < Top; ++y)
                QCOMPARE(qAlpha(picture.pixel(picture.width() - 1, y)), 0);
        }
    }

    void matchesTheApprovedDesign_data()
    {
        QTest::addColumn<View>("view");
        const auto bubble = [](double share, bool last = false, int shiver = 0) {
            return View{.mood = Mood::Bubble, .share = share, .lastSeconds = last, .shiver = shiver};
        };
        const QList<std::pair<const char *, View>> views{
            {"plain", {}},
            {"stretched", {.stretch = 90}},
            {"glasses", {.glasses = true, .stretch = 40}},
            {"tea", {.mood = Mood::Tea}},
            {"nap", {.mood = Mood::Nap}},
            {"level3", {.mood = Mood::Tea, .level = 3}},
            {"level6", {.mood = Mood::Tea, .level = 6}},
            {"level9", {.mood = Mood::Tea, .level = 9}},
            {"steam0", {.mood = Mood::Tea, .step = 0}},
            {"steam3", {.mood = Mood::Tea, .step = 3}},
            {"steam6", {.mood = Mood::Tea, .step = 6}},
            {"steamone", {.mood = Mood::Tea, .step = 3, .level = 3}},
            {"lift2", {.mood = Mood::Tea, .step = 0, .level = 2, .lift = 2}},
            {"lift5", {.mood = Mood::Tea, .step = 0, .level = 2, .lift = 5}},
            {"snore0", {.mood = Mood::Nap, .step = 0}},
            {"snore3", {.mood = Mood::Nap, .step = 3}},
            {"snore6", {.mood = Mood::Nap, .step = 6}},
            {"snore9", {.mood = Mood::Nap, .step = 9}},
            {"bubble04", bubble(.04)},
            {"bubble50", bubble(.5)},
            {"bubble60", bubble(.6)},
            {"bubble86", bubble(.86)},
            {"bubble995", bubble(.995, true)},
            {"shiver", bubble(.995, true, 1)},
            {"burst", {.mood = Mood::Popped, .share = 1, .burst = .3}},
            {"burst70", {.mood = Mood::Popped, .share = 1, .burst = .7}},
            {"gum", {.mood = Mood::Popped, .share = 1}},
            {"drip2", {.mood = Mood::Popped, .share = 1, .step = 2}},
            {"drip5", {.mood = Mood::Popped, .share = 1, .step = 5}},
            {"drip8", {.mood = Mood::Popped, .share = 1, .step = 8}},
            {"drip10", {.mood = Mood::Popped, .share = 1, .step = 10}},
            {"drip13", {.mood = Mood::Popped, .share = 1, .step = 13}},
            {"drip15", {.mood = Mood::Popped, .share = 1, .step = 15}},
            {"drip17", {.mood = Mood::Popped, .share = 1, .step = 17}},
            {"drip18", {.mood = Mood::Popped, .share = 1, .step = 18}},
            {"look", {.mood = Mood::Sipped}},
            {"look10", {.mood = Mood::Sipped, .step = 10}},
            {"look13", {.mood = Mood::Sipped, .step = 13}},
            {"drowsy", {.mood = Mood::Drowsy}},
            {"drowsy5", {.mood = Mood::Drowsy, .step = 5}},
            {"drowsy8", {.mood = Mood::Drowsy, .step = 8}},
            {"drowsy9", {.mood = Mood::Drowsy, .step = 9}},
        };
        for (const auto &[name, view] : views)
            QTest::newRow(name) << view;
    }

    void matchesTheApprovedDesign()
    {
        QFETCH(View, view);
        for (const bool dark : {false, true}) {
            const QString file = QStringLiteral(REFERENCE "/%1-%2.png").arg(QTest::currentDataTag(), dark ? "dark" : "light");
            const QImage wanted = QImage(file).convertToFormat(QImage::Format_ARGB32_Premultiplied);
            QVERIFY2(!wanted.isNull(), qPrintable(file));
            const QImage got = draw(dark ? Dark : Light, view);
            QCOMPARE(got.size(), wanted.size());
            int different = 0;
            for (int y = 0; y < got.height(); ++y)
                for (int x = 0; x < got.width(); ++x)
                    different += got.pixel(x, y) != wanted.pixel(x, y);
            QCOMPARE(different, 0);
        }
    }
};

QTEST_GUILESS_MAIN(TestBunnyArt)
#include "tst_bunnyart.moc"
