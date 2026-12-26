#include "presentation.h"
#include <array>

namespace {
Texture2D cast;
constexpr Color outer = {23, 19, 46, 255}, shine = {255, 251, 213, 255};
void cut(int x, int y, int w, int h, Color c) {
    DrawRectangle(x + 3, y, w - 6, h, c);
    DrawRectangle(x, y + 3, 3, h - 6, c);
    DrawRectangle(x + w - 3, y + 3, 3, h - 6, c);
    for (int j : {y + 1, y + h - 3}) {
        DrawRectangle(x + 1, j, 2, 2, c);
        DrawRectangle(x + w - 3, j, 2, 2, c);
    }
}
} // namespace
int width(const std::string& s, int size) {
    return int(std::ceil(MeasureTextEx(GetFontDefault(), s.c_str(), size, 1).x));
}
void label(const std::string& s, int x, int y, int size, Color c, bool centered) {
    if (centered) x -= width(s, size) / 2;
    DrawTextEx(GetFontDefault(), s.c_str(), {float(x), float(y)}, size, 1, c);
}
void panel(int x, int y, int w, int h, Color fill, Color border) {
    cut(x, y + 2, w, h, Color{18, 15, 39, 124});
    cut(x, y, w, h, outer);
    cut(x + 1, y + 1, w - 2, h - 2, border);
    cut(x + 2, y + 2, w - 4, h - 4, fill);
    DrawRectangle(x + 5, y + 3, w - 10, 1, Color{255, 255, 255, 29});
}
void sprite(int row, int frame, float x, float y, float scale, bool flip, Color tint) {
    const float s = std::round(scale * 64);
    DrawTexturePro(cast, {float(frame * 64), float(row * 64), flip ? -64.f : 64.f, 64},
                   {std::round(x - s / 2), std::round(y - 60 * scale), s, s}, {0, 0}, 0, tint);
}
void shadow(float x, float y, float r) {
    DrawEllipse(int(x), int(y), r + 2, r * .35f, Color{40, 24, 57, 74});
    DrawEllipse(int(x), int(y), r * .8f, r * .24f, Color{44, 23, 49, 93});
}
void sparkle(float x, float y, int r, Color c) {
    int a = std::round(x), b = std::round(y);
    if (r < 1) return;
    DrawRectangle(a - r, b, 2 * r + 1, 1, c);
    DrawRectangle(a, b - r, 1, 2 * r + 1, c);
    if (r > 2) DrawRectangle(a - 1, b - 1, 3, 3, c);
}
bool inside(const Input& in, int x, int y, int w, int h) {
    return in.x >= x && in.x < x + w && in.y >= y && in.y < y + h;
}
namespace art {
Texture2D landscape, arena;
static Texture2D wordmark;
// Hand-cut, bevelled, seven-row lettering. Build once, then draw as a single sprite.
static void makeLogo() {
    struct Glyph {
        int w;
        int rows[7];
    };
    constexpr Glyph A{6, {30, 51, 51, 63, 51, 51, 51}}, L{5, {24, 24, 24, 24, 24, 31, 31}},
        dash{4, {0, 0, 0, 15, 15, 0, 0}}, R{6, {62, 51, 51, 62, 60, 54, 51}},
        O{6, {30, 51, 51, 51, 51, 51, 30}}, U{6, {51, 51, 51, 51, 51, 51, 30}},
        N{7, {99, 115, 123, 127, 111, 103, 99}}, D{6, {60, 54, 51, 51, 51, 54, 60}},
        E{5, {31, 24, 24, 30, 24, 24, 31}}, gap{2, {}}, G{6, {30, 51, 48, 55, 51, 51, 30}},
        B{6, {62, 51, 51, 62, 51, 51, 62}};
    constexpr Glyph g[] = {A, L, L, dash, R, O, U, N, D, E, R, gap, G, B};
    int sum = 0;
    for (auto a : g)
        sum += a.w * 4 + 6;
    Image im = GenImageColor(sum + 10, 51, BLANK);
    auto print = [&](int offset, int pad, Color col, bool gradient) {
        int x = 8;
        for (int k = 0; k < int(std::size(g)); k++) {
            auto a = g[k];
            for (int j = 0; j < 7; j++)
                for (int i = 0; i < a.w; i++) {
                    int bit = 1 << (a.w - 1 - i);
                    if (!(a.rows[j] & bit)) continue;
                    int px = x + i * 4, py = 6 + j * 5 + offset;
                    if (!gradient) {
                        ImageDrawRectangle(&im, px - pad, py - pad, 4 + pad * 2, 5 + pad * 2, col);
                        continue;
                    }
                    const Color sunrise[] = {shine,
                                             {255, 238, 159, 255},
                                             {255, 224, 113, 255},
                                             {255, 201, 76, 255},
                                             {255, 172, 49, 255},
                                             {255, 146, 38, 255},
                                             {248, 115, 45, 255}};
                    const Color snow[] = {WHITE,
                                          shine,
                                          {255, 255, 222, 255},
                                          {222, 251, 227, 255},
                                          {159, 242, 216, 255},
                                          {104, 222, 208, 255},
                                          {66, 203, 203, 255}};
                    ImageDrawRectangle(&im, px, py, 4, 5, (k >= 12 ? snow : sunrise)[j]);
                    if (j == 0 || !(a.rows[j - 1] & bit)) ImageDrawRectangle(&im, px, py, 4, 1, WHITE);
                    if (j == 6 || !(a.rows[j + 1] & bit))
                        ImageDrawRectangle(&im, px, py + 4, 4, 1,
                                           k >= 12 ? Color{33, 135, 156, 255} : Color{195, 69, 33, 255});
                }
            x += a.w * 4 + 6;
        }
    };
    print(4, 5, outer, false);
    print(0, 5, outer, false);
    print(3, 4, {102, 57, 69, 255}, false);
    print(0, 4, outer, false);
    print(2, 3, outer, false);
    print(0, 3, outer, false);
    print(0, 0, WHITE, true);
    wordmark = LoadTextureFromImage(im);
    UnloadImage(im);
}
void init() {
    cast = LoadTexture("assets/cast.png");
    landscape = LoadTexture("assets/title.png");
    arena = LoadTexture("assets/arena.png");
    makeLogo();
}
void logo(int y) {
    DrawTexture(wordmark, (W - wordmark.width) / 2, y, WHITE);
}
void titleSky(float t) {
    DrawTexture(landscape, 0, 0, WHITE);
    // A small flock circles the distant snow line.
    for (int i = 0; i < 4; i++) {
        int x = int(std::fmod(t * 10 + 88 + i * 13, 610.f)) - 40;
        int y = 91 + int(std::sin(i + t * .55f) * 5) + i % 3 * 4;
        int wing = std::sin(t * 5 + i) > 0 ? -1 : 1;
        DrawRectangle(x - 1, y, 3, 1, outer);
        for (int dir : {-1, 1}) {
            DrawPixel(x + dir * 2, y + wing, outer);
            DrawPixel(x + dir * 3, y + wing, outer);
        }
    }
    for (int i = 0; i < 19; i++) {
        float f = t * (i % 4 + 4);
        int x = (i * 131 + int(f * 1.53f + std::sin(f * .12f + i) * 10)) % 558 - 23;
        int y = (i * 39 + int(f)) % 322 - 20;
        DrawRectangle(x, y, 3, 2, i % 2 ? Color{255, 172, 149, 255} : Color{255, 211, 132, 255});
        DrawPixel(x + (std::sin(f * .3f) > 0 ? 3 : -1), y - 1, cream);
    }
}
void fruit(int x, int y) {
    DrawCircle(x, y, 6, outer);
    DrawCircle(x, y, 5, Color{233, 91, 40, 255});
    DrawCircle(x - 1, y - 1, 4, Color{255, 166, 40, 255});
    DrawRectangle(x - 3, y - 3, 3, 2, cream);
    DrawRectangle(x, y - 7, 2, 4, Color{109, 56, 51, 255});
    DrawRectangle(x + 2, y - 7, 4, 2, mint);
}
void heart(int x, int y) {
    for (int j = 0; j < 6; j++) {
        int w[] = {4, 6, 6, 5, 4, 3};
        DrawRectangle(x - w[j], y - 4 + j, 2 * w[j], 1, j < 2 ? Color{255, 164, 145, 255} : rose);
    }
    DrawRectangle(x - 2, y + 2, 4, 1, rose);
    DrawRectangle(x - 1, y + 3, 2, 1, rose);
    DrawRectangle(x - 1, y - 4, 2, 2, ink);
    DrawRectangle(x - 4, y - 3, 2, 2, cream);
}
void patch(int x, int y, int id, bool on) {
    Color cs[] = {gold, mint, rose};
    Color c = on ? cs[id] : Color{100, 98, 125, 255};
    for (int i = -7; i <= 7; i++) {
        int r = 7 - std::abs(i);
        DrawRectangle(x - r, y + i, r * 2 + 1, 1, r == 0 ? cream : c);
        if (r >= 2) DrawRectangle(x - r + 2, y + i, 2 * r - 3, 1, ink);
    }
    if (on) sparkle(x, y, 3, c);
}
void arrow(int x, int y, int sign, Color c) {
    for (int i = -4; i <= 4; i++)
        DrawRectangle(x + sign * (2 - std::abs(i)) - 1, y + i, 3, 1, c);
}
void button(int x, int y, int w, int h, const std::string& s, bool selected) {
    panel(x, y, w, h, selected ? gold : ink, selected ? cream : Color{141, 144, 166, 255});
    if (selected) arrow(x + 11, y + h / 2, 1, ink);
    label(s, x + w / 2, y + (h - 10) / 2, 10, selected ? ink : cream, true);
}
} // namespace art
