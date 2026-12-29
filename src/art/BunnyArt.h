#pragma once

#include <QColor>
#include <QImage>

// The approved pixel drawing, ported from design page 20.
// One image pixel is one bunny pixel. tests/art compares it with pictures from that page.
namespace BunnyArt {

constexpr int Wide = 118;  // the whole widget
constexpr int Shut = 124;  // its height with a closed tummy
constexpr int Left = 6;    // where the bunny starts inside it
constexpr int Top = 14;

enum class Mood { Plain, Bubble, Popped, Tea, Nap, Sipped, Drowsy };  // the last two: after a break

struct Look {
    QRgb fur, tint, line, eyes;
};
extern const Look Light;
extern const Look Dark;

struct View {
    Mood mood = Mood::Plain;
    double share = 0;      // how much of the session has passed, 0 to 1
    bool lastSeconds = false;
    int shiver = 0;        // -1, 0 or 1
    double burst = 1;      // 0 to 1 while the gum flies out, 1 when it has settled
    bool wholeGum = false;  // leave out flying gum that the edge of the picture would cut
    bool glasses = false;
    int stretch = 0;       // extra height of the tummy
    int step = -1;         // which picture of a loop; -1: the still one
    int level = 0;         // sips taken from the cup: 0 is full, 9 is empty
    int lift = 0;          // how far the cup is raised

    bool operator==(const View &) const = default;
};

QImage draw(const Look &look, const View &view);

}
