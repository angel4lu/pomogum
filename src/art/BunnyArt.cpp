#include "BunnyArt.h"

#include <QHash>
#include <QList>
#include <cmath>
#include <functional>
#include <numbers>

namespace BunnyArt {

const Look Light{0xffffffff, 0xfffadde6, 0xff40395c, 0xff40395c};
const Look Dark{0xffc6c2cb, 0xffd9b3c0, 0xff3a3450, 0xff3a3450};

namespace {

constexpr QRgb Pink = 0xffff9dbb, Sheen = 0xfffadde6, White = 0xffffffff;

struct Row {
    int y, left, right;
};
using Shape = QList<Row>;

struct Part {
    Shape shape;
    QRgb fill = 0;       // 0: fur
    bool flat = false;   // no outline
    bool tint = false;
    bool shade = false;  // a soft shadow under the part in front of it
};

// JavaScript's Math.round, which the design page uses
int rounded(double v) { return int(std::floor(v + .5)); }
double mix(double a, double b, double k) { return a + (b - a) * k; }

class Canvas
{
public:
    explicit Canvas(int stretch) : image(Wide, Shut + stretch, QImage::Format_ARGB32_Premultiplied) { image.fill(Qt::transparent); }
    explicit Canvas(const QImage &start) : image(start) {}
    void set(int x, int y, int w, int h, QRgb c)
    {
        for (int j = y; j < y + h; ++j)
            for (int i = x; i < x + w; ++i)
                if (image.valid(i + Left, j + Top))
                    image.setPixel(i + Left, j + Top, c);
    }
    void both(int x, int y, int w, int h, QRgb c)
    {
        set(x, y, w, h, c);
        set(100 - x - w, y, w, h, c);
    }
    QImage image;
};

// Re-orders the steps of a curve so they only ever get longer or only shorter, never jittery.
QList<int> climb(const QList<int> &q)
{
    QList<int> up, run;
    int lead = 0;
    for (int i = 1; i < q.size(); ++i) {
        const int d = q[i] - q[i - 1];
        if (d > 0) {
            up << d;
            run << 0;
        } else if (!run.isEmpty()) {
            ++run.last();
        } else {
            ++lead;
        }
    }
    const int last = run.isEmpty() ? 0 : run.takeLast();
    std::stable_sort(up.begin(), up.end(), std::greater());
    std::stable_sort(run.begin(), run.end());
    run << last;
    QList<int> out(lead + 1, q.first());
    int v = q.first();
    for (int i = 0; i < up.size(); ++i) {
        v += up[i];
        for (int n = 0; n <= run[i]; ++n)
            out << v;
    }
    return out;
}

QList<int> reversed(QList<int> q)
{
    std::reverse(q.begin(), q.end());
    return q;
}

QList<int> even(const QList<int> &q)
{
    const int m = *std::max_element(q.begin(), q.end());
    const int a = q.indexOf(m), b = q.lastIndexOf(m);
    const QList<int> down = reversed(climb(reversed(q.sliced(b))));
    return climb(q.first(a + 1)) + (b > a ? q.sliced(a + 1, b - a - 1) + down : down.sliced(1));
}

// Centre, half width, half height, squareness, bottom-heaviness, tilt.
Shape egg(double cx, double cy, double a, double b, double p = 2, double k = 0, double degrees = 0)
{
    const double angle = degrees * std::numbers::pi / 180, s = std::sin(angle), c = std::cos(angle);
    const double reach = std::ceil(std::max(a, b) * 1.3) + 1;
    Shape rows;
    for (int j = int(std::floor(cy - reach)); j <= cy + reach; ++j) {
        int l = INT_MAX, r = INT_MIN;
        for (int i = int(std::floor(cx - reach)); i <= cx + reach; ++i) {
            const double x = i + .5 - cx, y = j + .5 - cy, u = x * c + y * s, v = (y * c - x * s) / b;
            if (std::abs(v) < 1 && std::abs(u) < a * (1 + k * v) * std::pow(1 - std::pow(std::abs(v), p), 1 / p)) {
                l = std::min(l, i);
                r = std::max(r, i);
            }
        }
        if (r >= l)
            rows << Row{j, l, r};
    }
    QList<int> lefts, rights;
    for (const Row &row : rows) {
        lefts << -row.left;
        rights << row.right;
    }
    lefts = even(lefts);
    rights = even(rights);
    for (int i = 0; i < rows.size(); ++i) {
        rows[i].left = -lefts[i];
        rows[i].right = rights[i];
    }
    return rows;
}

Shape flip(Shape e)
{
    for (Row &r : e)
        r = {r.y, 99 - r.right, 99 - r.left};
    return e;
}

using Pixels = QHash<QPoint, QRgb>;

// Parts from back to front. Each pixel belongs to one part, so an outline is never two pixels thick.
Pixels stacked(const QList<Part> &parts, const Look &look)
{
    QHash<QPoint, int> owner;
    for (int n = 0; n < parts.size(); ++n)
        for (const Row &r : parts[n].shape)
            for (int i = r.left; i <= r.right; ++i)
                owner[{i, r.y}] = n;
    Pixels out;
    out.reserve(owner.size());
    for (auto it = owner.cbegin(); it != owner.cend(); ++it) {
        const QPoint at = it.key();
        const int n = it.value();
        const Part &part = parts[n];
        const auto near = [&](int x, int y) { return owner.value(at + QPoint(x, y), -1); };
        const auto shaded = [&] {
            for (int d = 1; d <= 3; ++d)
                if (near(0, -d) > n)
                    return true;
            return false;
        };
        if (!part.flat && (near(1, 0) < n || near(-1, 0) < n || near(0, 1) < n || near(0, -1) < n))
            out[at] = look.line;
        else if (part.tint || (part.shade && shaded()))
            out[at] = look.tint;
        else
            out[at] = part.fill ? part.fill : look.fur;
    }
    return out;
}

void put(Canvas &g, const Pixels &pixels)
{
    for (auto it = pixels.cbegin(); it != pixels.cend(); ++it)
        g.set(it.key().x(), it.key().y(), 1, 1, it.value());
}

void stack(Canvas &g, const QList<Part> &parts, const Look &look) { put(g, stacked(parts, look)); }

enum class Eyes { Normal, Wide, Shut, Tea, Nap, Blink, Up, Down, Half, Low };

void face(Canvas &g, const Look &c, Eyes eyes, bool flush)
{
    // nose and mouth
    g.both(46, 30, 2, 1, Pink);
    g.set(47, 31, 6, 1, Pink);
    g.set(48, 32, 4, 1, Pink);
    g.set(49, 33, 2, 2, c.line);
    g.set(48, 35, 4, 1, c.line);

    if (eyes == Eyes::Half || eyes == Eyes::Low) {
        // only the lower part, under a flat lid
        const int rows[] = {8, 8, 8, 8, 6, 4}, lid = eyes == Eyes::Half ? 0 : 2;
        for (int j = lid; j < 6; ++j)
            g.both(31 - (j == lid ? 8 : rows[j]) / 2, 24 + j, j == lid ? 8 : rows[j], 1, c.eyes);
        for (const int x : {32, 70})
            g.set(x, 27, 1, 1, White);
    } else if (eyes == Eyes::Blink) {
        g.both(27, 25, 8, 2, c.line);
    } else if (eyes == Eyes::Normal || eyes == Eyes::Wide || eyes == Eyes::Up || eyes == Eyes::Down) {
        const bool wide = eyes == Eyes::Wide;
        const QList<int> rows = wide ? QList<int>{4, 8, 8, 10, 10, 10, 10, 10, 10, 8, 8, 4} : QList<int>{4, 6, 8, 8, 8, 8, 8, 8, 6, 4};
        const int top = wide ? 19 : eyes == Eyes::Up ? 19 : eyes == Eyes::Down ? 21 : 20, w = wide ? 10 : 8, shine = wide ? 3 : 2;
        for (int j = 0; j < rows.size(); ++j)
            g.both(31 - rows[j] / 2, top + j, rows[j], 1, c.eyes);
        for (const int x : {31 - w / 2, 69 - w / 2}) {
            g.set(x + 2, top + 2, shine, shine, White);
            g.set(x + w - 3, top + int(rows.size()) - 3 - (wide ? 1 : 0), 1, wide ? 2 : 1, White);
        }
    } else if (eyes == Eyes::Shut) {
        const int steps[] = {0, 1, 2, 3, 3, 2, 1, 0};
        for (int n = 0; n < 8; ++n)
            g.both(28 + steps[n], 21 + n, 3, 1, c.line);
    } else {
        const QList<QRect> tea{{26, 25, 2, 3}, {27, 23, 3, 2}, {29, 22, 5, 2}, {33, 23, 3, 2}, {35, 25, 2, 3}};
        const QList<QRect> nap{{26, 22, 2, 3}, {27, 25, 3, 2}, {29, 26, 5, 2}, {33, 25, 3, 2}, {35, 22, 2, 3}};
        for (const QRect &r : eyes == Eyes::Tea ? tea : nap)
            g.both(r.x(), r.y(), r.width(), r.height(), c.line);
    }
    g.both(27, 33, 6, 3, flush ? Pink : c.tint);  // cheeks
}

// thin: 0 to 3, how see-through the stretched gum has become
void bubble(Canvas &g, int x, int y, int radius, const Look &c, int thin, bool shine)
{
    Pixels m = stacked({{.shape = egg(x, y, radius, radius), .fill = Pink}}, c);
    const auto set = [&m](int i, int j, int w, int h, QRgb colour) {
        for (int b = j; b < j + h; ++b)
            for (int a = i; a < i + w; ++a)
                m[{a, b}] = colour;
    };
    if (radius > 4) {
        const int h = rounded(radius * .5), b = radius > 16 ? 4 : radius > 8 ? 3 : 2;
        if (shine) {
            set(x - h, y - h, b, 2, White);
            if (radius > 8)
                set(x - h - 1, y - h + 2, 2, b, White);
        }
        if (radius > 8)
            for (const Row &r : egg(x, y, radius - 3, radius - 3))
                if (r.y > y + radius * .3)
                    set(r.right - 1, r.y, 2, 1, Sheen);
    }
    for (auto it = m.cbegin(); it != m.cend(); ++it) {
        const int i = it.key().x(), j = it.key().y();
        if (thin && it.value() != c.line && it.value() != White) {
            const bool chess = (i & 1) == (j & 1), quarter = !(i & 1) && !(j & 1);
            if (thin == 1 ? quarter : thin == 2 ? chess : !quarter)
                continue;
        }
        g.set(i, j, 1, 1, it.value());
    }
}

// A torn ring flies out while the gum bits shrink.
void burst(Canvas &g, int x, int y, int radius, double p, const Look &c, bool whole)
{
    constexpr int limit = 55, n = 16;
    const double reach = radius * (.85 + .75 * (1 - std::pow(1 - p, 3)));
    for (int q = 0; q < n; ++q) {
        const double a = (q + .5) * 2 * std::numbers::pi / n, d = reach * (.82 + .09 * (q * 7 % 5));
        const int i = rounded(x + std::cos(a) * d), j = rounded(y + std::sin(a) * d);
        const double s = (q % 2 ? .3 : .19) * radius * (1 - p * .75);
        const int edge = int(std::ceil(std::max(1.6, s))) + 1;
        if (j > limit || (whole && (j - edge < -Top || i - edge < -Left || i + edge >= Wide - Left)))
            continue;
        if (s > 1.1)
            stack(g, {{.shape = egg(i, j, std::max(1.6, s), std::max(1.6, s)), .fill = Pink}}, c);
        else
            g.set(i - 1, j - 1, 2, 2, Pink);
        if (p >= .45)
            continue;
        const double b = a + std::numbers::pi / n, far = reach + radius * .25 + 2;
        for (int k = 0; k < 3; ++k) {
            const int u = rounded(x + std::cos(b) * (far + k)), v = rounded(y + std::sin(b) * (far + k));
            if (v <= limit)
                g.set(u, v, 1, 1, c.line);
        }
    }
}

void splat(Canvas &g, const Look &c, const Shape &shape) { stack(g, {{.shape = shape, .fill = Pink}}, c); }

// It drips: on the head, then on the ear, and at the mouth it stretches and pulls back. 24 steps.
void leftoverGum(Canvas &g, const Look &c, int step)
{
    const int k = step < 0 ? -1 : step % 24;
    // how far each drip has run
    const double head = k >= 0 && k < 4 ? k : k == 4 ? 1 : 0;
    const double ear = k >= 8 && k < 12 ? k - 8 : k == 12 ? 1 : 0;
    const double mouth = k == 17 || k == 19 ? 1 : k == 18 ? 2 : 0;
    splat(g, c, egg(50, 40, 10, 5) + egg(43, 45 + mouth / 2, 3.4, 4.5 + mouth / 2));
    g.set(44, 37, 3, 2, White);
    splat(g, c, egg(50, 5, 15, 5) + egg(41, 10 + head / 2, 3.6, 6 + head / 2));
    splat(g, c, egg(84, 45, 5, 4) + egg(86, 50 + ear / 2, 2, 4 + ear / 2));
    // drops that have let go
    if (k >= 4 && k < 7)
        splat(g, c, egg(41, 21 + 4 * (k - 4), 2, 2.6));
    if (k >= 12 && k < 15)
        splat(g, c, egg(86, 58 + 3 * (k - 12), 2, 2.6));
}

void glasses(Canvas &g, const Look &c)
{
    const Pixels lens = stacked({{.shape = egg(31, 25, 9, 9)}}, c);
    for (auto it = lens.cbegin(); it != lens.cend(); ++it)
        if (it.value() == c.line)
            g.both(it.key().x(), it.key().y(), 1, 1, c.line);
    g.set(40, 23, 20, 1, c.line);
}

// level: 0 is full, 9 is empty. lift: how far it is raised to the mouth.
void teaCup(Canvas &g, const Look &c, int level, int lift)
{
    stack(g, {{.shape = egg(59, 43 - lift, 5, 4.5)}}, c);
    g.set(58, 41 - lift, 3, 4, c.fur);
    Shape mug;
    for (int j = 38; j < 50; ++j)
        mug << Row{j - lift, j > 47 ? 43 : 42, j > 47 ? 56 : 57};
    const Pixels pixels = stacked({{.shape = mug, .fill = Pink}}, c);
    for (auto it = pixels.cbegin(); it != pixels.cend(); ++it) {
        const int j = it.key().y() + lift;
        const bool drunk = level >= 9 || j < 39 + level, top = j < 41 + level;
        g.set(it.key().x(), it.key().y(), 1, 1, it.value() != Pink ? it.value() : drunk ? c.fur : top ? c.tint : Pink);
    }
    const int shine = std::max(42, 41 + level);
    g.set(44, shine - lift, 2, 46 - shine, White);
}

// Soft wisps that leave the cup, wave their way up between nose and eyes, and thin out.
void steam(Canvas &g, const Look &c, int step, int wisps)
{
    constexpr int low[] = {37, 37, 37, 36, 34, 32, 30, 28}, high[] = {36, 34, 32, 30, 28, 26, 25, 24}, wave[] = {0, 1, 1, 0, -1, -1};
    for (int n = 0; n < wisps; ++n) {
        const int p = (step + n * 5) % 10;
        if (p > 7)
            continue;
        for (int y = low[p]; y >= high[p]; --y)
            if (p < 6 || !(y & 1))
                g.set((n ? 56 : 42) + wave[(y + step) % 6], y, 2, 1, c.tint);
    }
}

// A Z of n by n pixels. A thin one is fading: every other pixel is missing.
void zed(Canvas &g, const Look &c, int x, int y, int n, bool thin = false)
{
    const auto dot = [&](int i, int j) {
        if (!thin || !((i + j) & 1))
            g.set(i, j, 1, 1, c.line);
    };
    for (int i = 0; i < n; ++i) {
        dot(x + i, y);
        dot(x + i, y + n - 1);
    }
    for (int k = 1; k < n - 1; ++k)
        dot(x + n - 1 - k, y + k);
}

// Zs float away, one after another. 10 steps.
void floatingZs(Canvas &g, const Look &c, int step)
{
    struct Z { int x, y, n; };
    constexpr Z rise[] = {{80, 10, 3}, {81, 8, 3}, {82, 5, 5}, {84, 1, 5}, {87, -3, 7}, {90, -7, 7}, {93, -11, 7}};
    constexpr int stages = std::size(rise);
    const int k = step % 10;
    for (const int stage : {k, k - 3})
        if (stage >= 0 && stage < stages)
            zed(g, c, rise[stage].x, rise[stage].y, rise[stage].n, stage == stages - 1);
}

void snore(Canvas &g, const Look &c)
{
    zed(g, c, 80, 8, 5);
    zed(g, c, 88, -3, 7);
}

Shape body(int stretch)
{
    static const Shape closed = egg(50, 70, 48, 32, 2.15, .12);
    if (!stretch)
        return closed;
    int widest = 0;
    for (int i = 0; i < closed.size(); ++i)
        if (closed[i].right > closed[widest].right)
            widest = i;
    Shape out = closed.first(widest + 1);
    for (int n = 1; n <= stretch; ++n)
        out << Row{closed[widest].y + n, closed[widest].left, closed[widest].right};
    for (const Row &r : closed.sliced(widest + 1))
        out << Row{r.y + stretch, r.left, r.right};
    return out;
}

QList<Part> ears()
{
    constexpr double tilt = 27;
    // they turn around the point where they leave the head
    const double a = tilt * std::numbers::pi / 180;
    const auto at = [a](double d) { return QPointF(22.5 - d * std::sin(a), 18.3 + d * std::cos(a)); };
    const QPointF o = at(21), i = at(22.5);
    const Shape outer = egg(o.x(), o.y(), 10, 21, 2, .4, tilt), inner = egg(i.x(), i.y(), 7, 16, 2, .4, tilt);
    return {{.shape = outer}, {.shape = inner, .flat = true, .tint = true}, {.shape = flip(outer)}, {.shape = flip(inner), .flat = true, .tint = true}};
}

// The bunny without its face. It takes most of the time to draw and never moves, so the last one is kept.
const QImage &still(const Look &c, int stretch)
{
    static const QList<Part> bothEars = ears();
    static const Shape head = egg(50, 27, 31, 26, 2, .16);
    static QImage last;
    static int lastStretch = -1;
    static const Look *lastLook = nullptr;
    if (stretch == lastStretch && lastLook == &c)
        return last;
    Canvas g(stretch);
    QList<Part> parts{{.shape = egg(98, 88 + stretch, 7, 7)}, {.shape = body(stretch), .shade = true}};
    parts << bothEars << Part{.shape = head};
    stack(g, parts, c);
    stack(g, {{.shape = egg(36, 102 + stretch, 12, 6, 2.4)}, {.shape = egg(64, 102 + stretch, 12, 6, 2.4)}}, c);
    last = g.image;
    lastStretch = stretch;
    lastLook = &c;
    return last;
}

}

QImage draw(const Look &c, const View &v)
{
    Canvas g(still(c, v.stretch));

    const bool wide = v.share >= .8, flying = v.mood == Mood::Popped && v.burst < 1;
    Eyes eyes = Eyes::Normal;
    if (v.mood == Mood::Tea)
        eyes = Eyes::Tea;
    else if (v.mood == Mood::Nap)
        eyes = Eyes::Nap;
    else if (flying || (v.mood == Mood::Bubble && v.lastSeconds))
        eyes = Eyes::Shut;
    else if (v.mood == Mood::Bubble && wide)
        eyes = Eyes::Wide;
    else if (v.mood == Mood::Popped && v.step >= 0) {
        const int k = v.step % 20;
        eyes = k == 8 ? Eyes::Blink : k >= 14 && k < 17 ? Eyes::Up : Eyes::Normal;
    } else if (v.mood == Mood::Sipped && v.step >= 0) {
        const int k = v.step % 20;  // a look into the empty cup
        eyes = k >= 8 && k < 13 ? Eyes::Down : k == 13 ? Eyes::Blink : Eyes::Normal;
    } else if (v.mood == Mood::Drowsy) {
        const int k = v.step < 0 ? 0 : v.step % 15;
        eyes = k < 5 || k > 11 ? Eyes::Half : k < 7 || k > 9 ? Eyes::Low : Eyes::Nap;
    }
    face(g, c, eyes, v.mood == Mood::Tea && v.lift);

    // the full bubble is a little wider than the face; its bottom edge stops above the clock
    constexpr int full = 34, floor = 58;
    if (v.mood == Mood::Bubble) {
        const int radius = rounded(mix(3, full, v.share));
        const int y = std::min(rounded(mix(37, floor - full, v.share)), floor - radius);
        bubble(g, 50 + v.shiver, y, radius, c, v.lastSeconds ? 3 : wide ? 2 : v.share >= .55 ? 1 : 0, !v.lastSeconds);
    } else if (flying) {
        burst(g, 50, 25, 28, v.burst, c, v.wholeGum);
    } else if (v.mood == Mood::Popped) {
        leftoverGum(g, c, v.step);
    }
    if (v.glasses && v.mood != Mood::Bubble && v.mood != Mood::Popped)
        glasses(g, c);
    if (v.mood == Mood::Tea)
        teaCup(g, c, v.level, v.lift);
    if (v.mood == Mood::Sipped)
        teaCup(g, c, 9, 0);
    if (v.mood == Mood::Drowsy && v.step % 15 == 8)
        zed(g, c, 80, 10, 3);
    if (v.mood == Mood::Drowsy && v.step % 15 == 9)
        zed(g, c, 81, 8, 3);
    if (v.mood == Mood::Tea && !v.lift && v.step >= 0 && v.level < 9)
        steam(g, c, v.step, v.level < 3 ? 2 : 1);
    if (v.mood == Mood::Nap) {
        if (v.step < 0)
            snore(g, c);
        else
            floatingZs(g, c, v.step);
    }
    return g.image;
}

}
