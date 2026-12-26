#ifdef TEST_HOOKS
#include <emscripten.h>
#endif
#include "puzzle.h"

namespace puzzle {
namespace {
constexpr Color slate{79, 83, 115, 255}, stone{153, 151, 158, 255}, edge{221, 205, 179, 255},
    blue{42, 154, 235, 255}, ice{154, 245, 255, 255}, night{24, 25, 52, 255};
constexpr Color glass[] = {gold, mint, rose};
constexpr int sequence[] = {0, 2, 1, 2};
constexpr int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
enum Phase { Playing, Watch, Retry, Solved, Done };
struct State {
    int kind = 0, focus = 0, round = 0, step = 0, misses = 0, lit = -1;
    Phase phase = Playing;
    float elapsed = 0, flash = 0, flow = 0;
    bool replay = false, connected = false;
    // Open sides clockwise from north, one bit each.
    int pipe[9] = {10, 5, 6, 3, 10, 9, 3, 5, 10};
    int order[9]{}, entry[9]{}, count = 0;
} s;
int length() {
    return 3 + s.round;
}
void trace() {
    int previous[9];
    std::copy_n(s.order, 9, previous);
    std::fill_n(s.order, 9, -1);
    s.connected = false;
    s.count = 0;
    int i = 0, from = 3, retained = 0;
    while (s.order[i] < 0 && (s.pipe[i] & (1 << from))) {
        if (previous[i] == s.count && retained == s.count) ++retained;
        s.order[i] = s.count++;
        s.entry[i] = from;
        int out = 0;
        while (out == from || !(s.pipe[i] & (1 << out)))
            ++out;
        int x = i % 3 + dx[out], y = i / 3 + dy[out];
        if (x < 0 || x >= 3 || y < 0 || y >= 3) {
            s.connected = i == 8 && out == 1;
            break;
        }
        i = x + y * 3;
        from = (out + 2) % 4;
    }
    s.flow = std::min(s.flow, float(retained));
}
void phase(Phase p) {
    s.phase = p;
    s.elapsed = 0;
}
void watch() {
    phase(Watch);
    s.step = 0;
    s.lit = -1;
    s.flash = 0;
    s.replay = false;
}
void solve() {
    phase(Solved);
    sound(Win);
}
void pipes(const Input& in) {
    int x = s.focus % 3, y = s.focus / 3;
    x = (x + 3 + in.right - in.left) % 3;
    y = (y + 3 + in.down - in.up) % 3;
    int next = x + y * 3;
    bool tap = in.tap && inside(in, 178, 62, 156, 156);
    if (tap) next = (in.x - 178) / 52 + 3 * ((in.y - 62) / 52);
    if (next != s.focus && !tap) sound(Move);
    s.focus = next;
    if (in.ok || tap) {
        int& mask = s.pipe[next];
        mask = ((mask << 1) & 15) | (mask >> 3);
        trace();
        s.flash = .18f;
        sound(Accept);
    }
}
void lamps(const Input& in) {
    if (in.tap && inside(in, 200, 215, 112, 28)) {
        watch();
        return;
    }
    if (s.phase == Retry) {
        if (s.elapsed >= 1 || in.ok) watch();
        return;
    }
    if (s.phase == Watch) {
        if (s.elapsed >= .32f) {
            if (s.step == length()) {
                phase(Playing);
                s.step = 0;
                s.lit = -1;
                return;
            }
            s.lit = sequence[s.step++];
            s.flash = .53f;
            s.elapsed = -.48f;
            sound(Chime);
        }
        return;
    }
    if (in.up || in.down) {
        s.replay = !s.replay;
        sound(Move);
    }
    if (in.left || in.right) {
        s.replay = false;
        s.focus = (s.focus + 3 + in.right - in.left) % 3;
        sound(Move);
    }
    if (in.ok && s.replay) {
        watch();
        return;
    }
    int key = in.ok ? s.focus : -1;
    if (in.tap)
        for (int i = 0; i < 3; i++)
            if (inside(in, 106 + 104 * i, 84, 92, 119)) key = i;
    if (key < 0) return;
    s.replay = false;
    s.focus = s.lit = key;
    s.flash = .28f;
    if (sequence[s.step] != key) {
        ++s.misses;
        phase(Retry);
        sound(Bad);
    } else if (++s.step < length())
        sound(Chime);
    else if (s.round == 0) {
        ++s.round;
        watch();
        s.lit = key;
        s.flash = .28f;
        s.elapsed = -.35f;
        sound(Good);
    } else
        solve();
}
void box(int x, int y, int w, int h, Color c) {
    DrawRectangle(x, y, w, h, c);
}
void corners(int x, int y, int w, int h, Color c) {
    for (int a : {0, 1})
        for (int b : {0, 1}) {
            box(x + a * (w - 10), y + b * (h - 3), 10, 3, c);
            box(x + a * (w - 3), y + b * (h - 10), 3, 10, c);
        }
}
void diamond(int x, int y, int radius, Color color) {
    for (int i = -radius; i <= radius; i += 2) {
        int r = radius - std::abs(i);
        box(x - r, y + i, 2 * r + 2, 2, color);
    }
}
void channel(int x, int y, int dir, int len, int thick, Color color) {
    int a = dx[dir] * len, b = dy[dir] * len;
    box(x + std::min(a, 0) - thick / 2, y + std::min(b, 0) - thick / 2, std::abs(a) + thick,
        std::abs(b) + thick, color);
}
void drawPipes(float t) {
    bool won = s.phase == Solved;
    label("Join the spring to the fields. Tap a stone to turn it.", 256, 42, 10, cream, true);
    for (int i = 0; i < 9; i++) {
        int x = 204 + 52 * (i % 3), y = 88 + 52 * (i / 3);
        box(x - 26, y - 26, 52, 52, night);
        box(x - 25, y - 25, 50, 50, slate);
        box(x - 24, y - 24, 48, 44, edge);
        box(x - 22, y - 21, 44, 41, stone);
        for (int a : {-16, 16})
            for (int b : {-16, 16}) {
                diamond(x + a, y + b, 4, slate);
                box(x + a - 1, y + b - 2, 3, 2, edge);
            }
        for (int w : {20, 16, 12})
            for (int d = 0; d < 4; d++)
                if (s.pipe[i] & (1 << d))
                    channel(x, y, d, 26 - w / 2, w, w == 20 ? edge : w == 16 ? ink : slate);
        if (s.order[i] >= 0)
            for (int d = 0; d < 4; d++)
                if (s.pipe[i] & (1 << d)) {
                    bool enter = d == s.entry[i];
                    float f = std::clamp(2 * (s.flow - s.order[i]) - (enter ? 0 : 1), 0.f, 1.f);
                    if (f <= 0) continue;
                    int a = enter ? 20 : 0;
                    channel(x + a * dx[d], y + a * dy[d], d, int((enter ? -20 : 20) * f), 12, blue);
                    int p = int(t * 32) % 20;
                    if (p < 20 * f) {
                        int k = enter ? 20 - p : p;
                        box(x + k * dx[d] - 2, y + k * dy[d] - 2, 4, 4, ice);
                    }
                }
        if (i == s.focus && !won) corners(x - 26, y - 26, 52, 52, s.flash > 0 ? cream : gold);
    }
    for (int i : {0, 1}) {
        int x = i ? 334 : 100, y = i ? 192 : 88;
        box(x, y - 10, 78, 20, slate);
        box(x, y - 7, 78, 14, night);
        if (!i || won) {
            box(x, y - 6, 78, 12, blue);
            for (int j = 0; j < 3; j++)
                box(x + (int(t * 32) + j * 24) % 72, y - 3 + j * 3, 6, 2, ice);
        }
        label(i ? "FIELDS" : "SPRING", x + 39, y - 28, 10, i ? gold : ice, true);
    }
    // Stepped mountain crests and snow line above the terraces.
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 9; j++)
            box(365 + i * 22 - j * 3, 94 + std::abs(i - 1) * 12 + j * 4, j * 6 + 4, 4, j < 3 ? ice : slate);
    for (int j = 0; j < 3; j++) {
        box(356 + j * 5, 145 + j * 6, 68 - j * 10, 3, won ? mint : stone);
        diamond(96 + j * 23, 182, 6, j < s.count / 3 ? mint : slate);
    }
    label(std::to_string(s.count) + " wet", 118, 150, 10, ice, true);
    label(won ? "Water reaches the fields!" : "Follow the blue water.", 256, 227, 12, won ? mint : cream,
          true);
    label("Arrows: select    Enter / Z: turn    Esc: leave", 256, 251, 10, edge, true);
}
void symbol(int x, int y, int id, Color c) {
    if (id == 0) {
        diamond(x, y, 6, c);
        for (int d = 0; d < 4; d++)
            box(x + dx[d] * 11 - 1, y + dy[d] * 11 - 1, 4, 4, c);
    } else if (id == 1) {
        for (int j = 0; j < 6; j++)
            box(x - 2 * j, y - 7 + 3 * j, 4 + 4 * j, 3, c);
        box(x - 3, y + 4, 10, 4, night);
    } else {
        for (int j : {-5, 3})
            for (int i = -3; i <= 3; i++)
                box(x + 3 * i, y + j + std::abs(i) * 2 - 3, 3, 4, c);
    }
}
void drawLamps(float t) {
    bool won = s.phase == Solved, play = s.phase == Playing;
    label("Round " + std::to_string(s.round + 1) + " / 2", 99, 55, 10, gold, true);
    for (int j = 0; j < length(); j++) {
        int x = 256 + 32 * j - 16 * (length() - 1);
        bool filled = j < s.step;
        bool reveal = filled || (play && s.misses > 0) || won;
        panel(x - 13, 46, 26, 26, night, filled ? mint : slate);
        if (reveal)
            label(std::to_string(sequence[j] + 1), x, 52, 12, filled ? mint : cream, true);
        else
            diamond(x, 58, 2, stone);
        if (play && j == s.step) box(x - 9, 75, 18, 2, gold);
    }
    for (int i = 0; i < 3; i++) {
        int x = 152 + i * 104;
        bool on = won || (i == s.lit && s.flash > 0);
        Color c = glass[i];
        if (on) {
            diamond(x, 137, 54, Fade(c, .16f));
            sparkle(x + 35, 111 + int(3 * std::sin(t * 7)), 4, cream);
            sparkle(x - 36, 151, 3, c);
        }
        if (play && !s.replay && s.focus == i) corners(x - 46, 84, 92, 119, gold);
        diamond(x, 98, 8, gold);
        for (int j = 0; j < 5; j++)
            box(x - 10 - 6 * j, 100 + j * 3, 20 + 12 * j, 3, j == 4 ? gold : slate);
        box(x - 27, 115, 54, 46, stone);
        box(x - 24, 115, 48, 46, ink);
        box(x - 21, 117, 42, 42, on ? cream : c);
        box(x - 17, 121, 34, 34, on ? c : night);
        symbol(x, 138, i, on ? night : c);
        box(x - 30, 161, 60, 4, gold);
        box(x - 25, 165, 50, 9, slate);
        for (int j : {-14, 0, 14})
            diamond(x + j, 169, 2, c);
        box(x - 32, 174, 64, 4, stone);
        label(std::to_string(i + 1), x, 182, 14, on ? cream : c, true);
    }
    if (won)
        label("The peaks answer!", 256, 222, 14, mint, true);
    else {
        panel(200, 215, 112, 28, night, s.replay ? gold : slate);
        label("Replay", 256, 223, 10, s.replay ? gold : cream, true);
    }
    label("Left / Right: select   Enter / Z: light   Down + Z: replay   Esc: leave", 256, 251, 10, edge,
          true);
}
} // namespace

