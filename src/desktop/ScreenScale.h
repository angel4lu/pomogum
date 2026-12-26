#pragma once

class QScreen;

// How many screen pixels one bunny pixel takes. Qt's own scaling is off, so everything else follows from this.
namespace ScreenScale {

// The widget with its settings open, from the top of the head, in bunny pixels; they never scroll.
constexpr int SettingsHeight = 232;

// Screen pixels per desktop pixel. XWayland's own answer is wrong on screens scaled to, say, 167%.
double of(const QScreen *screen);

// Sizes are in %, from 60 to 150. Only those are offered that make every bunny pixel equally large.
int bunnyPixel(int size, double scale);
int percent(int bunnyPixel, double scale);
int smallest(double scale);
// The wanted size as a bunny pixel, or the largest smaller one that fits; never less than the smallest.
int largestFitting(int wanted, double scale, int freeHeight);

}
