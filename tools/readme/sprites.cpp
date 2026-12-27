// Draws the bunny with the app's own code while its bubble shivers and pops, one PNG per step, for the README pictures.
#include "BunnyArt.h"
#include <QGuiApplication>
#include <QString>
using namespace BunnyArt;

int main(int argc, char **argv) {
    if (argc < 2)
        return 1;
    const QString out = argv[1];
    struct { const char *name; const Look *look; } looks[] = {{"light", &Light}, {"dark", &Dark}};
    for (const auto &l : looks) {
        auto save = [&](const QString &name, View view) {
            view.wholeGum = true;
            draw(*l.look, view).save(out + "/" + l.name + "_" + name + ".png");
        };
        auto numbered = [](const char *name, int i) { return QString("%1%2").arg(name).arg(i, 2, 10, QChar('0')); };
        for (int shiver = -1; shiver <= 1; ++shiver)
            save(numbered("last", shiver + 1), {Mood::Bubble, 0.985, true, shiver});
        for (int i = 0; i <= 10; ++i)
            save(numbered("pop", i), {Mood::Popped, 1, false, 0, i / 10.0});
    }
}
