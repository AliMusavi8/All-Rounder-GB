#include "outdoors.h"
#include "presentation.h"
#include <array>
#ifdef TEST_HOOKS
#include <emscripten.h>
#endif
namespace outdoors {
namespace {
using std::string;
using std::to_string;
struct State {
    bool photo;
    int kind;
    float elapsed = 0, flash = 0, miss = 0;
    Vector2 aim{256, 144};
    int hits = 0, cursor = 0, selected = -1, cols = 0, rows = 0;
    std::array<int, 6> tiles{};
    bool won = false;
} s;
constexpr const char* names[] = {"Brown bear", "Marmot", "Eagle", "Trout"};
int animal() {
    return s.kind == 0 ? 17 : s.kind == 1 ? 16 : 14 + std::min(2, s.hits);
}
Vector2 subject() {
    const float t = s.elapsed;
    const int n = std::min(2, s.hits);
    if (animal() == 17) {
        const float ripple = std::sin(t * 2.2f);
        return {145.f + 110 * n + 23 * std::sin(t * 1.3f), 205.f - 32 * std::abs(ripple)};
    }
    if (animal() == 16) {
        float a = t * .66f + n * 2.3f;
        return {256 + 178 * std::sin(a), 94 + 25 * std::cos(a * 1.8f)};
    }
    return {n == 0 ? 134 + 35 * std::sin(t * .75f) : 378.f, 199.f + 13 * n + 2 * std::sin(3 * t)};
}
bool inFocus() {
    Vector2 pos = subject();
    return std::abs(s.aim.x - pos.x) < 34 && std::abs(s.aim.y - pos.y) < 29;
}
void takePhoto(const Input& in, float dt) {
    s.elapsed += dt;
    s.aim.x = std::clamp(s.aim.x + in.dx * 220 * dt, 28.f, 484.f);
    s.aim.y = std::clamp(s.aim.y + in.dy * 192 * dt, 50.f, 232.f);
    if (in.tap) s.aim = {float(in.x), float(in.y)};
    if (!in.tap && !in.ok) return;
    if (!inFocus()) {
        s.miss = .7f;
        sound(Cancel);
        return;
    }
    s.miss = 0;
    ++s.hits;
    s.won = s.hits == 3;
    s.flash = s.won ? .8f : .36f;
    sound(s.won ? Win : Pickup);
}
constexpr int sx = 64, sy = 44, sw = 384, sh = 200;
void swap(const Input& in) {
    int x = s.cursor % s.cols, y = s.cursor / s.cols;
    if (in.up || in.down || in.right || in.left) {
        x = (x + s.cols + in.right - in.left) % s.cols;
        y = (y + s.rows + in.down - in.up) % s.rows;
        s.cursor = x + y * s.cols;
        sound(Move);
    }
    if (in.tap) {
        if (!inside(in, sx, sy, sw, sh)) return;
        s.cursor = (in.x - sx) * s.cols / sw + (in.y - sy) * s.rows / sh * s.cols;
    }
    if (!in.ok && !in.tap) return;
    if (s.selected < 0) {
        s.selected = s.cursor;
        sound(Accept);
        return;
    }
    std::swap(s.tiles[s.selected], s.tiles[s.cursor]);
    s.selected = -1;
    s.hits = 0;
    for (int i = 0; i < s.rows * s.cols; i++)
        s.hits += s.tiles[i] == i;
    s.won = s.hits == s.rows * s.cols;
    if (s.won) s.flash = 1.05f;
    sound(s.won ? Win : Move);
}
void viewfinder(int x, int y, Color c) {
    for (int dx : {-1, 1})
        for (int dy : {-1, 1}) {
            int a = x + dx * 35, b = y + dy * 29;
            DrawRectangle(a - (dx > 0 ? 10 : 0) - 1, b - 1, 15, 5, ink);
            DrawRectangle(a - 1, b - (dy > 0 ? 10 : 0) - 1, 5, 15, ink);
            DrawRectangle(a - (dx > 0 ? 10 : 0), b, 13, 3, c);
            DrawRectangle(a, b - (dy > 0 ? 10 : 0), 3, 13, c);
        }
    DrawCircleLines(x, y, 4, ink);
    DrawCircleLines(x, y, 3, c);
}
void camera() {
    const auto pos = subject();
    const int a = animal();
    const float t = s.elapsed;
    if (a == 17) {
        DrawEllipseLines(int(pos.x), 213, 22, 4, cream);
        DrawEllipseLines(int(pos.x), 213, 17, 3, mint);
        sparkle(pos.x - 18, 203, 3, WHITE);
    }
    float scale = a == 14 ? .96f : a == 15 ? .85f : .89f;
    float feet = pos.y + (a == 16 ? 27.f : a == 17 ? 22.f : 17.f) * scale;
    if (a <= 15) shadow(pos.x, feet, a == 14 ? 21 : 12);
    sprite(a, int(t * 5) % 4, pos.x, feet, scale,
           a == 16 ? std::cos(t * .66f + std::min(2, s.hits) * 2.3f) < 0 : a == 15);
    viewfinder(int(s.aim.x), int(s.aim.y), inFocus() ? mint : cream);
    if (s.flash > 0)
        DrawRectangle(0, 0, W, H, Fade(WHITE, std::clamp((s.flash - (s.won ? .55f : .14f)) * 3, 0.f, .7f)));
    panel(8, 7, 231, 27, ink, gold);
    label(string("Photo hunt   /   ") + names[a - 14], 19, 15, 10, cream);
    label(to_string(s.hits) + " / 3", 211, 15, 10, mint, true);
    panel(18, 253, 476, 28, ink, mint);
    label(s.won         ? "Field notes complete!"
          : s.miss > 0  ? "Try again. Keep the animal in the frame!"
          : s.flash > 0 ? "Got it!"
                        : "Aim with arrows and press Z, or tap the animal",
          256, 262, 10, s.miss > 0 ? rose : cream, true);
}
void postcard(Texture2D sheet, Rectangle rect) {
    DrawRectangle(0, 0, W, H, Fade(ink, .76f));
    panel(8, 7, 235, 27, ink, gold);
    label("Postcard repair", 19, 15, 10, cream);
    label(to_string(s.hits) + " / " + to_string(s.rows * s.cols) + " in place", 178, 15, 10, mint, true);
    panel(sx - 4, sy - 4, sw + 8, sh + 8, cream, ink);
    const int cw = sw / s.cols, ch = sh / s.rows;
    for (int i = 0; i < s.cols * s.rows; i++) {
        int x = sx + (i % s.cols) * cw, y = sy + (i / s.cols) * ch, id = s.tiles[i];
        Rectangle src = {rect.x + rect.width * (id % s.cols) / s.cols,
                         rect.y + rect.height * (id / s.cols) / s.rows, rect.width / s.cols,
                         rect.height / s.rows};
        Rectangle dst = {float(x), float(y), float(cw), float(ch)};
        DrawTexturePro(sheet, src, dst, {0, 0}, 0, WHITE);
        if (!s.won) {
            DrawRectangleLinesEx(dst, 1, ink);
            if (i == s.selected)
                DrawRectangleLinesEx(dst, 4, mint);
            else if (i == s.cursor)
                DrawRectangleLinesEx(dst, 3, gold);
            if (i == id) {
                DrawCircle(x + 10, y + 10, 6, ink);
                sparkle(x + 10, y + 10, 4, mint);
            }
        }
    }
    panel(18, 253, 476, 28, ink, cream);
    label(s.won            ? "Picture perfect!"
          : s.selected < 0 ? "Pick two pieces to swap   /   Arrows + Z or tap"
                           : "Choose a second piece   /   Stars mark correct pieces",
          256, 262, 10, cream, true);
}
} // namespace
void start(bool photo, int kind) {
    s = {};
    s.photo = photo;
    s.kind = kind;
    if (photo) return;
    s.cols = kind == 0 ? 4 : kind == 1 ? 1 : 3;
    s.rows = kind == 0 ? 1 : kind == 1 ? 4 : 2;
    constexpr int patterns[][6] = {{2, 0, 3, 1}, {3, 2, 0, 1}, {3, 5, 4, 2, 0, 1}};
    std::copy_n(patterns[kind], 6, s.tiles.begin());
}
int update(float dt, const Input& in) {
    if (in.back || (in.tap && inside(in, 435, 3, 74, 34))) return -1;
    s.flash = std::max(0.f, s.flash - dt);
    s.miss = std::max(0.f, s.miss - dt);
    if (s.flash > 0) return 0;
    if (s.won) return 1;
    if (s.photo)
        takePhoto(in, dt);
    else
        swap(in);
    return 0;
}
void draw(Texture2D sheet, Rectangle scene) {
    if (s.photo)
        camera();
    else
        postcard(sheet, scene);
    panel(438, 7, 66, 27, ink, cream);
    label("Exit", 471, 15, 10, cream, true);
#ifdef TEST_HOOKS
    Vector2 v = subject();
    EM_ASM(
        { Module.outdoors = Array.from(arguments); }, s.photo, s.kind, s.hits, int(v.x), int(v.y), s.flash,
        s.cursor, s.selected);
#endif
}
} // namespace outdoors
