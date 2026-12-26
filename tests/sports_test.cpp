// Compile standalone with raylib headers, following puzzle_test.cpp.
#include "../src/sports.cpp"
#include <cassert>
void sound(Sfx) {}
void label(const std::string&, int, int, int, Color, bool) {}
void panel(int, int, int, int, Color, Color) {}
void sparkle(float, float, int, Color) {}
void sprite(int, int, float, float, float, bool, Color) {}
void shadow(float, float, float) {}
void DrawRectangle(int, int, int, int, Color) {}
Color Fade(Color c, float) {
    return c;
}
bool inside(const Input& i, int x, int y, int w, int h) {
    return i.x >= x && i.x < x + w && i.y >= y && i.y < y + h;
}
int main() {
    using namespace sports;
    for (int k = 0; k < 4; ++k)
        for (bool touch : {false, true}) {
            start(k);
            Input exit{};
            exit.back = !touch;
            exit.tap = touch;
            exit.x = 470;
            exit.y = 20;
            assert(update(.01f, exit) == -1 && update(1, {}) == 0);
            start(k);
            float dt = touch ? 1.f / 30 : 1.f / 60;
            int result = 0, tapped = -1;
            for (int f = 0; f < 1800 && !result; ++f) {
                draw(f * dt);
                Input i{};
                if (k == 0 || k == 3) {
                    if (s.attempt && touch && tapped != s.attempt) {
                        i.tap = true;
                        i.x = k == 0 ? 300 : target();
                        i.y = k == 0 ? target() : 200;
                        tapped = s.attempt;
                    } else if (s.attempt && !touch && std::abs(s.pos - target()) > 6) {
                        (k == 0 ? i.dy : i.dx) = s.pos < target() ? 1 : -1;
                    }
                } else if (!s.flight && !s.flash) {
                    bool on = k == 1 ? std::abs(balance()) < .32f : std::abs(aim() - target()) < 28;
                    bool miss = k == 1 ? std::abs(balance()) > .85f : std::abs(aim() - target()) > 90;
                    if (s.attempt ? on : miss) {
                        i.tap = touch;
                        i.ok = !touch;
                        i.x = 256;
                        i.y = 200;
                    }
                }
                result = update(dt, i);
            }
            assert(result == 1 && s.attempt > goals[k] && !update(1, {}));
        }
}
