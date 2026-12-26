// Standalone state-machine tests. Compile this file alone with the raylib include path.
#include "../src/battle.cpp"
#include <cassert>
void sound(Sfx) {}
bool inside(const Input& i, int x, int y, int w, int h) {
    return i.x >= x && i.x < x + w && i.y >= y && i.y < y + h;
}
void label(const std::string&, int, int, int, Color, bool) {}
int width(const std::string&, int) {
    return 0;
}
void panel(int, int, int, int, Color, Color) {}
int lastRow;
void sprite(int row, int, float, float, float, bool, Color) {
    lastRow = row;
}
void shadow(float, float, float) {}
void sparkle(float, float, int, Color) {}
void DrawRectangle(int, int, int, int, Color) {}
void DrawCircle(int, int, float, Color) {}
void DrawRing(Vector2, float, float, float, float, int, Color) {}
Color Fade(Color c, float) {
    return c;
}

int main() {
    using namespace battle;
    Input ok{}, back{}, tap{};
    ok.ok = true;
    back.back = true;
    tap.tap = true;
    for (int foe = 0; foe < 8; foe++)
        for (bool timed : {false, true}) {
            Party p{28 + 5 * foe, 28 + 5 * foe, 3, foe + 1, 7};
            if (foe >= 4) p = Party{28, 28, 0, 1, 7};
            int level = p.level;
            start(foe, p);
            assert(b.foe == foe);
            int result = 0;
            for (int i = 0; i < 120 && !result; i++) {
                draw(p);
                assert(lastRow == 6 + foe % 4);
                if (b.stage == Menu) {
                    Action a = p.hp <= 13 && p.fruit ? Fruit : b.charge == 3 ? Team : Strike;
                    tap.x = buttonX(a) + 10;
                    tap.y = 226;
                    update(0, tap, p);
                } else if (timed && (b.stage == Swing || b.stage == Incoming))
                    update(b.duration * target, ok, p);
                else
                    result = update(b.duration + .01f, {}, p);
            }
            assert(result == 1 && p.hp > 0 && p.xp == 7 && p.level == level);
            assert(!timed || p.hp == p.maxHp);
            assert(foe != 3 || b.enraged);
        }
    const char* signatures[] = {"Spire fall", "Mirror echo", "Sand flurry", "Summit crush"};
    const int hits[] = {1, 2, 3, 1};
    Party p;
    for (int i = 0; i < 4; ++i) {
        start(4 + i, p);
        int base = b.hp;
        b.turn = i == 1 ? 0 : 1;
        enemyTurn();
        assert(b.move.name == std::string(signatures[i]) && b.move.hits == hits[i]);
        Party veteran{43, 43, 3, 4};
        start(4 + i, veteran);
        assert(b.hp == b.maxHp && b.hp > base && b.turn == 0);
    }
    start(0, p);
    update(0, back, p);
    update(0, back, p);
    assert(b.stage == Menu);
    Input right{};
    right.right = true;
    update(0, right, p);
    update(0, ok, p);
    update(1, {}, p);
    update(2, {}, p);
    assert(p.hp == 26 && b.charge == 2);
    update(1, {}, p);
    update(0, back, p);
    update(0, ok, p);
    assert(update(1, {}, p) == 2);
    p.hp = 1;
    start(0, p);
    update(0, ok, p);
    for (int i = 0; i < 4; i++)
        update(2, {}, p);
    assert(update(2, {}, p) == -1 && p.hp == 0);
}
