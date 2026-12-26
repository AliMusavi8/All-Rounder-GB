#include "compass.h"
#include <array>

namespace compass {
namespace {
constexpr int radius = 31, x = 46;
constexpr float scale = 7.f;
constexpr Color fog = {171, 175, 191, 255};
int centerY() {
    auto pos = field::player;
    return pos.x - field::camera.x < 112 && pos.y - field::camera.y > 159 ? 80 : 211;
}
// Circle spans are constant. All scanlines share one texture and a single GPU batch.
struct Spans {
    int half[2 * radius]{};
    Spans() {
        for (int y = -radius; y < radius; y++)
            half[y + radius] = int(std::round(std::sqrt(radius * radius - (y + .5f) * (y + .5f))));
    }
};
} // namespace
bool hit(const Input& in) {
    int dx = in.x - x, dy = in.y - centerY();
    return in.tap && dx * dx + dy * dy < 39 * 39;
}
Color color(const field::Actor& a, bool locked) {
    if (locked) return fog;
    if (a.quest) return gold;
    if (a.row == -7) return rose;
    if (a.row >= 10) return mint;
    if (a.row >= 6) return {202, 151, 255, 255};
    if (a.row == -5) return mint;
    return cream;
}
void lock(int x, int y) {
    DrawCircle(x, y, 6, ink);
    DrawRectangle(x - 3, y - 1, 7, 5, fog);
    DrawRectangle(x - 2, y - 3, 5, 3, fog);
    DrawRectangle(x - 1, y - 2, 3, 1, ink);
    DrawRectangle(x, y + 1, 1, 2, ink);
}
void draw(float time, int lockedId) {
    const int y = centerY();
    const float cx = std::clamp(field::player.x, 142.f, field::MW - 142.f);
    const float cy = std::clamp(field::player.y, 115.f, field::MH - 115.f);
    static const Spans spans;
    auto tex = field::mapTexture();
    DrawCircle(x, y + 1, 36, Fade(ink, .6f));
    DrawCircle(x, y, 35, ink);
    DrawCircle(x, y, 34, gold);
    DrawCircle(x, y, 32, ink);
    for (int row = -radius; row < radius; row++) {
        float sy = cy + row * scale;
        float half = spans.half[row + radius];
        float l = std::max(-half, std::ceil(-cx / scale));
        float r = std::min(half, std::floor((field::MW - cx) / scale));
        if (sy < 0 || sy + scale > field::MH || r <= l) continue;
        DrawTexturePro(tex, {std::round(cx / scale) + l, std::floor(sy / scale), r - l, 1},
                       {x + l, float(y + row), r - l, 1}, {0, 0}, 0, Color{189, 197, 198, 255});
    }
    for (auto& a : field::actors) {
        float dx = (a.x - cx) / scale, dy = (a.y - cy) / scale;
        float dist = std::hypot(dx, dy);
        if (dist > 27) {
            if (!a.quest) continue;
            dx = dx * 27 / dist;
            dy = dy * 27 / dist;
        }
        int ax = x + int(std::round(dx)), ay = y + int(std::round(dy));
        if (a.id == lockedId) {
            lock(ax, ay);
            continue;
        }
        if (a.quest) {
            DrawCircle(ax, ay, 5, ink);
            sparkle(ax, ay, 3 + int(std::sin(time * 5) > .4f), gold);
        } else {
            DrawRectangle(ax - 2, ay - 2, 5, 5, ink);
            DrawRectangle(ax - 1, ay - 1, 3, 3, color(a, false));
        }
    }
    const int px = x + int(std::round((field::player.x - cx) / scale)),
              py = y + int(std::round((field::player.y - cy) / scale));
    DrawCircle(px, py, 4, ink);
    DrawCircle(px, py, 3, mint);
    DrawRectangle(px - 1, py - 1, 2, 2, WHITE);
    for (int j = 0; j < 5; j++)
        DrawRectangle(x - j, y - 38 + j, 2 * j + 1, 1, cream);
}
} // namespace compass