void start(int kind) {
    s = State{};
    s.kind = kind;
    if (kind)
        watch();
    else
        trace();
}
int update(float dt, const Input& in) {
    if (s.phase == Done) return 0;
    s.elapsed += dt;
    s.flash = std::max(0.f, s.flash - dt);
    if (s.phase == Solved) {
        if (s.elapsed < 1.1f) return 0;
        phase(Done);
        return 1;
    }
    if (in.back || (in.tap && inside(in, 432, 14, 40, 30))) {
        phase(Done);
        sound(Cancel);
        return -1;
    }
    if (s.kind)
        lamps(in);
    else {
        if (!s.connected) pipes(in);
        s.flow = std::min(float(s.count), s.flow + dt * 10);
        if (s.connected && s.flow >= s.count) solve();
    }
    return 0;
}
void draw(float time) {
#ifdef TEST_HOOKS
    EM_ASM({ Module.puzzle = $0; }, int(s.phase));
#endif

    box(0, 0, W, H, Fade(ink, .66f));
    panel(36, 10, 440, 268, ink, gold);
    const char* title = "Repair the irrigation channel";
    if (s.kind)
        title = s.phase == Watch    ? "Watch the mountain signals"
                : s.phase == Retry  ? "Try again with a guide"
                : s.phase == Solved ? "Signals restored"
                : s.misses          ? "Follow the numbers"
                                    : "Repeat the signals";
    label(title, 256, 21, 14, gold, true);
    panel(435, 15, 34, 27, night, rose);
    label("X", 452, 21, 12, cream, true);
    if (s.kind)
        drawLamps(time);
    else
        drawPipes(time);
    if (s.phase == Solved)
        for (int i = 0; i < 12; i++)
            sparkle(72 + i * 33, 214 - int(s.elapsed * 90) - i % 3 * 38, 2 + i % 3, i % 2 ? mint : gold);
}
} // namespace puzzle
