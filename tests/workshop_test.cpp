#include "../src/workshop.cpp"
#include <cassert>

void sound(Sfx) {}
void label(const std::string&, int, int, int, Color, bool) {}
void panel(int, int, int, int, Color, Color) {}
void sparkle(float, float, int, Color) {}
void DrawRectangle(int, int, int, int, Color) {}
bool inside(const Input& in, int x, int y, int w, int h) {
    return in.x >= x && in.x < x + w && in.y >= y && in.y < y + h;
}

int main() {
    using namespace workshop;
    Input back{}, ok{}, right{}, down{}, exit{};
    back.back = ok.ok = right.right = down.down = exit.tap = true;
    exit.x = 432;
    exit.y = 26;
    for (int k = 0; k < 5; ++k) {
        start(k);
        assert(update(0, back) == -1);
        start(k);
        assert(update(0, exit) == -1);
        for (bool touch : {false, true}) {
            start(k);
            draw(0);
            auto choose = [&](int i) {
                if (touch) {
                    Input tap{};
                    tap.tap = true;
                    tap.x = 64 + (i % 4) * 384 / std::min(4, count[k]) + 192 / std::min(4, count[k]);
                    tap.y = k == 4 ? 127 + 64 * (i / 4) : 184;
                    assert(!update(.01f, tap));
                } else {
                    if (k == 4 && s.cursor / 4 != i / 4) assert(!update(.01f, down));
                    for (int j = 0; j < 8 && s.cursor != i; ++j)
                        assert(!update(.01f, right));
                    assert(s.cursor == i);
                    assert(!update(.01f, ok));
                }
                draw(1);
            };
            if (k == 0) {
                for (int i : {0, 0, 1, 1, 2, 3, 3, 3})
                    choose(i);
            } else if (k == 1) {
                for (int j = 0; j < 32; ++j) {
                    assert(!update(.1f, ok));
                    draw(j * .1f);
                }
                assert(s.progress == 0);
                assert(!update(.25f, {}));
                for (int i : {0, 1, 2, 1, 1, 0})
                    choose(i);
            } else if (k == 2) {
                for (int i : {2, 1, 1, 0, 3, 0})
                    choose(i);
            } else if (k == 3) {
                for (int i : {1, 0, 0, 1, 0, 1, 0})
                    choose(i);
            } else {
                choose(0);
                choose(0);
                choose(1);
                assert(!update(.8f, {}));
                for (int i : {0, 5, 1, 7, 2, 4, 3, 6})
                    choose(i);
            }
            assert(!update(.5f, {}));
            assert(update(.7f, {}) == 1);
            assert(!update(1, {}));
        }
    }
    start(4);
    assert(!update(0, ok) && !update(0, right) && !update(0, ok));
    assert(update(0, exit) == -1);
}
