#pragma once

#include <QList>

class QScreen;

// How many screen pixels one bunny pixel takes. Qt's own scaling is off, so everything else follows from this.
namespace ScreenScale {

constexpr int SettingsHeight = 245;  // the widget with its settings open, in bunny pixels; they never scroll
inline const QList<int> Sizes{75, 100, 125, 150};

// Screen pixels per desktop pixel. XWayland's own answer is wrong on screens scaled to, say, 167%.
double of(const QScreen *screen);

int bunnyPixel(int size, double scale);
bool fits(int size, double scale, int freeHeight);
// The wanted size, or the largest smaller one that fits; never less than the smallest.
int largestFitting(int size, double scale, int freeHeight);

}
