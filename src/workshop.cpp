#include "workshop.h"

namespace workshop {
namespace {
constexpr Color plum{49, 40, 75, 255}, slate{74, 66, 100, 255}, wood{150, 76, 45, 255},
    oak{225, 148, 74, 255}, aqua{51, 164, 168, 255}, stone{157, 164, 186, 255};
constexpr int count[] = {4, 3, 4, 2, 8}, goal[] = {4, 5, 3, 5, 4};
constexpr int beat[] = {0, 2, 1, 1, 0}, recipe[] = {1, 3, 0}, pairs[] = {0, 1, 2, 3, 2, 0, 3, 1};
constexpr int target[] = {1, 2, 0, 3};
constexpr const char* foods[] = {"Noodles", "Broth", "Apple", "Goat meat"};
constexpr const char* titles[] = {"Baltit  /  Balcony carvings", "Altit  /  Visiting drummers",
                                  "Skardu  /  A bowl of Balay", "Shigar  /  Model wall",
                                  "Khaplu  /  Palace pairs"};
constexpr const char* actions[] = {"Turn", "Play", "Add", "Place", "Flip"};
struct State {
    int kind, cursor, progress, first = -1, second = -1, flash = -1, cue = -1;
    int turns[4] = {0, 0, 3, 0};
    bool fixed[8], active;
    float demo, delay, error, pulse, won;
} s;

struct Card {
    int x, y, w, h;
};
Card card(int i) {
    int columns = std::min(4, count[s.kind]);
    int step = 384 / columns;
    if (s.kind == 4) return {68 + i % 4 * step, 98 + i / 4 * 64, 88, 58};
    return {68 + i * step, 145, step - 8, 78};
}

void play(int i) {
    s.flash = i;
    s.pulse = .26f;
    sound(i == 0 ? Block : i == 1 ? Hit : Pickup);
}

void select(int i) {
    if (s.fixed[i] || i == s.first) return;
    s.error = 0;
    switch (s.kind) {
    case 0:
        s.turns[i] = (s.turns[i] + 1) % 4;
        if (s.turns[i] != target[i]) {
            sound(Move);
            return;
        }
        s.fixed[i] = true;
        break;
    case 1:
        play(i);
        if (beat[s.progress] != i) {
            s.error = .85f;
            return;
        }
        break;
    case 2:
    case 3:
        if (i != (s.kind == 2 ? recipe[s.progress] : s.progress % 2)) {
            s.error = .85f;
            sound(Cancel);
            return;
        }
        s.fixed[i] = s.kind == 2;
        break;
    case 4:
        if (s.first < 0) {
            s.first = i;
            sound(Move);
            return;
        }
        if (pairs[i] != pairs[s.first]) {
            s.second = i;
            s.delay = .78f;
            sound(Cancel);
            return;
        }
        s.fixed[i] = s.fixed[s.first] = true;
        s.first = -1;
        break;
    }
    if (++s.progress == goal[s.kind]) {
        s.won = 1.1f;
        sound(Win);
    } else if (s.kind != 1)
        sound(Good);
}

void box(int x, int y, int w, int h, Color c) {
    DrawRectangle(x, y, w, h, c);
}
void diamond(int x, int y, int n, Color c) {
    for (int j = -n; j <= n; ++j) {
        int r = n - std::abs(j);
        box(x - 2 * r, y + 2 * j, 4 * r + 2, 2, c);
    }
}
void carving(int x, int y, int direction, int scale) {
    int r = 10 * scale;
    box(x - r, y - r, 2 * r, 2 * r, wood);
    box(x - r + 2, y - r + 2, 2 * r - 4, 2 * r - 4, oak);
    diamond(x - 1, y - 1, 4 * scale, wood);
    diamond(x - 1, y - 1, 2 * scale, gold);
    int dx = (direction == 1) - (direction == 3);
    int dy = (direction == 2) - (direction == 0);
    for (int j = 0; j < 4; ++j) {
        int d = (5 + j) * scale, a = (4 - j) * scale;
        box(x + dx * d - (dx ? scale / 2 : a), y + dy * d - (dy ? scale / 2 : a), dx ? scale : a * 2,
            dy ? scale : a * 2, ink);
    }
}
void drum(int x, int y, Color c) {
    box(x - 17, y - 10, 34, 23, ink);
    box(x - 15, y - 7, 30, 18, c);
    for (int j = -10; j <= 10; j += 10)
        diamond(x + j - 1, y + 1, 2, cream);
    box(x - 19, y - 11, 38, 5, oak);
    box(x - 16, y - 14, 32, 6, cream);
    box(x - 17, y + 10, 34, 3, gold);
}
void food(int x, int y, int i) {
    if (i == 2) {
        box(x - 2, y - 15, 4, 9, wood);
        box(x + 2, y - 15, 9, 4, mint);
        box(x - 11, y - 7, 22, 18, rose);
        box(x - 14, y - 4, 28, 11, rose);
        box(x - 8, y - 4, 4, 5, cream);
        return;
    }
    box(x - 17, y, 34, 9, aqua);
    box(x - 12, y + 9, 24, 4, mint);
    box(x - 20, y - 3, 40, 5, cream);
    box(x - 16, y - 4, 32, 4, gold);
    if (i == 0)
        for (int j = -12; j <= 12; j += 6) {
            box(x + j, y - 10, 3, 12, cream);
            box(x + j, y - 11, 6, 3, gold);
        }
    if (i == 3)
        for (int j = -1; j <= 1; ++j) {
            int h = j ? 9 : 14;
            box(x + j * 10 - 5, y - h, 10, h - 2, wood);
            box(x + j * 10 - 4, y - h, 8, 5, rose);
        }
}
void layer(int x, int y, int i) {
    box(x - 39, y - 5, 78, 11, ink);
    if (i % 2) {
        box(x - 38, y - 4, 76, 9, wood);
        box(x - 38, y - 4, 76, 3, oak);
        box(x - 28, y + 1, 18, 1, oak);
        box(x + 9, y, 23, 1, oak);
    } else
        for (int j = 0; j < 3; j++) {
            box(x - 37 + j * 25, y - 4, 24, 9, stone);
            box(x - 36 + j * 25, y - 4, 21, 2, cream);
            box(x - 20 + j * 25, y + 1, 6, 3, slate);
        }
}
} // namespace

void start(int kind) {
    s = State{};
    s.kind = std::clamp(kind, 0, 4);
    s.active = true;
    if (s.kind == 1) s.demo = 3.3f;
}

int update(float dt, const Input& in) {
    if (!s.active) return 0;
    if (in.back || (in.tap && inside(in, 396, 8, 76, 36))) {
        s.active = false;
        return -1;
    }
    if (s.won > 0) {
        if ((s.won -= dt) > 0) return 0;
        s.active = false;
        return 1;
    }
    s.error -= dt;
    s.pulse -= dt;
    if (s.demo > 0) {
        s.demo -= dt;
        int cue = int((3.3f - s.demo) / .6f);
        if (cue < 5 && cue != s.cue) play(beat[cue]);
        s.cue = cue;
        return 0;
    }
    if (s.delay > 0) {
        if ((s.delay -= dt) > 0) return 0;
        s.first = s.second = -1;
    }
    int n = count[s.kind];
    int move = in.right - in.left + (in.down - in.up) * (n == 8 ? 4 : 1);
    if (move) {
        s.cursor = (s.cursor + n + move) % n;
        sound(Move);
    }
    if (in.tap) {
        for (int i = 0; i < n; ++i) {
            Card c = card(i);
            if (inside(in, c.x, c.y, c.w, c.h)) {
                s.cursor = i;
                select(i);
                break;
            }
        }
    } else if (in.ok)
        select(s.cursor);
    return 0;
}

void draw(float time) {
    int k = s.kind;
    panel(44, 10, 346, 32);
    label(titles[k], 57, 19, 14, gold);
    label(std::to_string(s.progress) + " / " + std::to_string(goal[k]), 354, 20, 12, mint, true);
    panel(396, 10, 72, 32, plum, cream);
    label("Exit", 432, 20, 12, cream, true);
    panel(52, 62, 408, 201);
    std::string prompt;
    if (k == 0) {
        prompt = "Turn each carving to match the arrow above it.";
        for (int i = 0; i < 4; ++i)
            carving(112 + i * 96, 119, target[i], 1);
    } else if (k == 1) {
        prompt =
            s.demo > 0 ? "Watch the drums light up!" : "Copy the beat from left to right. Take your time.";
        for (int i = 0; i < 5; ++i) {
            int x = 160 + i * 48;
            bool current = i == (s.demo > 0 ? s.cue : s.progress);
            panel(x - 18, 102, 36, 32, i < s.progress ? aqua : plum, current ? gold : slate);
            label(s.demo > 0 && i > s.cue ? "?" : std::to_string(1 + beat[i]), x, 110, 16,
                  current ? gold : cream, true);
        }
    } else if (k == 2) {
        prompt = "Help the cook add each ingredient in order.";
        for (int i = 0; i < 3; i++) {
            int x = 136 + i * 120;
            panel(x - 56, 104, 112, 28, i < s.progress ? aqua : plum, i == s.progress ? gold : slate);
            label(std::to_string(i + 1) + ". " + foods[recipe[i]], x, 112, 12, i == s.progress ? gold : cream,
                  true);
        }
    } else if (k == 3) {
        prompt = "Build from the ground up. Alternate stone and timber.";
        label("MODEL", 155, 111, 10, gold, true);
        label("YOURS", 354, 111, 10, mint, true);
        for (int i = 0; i < 5; ++i) {
            layer(214, 136 - i * 10, i);
            if (i < s.progress)
                layer(298, 136 - i * 10, i);
            else
                box(260, 136 - i * 10, 76, 2, i == s.progress ? gold : slate);
        }
    } else
        prompt = "Help the palace visitors find four matching pairs.";
    label(prompt, 256, 75, 12, cream, true);
    for (int i = 0; i < count[k]; ++i) {
        Card c = card(i);
        int x = c.x + c.w / 2, y = c.y + c.h / 2;
        bool hit = i == s.flash && s.pulse > 0;
        bool focus = i == s.cursor && s.demo <= 0;
        panel(c.x, c.y, c.w, c.h,
              hit          ? aqua
              : s.fixed[i] ? Color{36, 92, 94, 255}
                           : plum,
              focus        ? gold
              : s.fixed[i] ? mint
                           : slate);
        if (focus) box(x - 10, c.y + c.h - 5, 20, 2, gold);
        if (k == 0) carving(x, y, s.turns[i], 2);
        if (k == 1) {
            drum(x, y - 6 - (hit ? 5 : 0), i == 0 ? rose : i == 1 ? aqua : oak);
            label(std::to_string(i + 1), x, y + 14, 14, cream, true);
            if (hit) sparkle(x + 26, y - 18, 5, gold);
        }
        if (k == 2 || k == 3) {
            if (k == 2)
                food(x, y - 8, i);
            else
                layer(x, y - 8, i);
            label(k == 2 ? foods[i] : i ? "Timber" : "Stone", x, y + 13, 12, cream, true);
        }
        if (k == 4) {
            if (!s.fixed[i] && i != s.first && i != s.second) {
                diamond(x, y, 9, aqua);
                diamond(x, y, 6, ink);
                diamond(x, y, 3, gold);
            } else
                switch (pairs[i]) {
                case 0:
                    drum(x, y, rose);
                    break;
                case 1:
                    food(x, y, 0);
                    break;
                case 2:
                    carving(x, y, 0, 2);
                    break;
                case 3:
                    layer(x, y + 5, 0);
                    layer(x, y - 6, 1);
                    break;
                }
        }
        if (s.fixed[i]) sparkle(c.x + c.w - 10, c.y + 10, 3, mint);
    }
    std::string hint = "Arrows: choose    OK: " + std::string(actions[k]) + "    or tap a tile";
    if (s.demo > 0) hint = "Your turn starts after five hits";
    if (s.delay > 0) hint = "Remember these two and try again.";
    if (s.error > 0) hint = k == 3 ? "Check the next layer on the model." : "Try the gold step again.";
    if (s.won > 0) {
        hint = "Workshop complete!";
        for (int i : {-1, 1})
            sparkle(256 + i * 90, 242, 4 + int(std::sin(time * 10) * 2), gold);
    }
    label(hint, 256, 236, 12, s.error > 0 ? rose : mint, true);
}
} // namespace workshop
