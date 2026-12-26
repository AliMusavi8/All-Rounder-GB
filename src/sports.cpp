#include "sports.h"
#ifdef TEST_HOOKS
#include <emscripten.h>
#endif

namespace sports {
namespace {
constexpr Color deep{25, 111, 144, 255}, ice{165, 209, 232, 255}, wood{165, 81, 49, 255};
constexpr int goals[] = {5, 7, 3, 6};
struct State {
    int kind = 0, score = 0, attempt = 0;
    float age = 0, pos = 0, dest = 0, travel = 0, flash = 0, flight = 0, shot = 0;
    bool hit = false, done = false;
} s;

int target() {
    constexpr int stars[] = {134, 213, 170, 125, 208, 153};
    constexpr int gates[] = {160, 302, 390, 231, 116, 310, 203};
    constexpr int posts[] = {256, 154, 354};
    int index = s.attempt - (s.score == goals[s.kind]);
    if (s.kind == 0) return stars[index % 6];
    if (s.kind == 2) return posts[std::min(s.score, 2)];
    return gates[index % 7];
}
float aim() {
    return 256 + 166 * std::sin(s.age * (1.55f + .08f * s.score));
}
float balance() {
    return std::sin(s.age * 2.8f + .55f);
}
void judge(bool hit) {
    s.hit = hit;
    s.flash = .55f;
    ++s.attempt;
    if (hit) ++s.score;
    sound(!hit ? Block : s.score == goals[s.kind] ? Win : Good);
}
void box(int x, int y, int w, int h, Color c) {
    DrawRectangle(x, y, w, h, c);
}
void flag(int x, int y, Color c, int dir) {
    box(x - 1, y - 27, 3, 28, ink);
    for (int j = 0; j < 5; ++j) {
        int w = 14 - j * 2;
        box(x + (dir > 0 ? 1 : -w), y - 27 + j * 2, w, 2, c);
    }
}
void boat(float t) {
    for (int i = 0; i < 32; ++i) {
        int x = 540 - (73 * i + int(t * (35 + i % 5 * 9))) % 560, y = 103 + i * 31 % 146;
        box(x, y, 5 + i % 10, 1, Fade(mint, .65f));
        box(x + 8, y + 2, 3, 1, Fade(cream, .55f));
    }
    int x = 480 - int(s.travel), y = target();
    shadow(x, y + 9, 12);
    sparkle(x, y + int(3 * std::sin(t * 5)), 11, gold);
    sparkle(x, y, 5, cream);
    y = int(s.pos + 2 * std::sin(t * 4));
    shadow(102, y + 7, 39);
    for (int j = 0; j < 3; ++j)
        box(33 + j * 8 - int(t * 30) % 9, y + j * 4, 14 + j * 3, 1, mint);
    sprite(19, int(t * 3) % 2, 102, y + 3, .86f);
    sprite(18, 4, 102, y + 14, 1.42f);
    int stroke = int(t * 7) % 6;
    sprite(19, 4 + std::abs(stroke - 3), 111, y + 16, .86f);
}
int deck(int x) {
    return 138 + int((46 + 6 * balance()) * std::sin((x - 39) * 3.14159f / 434));
}
void bridge(float t) {
    for (int i = 0; i < 18; ++i)
        box((i * 83 + int(t * 75)) % 530 - 18, 225 + i * 13 % 26, 10, 1, Fade(mint, .55f));
    for (int x : {21, 491})
        sprite(18, 7, x, 155, 1.2f);
    for (int x = 24; x < 489; x += 3) {
        int y = deck(x);
        box(x, y - 41, 3, 4, ink);
        box(x, y - 40, 3, 1, x % 6 ? cream : gold);
        box(x, y + 5, 3, 4, ink);
        if (!(x % 24)) {
            box(x, y - 41, 3, 46, ink);
            box(x + 1, y - 40, 1, 42, gold);
            box(x - 1, y - 39, 5, 3, wood);
            box(x - 1, y - 38, 5, 1, cream);
        }
        if (!(x % 12)) {
            box(x, y - 1, 12, 8, ink);
            box(x, y, 11, 6, wood);
            box(x, y, 11, 2, gold);
            box(x + 1, y, 7, 1, cream);
            box(x + 2 + x / 12 % 3, y + 3, 5, 1, Fade(ink, .4f));
            box(x + 1, y + 2, 1, 2, ink);
            box(x + 9, y + 2, 1, 2, ink);
        }
    }
    flag(459, deck(459), mint, 1);
    float p = s.score - (s.hit ? std::max(0.f, (s.flash - .25f) / .3f) : 0);
    int x = 46 + int(p * 60);
    sprite(0, int(t * 4) % 2, x, deck(x) - int(15 * std::abs(std::sin(p * 3.14159f))), .83f);
    panel(146, 207, 220, 32, ink, cream);
    box(156, 219, 200, 8, wood);
    box(198, 219, 116, 8, mint);
    box(253 + int(99 * balance()), 214, 6, 18, gold);
}
void polo(float t) {
    int g = target();
    box(0, 126, W, 2, cream);
    box(g - 51, 123, 103, 6, mint);
    for (int d : {-1, 1}) {
        int x = g + d * 53;
        flag(x, 110, rose, d);
        box(x - 2, 94, 5, 35, cream);
        box(x - 2, 104, 5, 7, rose);
    }
    float a = s.flight > 0 ? s.shot : aim();
    for (int j = 1; j <= 12; ++j)
        box(256 + (a - 256) * j / 12, 222 - 8 * j, 3, 3, cream);
    sparkle(a, 126, 8, gold);
    int y = 208 + int(2 * std::sin(t * 5));
    shadow(204, 228, 39);
    sprite(18, int(t * 5) % 4, 204, y + 25, 1.5f);
    sprite(19, int(t * 3) % 2, 197, y - 4, .9f);
    sprite(18, s.flight > 0 ? 6 : 5, 231, y + (s.flight > 0 ? 7 : 22), 1.f);
    float p = s.flight > 0 ? 1 - s.flight / .54f : 0;
    int x = 256 + (a - 256) * p, by = 222 - 96 * p;
    shadow(x, by + 4, 7);
    by -= int(35 * std::sin(p * 3.14159f));
    box(x - 5, by - 5, 11, 11, ink);
    box(x - 4, by - 4, 9, 9, WHITE);
}
void ski(float t) {
    for (int i = 0; i < 24; ++i)
        box(i * 71 % 512, 249 - (i * 37 + int(t * 72)) % 140, 1, 3, Fade(WHITE, .7f));
    int y = 245 - int(s.travel), x = target();
    box(x - 48, y, 96, 4, ice);
    flag(x - 49, y, rose, -1);
    flag(x + 49, y, deep, 1);
    x = int(s.pos);
    shadow(x, 154, 18);
    sprite(19, 2 + int(t * 4) % 2, x, 166, .94f, s.dest < s.pos);
}
} // namespace

void start(int kind) {
    s = {};
    s.kind = kind;
    s.pos = s.dest = kind == 0 ? 173 : 256;
}
int update(float dt, const Input& in) {
    if (s.done) return 0;
    s.flash = std::max(0.f, s.flash - dt);
    if (s.score == goals[s.kind]) {
        if (s.flash > 0) return 0;
        s.done = true;
        return 1;
    }
    if (in.back || (in.tap && inside(in, 444, 6, 62, 32))) {
        s.done = true;
        sound(Cancel);
        return -1;
    }
    s.age += dt;
    bool action = in.ok || in.jump || in.tap;
    if (s.kind == 1) {
        if (action && s.flash <= .25f) judge(std::abs(balance()) <= .58f);
    } else if (s.kind == 2) {
        if (s.flight > 0) {
            s.flight = std::max(0.f, s.flight - dt);
            if (!s.flight) judge(std::abs(s.shot - target()) <= 51);
        } else if (action) {
            s.shot = aim();
            s.flight = .54f;
            sound(Hit);
        }
    } else {
        bool water = s.kind == 0;
        float axis = water ? in.dy : in.dx;
        int key = water ? in.down - in.up : in.right - in.left;
        float speed = water ? 160 : 330;
        if (in.tap)
            s.dest = water ? in.y : in.x;
        else if (key)
            s.dest = s.pos + key * (water ? 32 : 68);
        else if (axis)
            s.dest = s.pos + axis * speed * dt;
        s.dest = std::clamp(s.dest, water ? 120.f : 70.f, water ? 228.f : 442.f);
        s.pos += std::clamp(s.dest - s.pos, -speed * dt, speed * dt);
        s.travel += dt * (water ? 232 : 67);
        if (s.travel >= (water ? 378 : 90)) {
            judge(std::abs(s.pos - target()) <= (water ? 24 : 48));
            if (s.score < goals[s.kind]) s.travel = 0;
        }
    }
    return 0;
}
void draw(float time) {
#ifdef TEST_HOOKS
    EM_ASM(
        { Module.sports = ([ $0, $1, $2, $3, $4, $5, $6 ]); }, s.kind, s.score, target(), s.pos, balance(),
        aim(), s.flight);
#endif
    switch (s.kind) {
    case 0:
        boat(time);
        break;
    case 1:
        bridge(time);
        break;
    case 2:
        polo(time);
        break;
    case 3:
        ski(time);
        break;
    }
    constexpr const char* names[] = {"Lake stars", "Bridge steps", "Polo goals", "Slalom gates"};
    constexpr const char* tips[] = {
        "Up / Down or tap the water to catch stars", "Tap or press Space in the green to step",
        "Tap or press Space when the star is between posts", "Left / Right or tap to ski between flags"};
    panel(6, 6, 165, 30, ink, gold);
    label(names[s.kind], 16, 15, 11);
    label(std::to_string(s.score) + " / " + std::to_string(goals[s.kind]), 141, 15, 11, mint, true);
    panel(444, 6, 62, 32, ink, rose);
    label("Exit", 475, 16, 11, cream, true);
    panel(5, 254, 502, 30, ink, cream);
    label(tips[s.kind], 256, 263, 11, cream, true);
    if (s.flash > 0) {
        panel(193, 44, 126, 27, ink, s.hit ? mint : rose);
        label(s.score == goals[s.kind] ? "Complete!"
              : s.hit                  ? "Nice!"
                                       : "Try again",
              256, 52, 11, s.hit ? mint : rose, true);
        if (s.hit)
            for (int i = 0; i < 8; ++i)
                sparkle(177 + i * 23, 43 - int(35 * (.55f - s.flash)) - i % 3 * 6, 3, gold);
    }
}
} // namespace sports
