// Compile alone with raylib headers. Rendering stubs keep this test headless.
#include "../src/puzzle.cpp"
#include <cassert>
void sound(Sfx) {}
void label(const std::string&, int, int, int, Color, bool) {}
void panel(int, int, int, int, Color, Color) {}
void sparkle(float, float, int, Color) {}
void DrawRectangle(int, int, int, int, Color) {}
Color Fade(Color c, float) {
    return c;
}
bool inside(const Input& i, int x, int y, int w, int h) {
    return i.x >= x && i.x < x + w && i.y >= y && i.y < y + h;
}
int main() {
    using namespace puzzle;
    Input ok{}, right{}, down{}, left{}, back{};
    ok.ok = right.right = down.down = left.left = back.back = true;
    auto tap = [](int x, int y) {
        Input i{};
        i.tap = true;
        i.x = x;
        i.y = y;
        return update(.016f, i);
    };
    auto waitForPlay = [] {
        for (int i = 0; i < 400 && s.phase != Playing; i++) {
            draw(i * .02f);
            assert(!update(.02f, {}));
        }
        assert(s.phase == Playing && !update(60, {}));
    };
    auto finish = [back] {
        draw(0);
        assert(s.phase == Solved && !update(.5f, back));
        assert(update(.7f, {}) == 1 && !update(2, {}));
    };
    for (int kind : {0, 1}) {
        start(kind);
        assert(tap(452, 28) == -1 && !update(1, {}));
        start(kind);
        assert(update(0, back) == -1);
    }
    // All 2^5 * 4^4 distinct boards. Check reachability independently by flood fill.
    int solutions = 0;
    for (int n = 0; n < 8192; n++) {
        start(0);
        int code = n;
        for (int& m : s.pipe) {
            int base = (m == 5 || m == 10) ? 2 : 4;
            for (int j = code % base; j; j--)
                m = (m >> 1) | ((m & 1) << 3);
            code /= base;
        }
        trace();
        bool wet[9] = {bool(s.pipe[0] & 8)};
        for (int k = 0; k < 9; k++)
            for (int i = 0; i < 9; i++)
                if (wet[i]) {
                    if (i % 3 < 2 && (s.pipe[i] & 2) && (s.pipe[i + 1] & 8)) wet[i + 1] = true;
                    if (i % 3 > 0 && (s.pipe[i] & 8) && (s.pipe[i - 1] & 2)) wet[i - 1] = true;
                    if (i < 6 && (s.pipe[i] & 4) && (s.pipe[i + 3] & 1)) wet[i + 3] = true;
                    if (i >= 3 && (s.pipe[i] & 1) && (s.pipe[i - 3] & 4)) wet[i - 3] = true;
                }
        assert(s.connected == (wet[8] && (s.pipe[8] & 2)));
        for (int i = 0; i < 9; i++)
            assert(wet[i] == (s.order[i] >= 0));
        solutions += s.connected;
    }
    assert(solutions > 0);
    start(0);
    for (int i : {1, 2, 3, 7}) {
        assert(!tap(204 + i % 3 * 52, 88 + i / 3 * 52));
        draw(.2f);
    }
    assert(s.connected && s.count == 9 && s.flow < 9);
    update(1, {});
    finish();
    start(0);
    for (auto input : {right, ok, right, ok, right, down, ok, right, down, ok})
        update(.1f, input);
    update(1, {});
    finish();
    start(1);
    waitForPlay();
    tap(256, 138);
    assert(s.phase == Retry && s.misses == 1);
    waitForPlay();
    tap(152, 138);
    tap(256, 229);
    assert(s.phase == Watch && s.step == 0);
    waitForPlay();
    for (int x : {152, 360, 256})
        tap(x, 138);
    assert(s.round == 1);
    waitForPlay();
    for (int x : {152, 360, 256, 360})
        tap(x, 138);
    finish();
    start(1);
    waitForPlay();
    update(0, down);
    update(0, ok);
    assert(s.phase == Watch);
    waitForPlay();
    for (auto input : {ok, left, ok, left, ok})
        update(.1f, input);
    waitForPlay();
    for (auto input : {left, ok, left, ok, left, ok, right, ok})
        update(.1f, input);
    finish();
}
