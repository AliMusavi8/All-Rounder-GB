#ifdef TEST_HOOKS
#include <emscripten.h>
#endif
#include "battle.h"

namespace battle {
namespace {
using std::string;
using std::to_string;
struct Foe {
    const char* name;
    int hp, power;
};
constexpr Foe foes[] = {{"Shale Imp", 26, 5},   {"River Wisp", 39, 6},   {"Frost Owl", 54, 8},
                        {"Snow Warden", 94, 9}, {"Pinnacle Imp", 28, 4}, {"Mirror Wisp", 31, 5},
                        {"Dune Owl", 35, 5},    {"Pass Sentinel", 39, 6}};
constexpr Color tourTints[] = {
    {255, 178, 139, 255}, {131, 255, 238, 255}, {255, 218, 119, 255}, {177, 205, 255, 255}};
enum Action { Strike, Guard, Fruit, Team, Leave };
enum Stage { Menu, Confirm, Swing, Recover, Prepare, Incoming, Recoil, Awaken, End };
struct Pattern {
    const char* name;
    float duration;
    int hits, damage;
};
struct Battle {
    Stage stage = Menu;
    int foe = 0, hp = 0, maxHp = 0, charge = 0, turn = 0, hit = 0, result = 0;
    Action action = Strike;
    bool enraged = false, guarding = false, hurt = false;
    float inputTime = -1;
    float clock = 0, time = 0, duration = 0;
    Pattern move{};
    string message;
    Color color = cream;
} b;
constexpr float target = .78f;
constexpr Color navy = {38, 35, 66, 250}, slate = {91, 94, 132, 255};
float progress() {
    return b.duration > 0 ? std::min(1.f, b.time / b.duration) : 0.f;
}
float ease(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
void stage(Stage next, float duration = 0) {
    b.stage = next;
    b.inputTime = -1;
    b.time = 0;
    b.duration = duration;
}
void announce(string text, Color color = cream) {
    b.message = text;
    b.color = color;
}
void charge(int amount) {
    b.charge = std::min(3, b.charge + amount);
}
Pattern pattern() {
    const int d = foes[b.foe].power;
    switch (b.foe) {
    case 0:
        return b.turn % 3 == 2 ? Pattern{"Boulder drop", 1.65f, 1, d + 2} : Pattern{"Rock toss", 1.36f, 1, d};
    case 1:
        return b.turn % 2 ? Pattern{"Twin ripple", 1.18f, 2, 4} : Pattern{"Rising tide", 1.55f, 1, d};
    case 2:
        return b.turn % 3 == 1 ? Pattern{"Ice feathers", 1.08f, 2, 5}
                               : Pattern{"Frost dive", b.turn % 3 ? 1.12f : 1.6f, 1, d};
    case 4:
        return b.turn % 2 ? Pattern{"Spire fall", 1.85f, 1, 7} : Pattern{"Pebble toss", 1.28f, 1, d};
    case 5:
        return b.turn % 2 ? Pattern{"Lake pulse", 1.38f, 1, d} : Pattern{"Mirror echo", 1.48f, 2, 3};
    case 6:
        return b.turn % 3 == 1 ? Pattern{"Sand flurry", 1.16f, 3, 2}
                               : Pattern{"Dune dive", b.turn % 3 ? 1.2f : 1.65f, 1, d};
    case 7:
        return b.turn % 2 ? Pattern{"Summit crush", 1.92f, 1, 9} : Pattern{"Gate sweep", 1.32f, 2, d / 2};
    default:
        if (b.enraged)
            return b.turn % 2 ? Pattern{"Avalanche", 1.42f, 1, 13} : Pattern{"Whiteout", 1.11f, 3, 4};
        return b.turn % 2 ? Pattern{"Twin peaks", 1.24f, 2, 5} : Pattern{"Glacier fist", 1.54f, 1, d};
    }
}
void incoming() {
    stage(Incoming, b.move.duration * (b.hit ? .90f : 1.f));
    sound(Hop);
}
void enemyTurn() {
    b.move = pattern();
    b.hit = 0;
    incoming();
}
void finish(int result) {
    b.result = result;
    stage(End, result == 2 ? .35f : .88f);
    sound(result == 1 ? Win : result == 2 ? Cancel : Bad);
}
void choose(Party& p) {
    b.guarding = false;
    switch (b.action) {
    case Leave:
        stage(Confirm);
        sound(Move);
        return;
    case Fruit:
        if (!p.fruit || p.hp >= p.maxHp) {
            sound(Cancel);
            return;
        }
        {
            int heal = std::min(p.maxHp - p.hp, (p.maxHp + 1) / 2);
            p.hp += heal;
            --p.fruit;
            announce("+" + to_string(heal) + " HP", mint);
            sound(Heal);
        }
        break;
    case Guard:
        b.guarding = true;
        charge(2);
        announce("Guard up", mint);
        sound(Block);
        break;
    case Team:
        if (b.charge < 3) {
            sound(Cancel);
            return;
        }
        b.charge = 0;
        [[fallthrough]];
    case Strike:
        stage(Swing, b.action == Team ? 1.36f : 1.22f);
        sound(Accept);
        return;
    }
    stage(Prepare, .63f);
}
void resolve(Party& p) {
    bool pressed = b.inputTime >= 0;
    float error = std::abs(b.inputTime - target);
    int grade = !pressed || error > .155f ? 0 : error <= .065f ? 2 : 1;
    bool attack = b.stage == Swing;
    string note = grade == 2 ? "Perfect! "
                  : grade    ? (attack ? "Nice! " : "Blocked! ")
                  : pressed  ? (b.inputTime < target ? "Early  " : "Late  ")
                             : "";
    int damage;
    if (attack) {
        bool team = b.action == Team;
        damage = (team ? 15 + 3 * p.level : 5 + 2 * p.level) + grade * (team ? 4 : 2);
        if (!team) charge(1);
        b.hp = std::max(0, b.hp - damage);
        stage(Recover, .59f);
    } else {
        damage = b.move.damage;
        if (b.guarding) damage = (damage + 2) / 3;
        if (grade == 2)
            damage = 0;
        else if (grade)
            damage /= 2;
        if (grade && b.hit == 0) charge(1);
        b.hurt = damage > 0;
        p.hp = std::max(0, p.hp - damage);
        stage(Recoil, .54f);
    }
    announce(note + (damage ? "-" + to_string(damage) : "Safe"), grade ? mint : attack ? gold : rose);
    sound(grade ? (attack ? Good : Block) : Hit);
}
void menu() {
    stage(Menu);
    b.action = Strike;
    b.guarding = false;
}
constexpr int buttonX(int i) {
    return 14 + i * 97;
}
string hint(const Party& p) {
    switch (b.action) {
    case Guard:
        return "Take 1/3 damage this turn. Gain 2 charges.";
    case Fruit:
        return !p.fruit          ? "No fruit left."
               : p.hp == p.maxHp ? "HP already full."
                                 : "Restore " + to_string((p.maxHp + 1) / 2) + " HP. Uses one fruit.";
    case Team:
        return b.charge == 3 ? "Team up with Pip for a powerful ram!"
                             : "Need 3 charges. Strike, guard or block to fill.";
    case Leave:
        return "Retreat from this fight.";
    default:
        return "Hit for " + to_string(5 + 2 * p.level) + " or more. Gain 1 charge.";
    }
}
void bar(int x, int y, int w, int hp, int max, Color c) {
    DrawRectangle(x, y, w, 6, ink);
    if (hp) DrawRectangle(x + 1, y + 1, std::max(1, (w - 2) * hp / max), 4, c);
}
void hud(const Party& p) {
    panel(8, 7, 205, 44, navy, slate);
    label("Leo  Lv " + to_string(p.level), 17, 13, 10, gold);
    label(to_string(p.hp) + " / " + to_string(p.maxHp) + " HP", 154, 13, 10, cream, true);
    bar(17, 27, 186, p.hp, p.maxHp, p.hp * 3 <= p.maxHp ? rose : mint);
    label("Pip", 17, 36);
    for (int i = 0; i < 3; i++)
        DrawRectangle(44 + i * 16, 38, 13, 6, i < b.charge ? gold : slate);
    label(b.charge == 3 ? "READY" : "", 98, 36, 10, gold);
    label("Fruit " + to_string(p.fruit), 154, 36, 10, mint);
    panel(299, 7, 205, 35, navy, b.enraged ? rose : slate);
    label(foes[b.foe].name, 308, 13, 10, b.enraged ? rose : cream);
    label(to_string(b.hp) + " / " + to_string(b.maxHp), 454, 13, 10, gold, true);
    bar(308, 28, 186, b.hp, b.maxHp, rose);
    if (b.foe >= 4 && b.stage == Menu) {
        Pattern next = pattern();
        panel(299, 44, 205, 20, navy, tourTints[b.foe - 4]);
        label(string("Next: ") + next.name + "  " + to_string(next.hits) + " x " + to_string(next.damage),
              401, 49, 10, cream, true);
    }
    if (b.foe == 3) {
        panel(219, 10, 74, 24, ink, b.enraged ? rose : gold);
        label(b.enraged ? "PHASE II" : "PHASE I", 256, 17, 10, cream, true);
    }
}
void commands(const Party& p) {
    panel(7, 211, 498, 72, navy, slate);
    if (b.stage == Menu) {
        string names[] = {"Strike", "Guard", "Fruit " + to_string(p.fruit),
                          "Pip " + to_string(b.charge) + "/3", "Flee"};
        for (int i = 0; i < 5; i++) {
            bool active = i == b.action;
            bool disabled = (i == Team && b.charge < 3) || (i == Fruit && (!p.fruit || p.hp == p.maxHp));
            int x = buttonX(i);
            panel(x, 218, 93, 26, active ? gold : ink, active ? cream : slate);
            label(names[i], x + 46, 226, 10, active ? ink : disabled ? slate : cream, true);
        }
        label(hint(p), 256, 249, 10, cream, true);
        label("Left / Right    Z / Enter select    Tap a command", 256, 265, 10, mint, true);
    } else if (b.stage == Confirm) {
        label("Leave this fight?", 256, 221, 12, cream, true);
        panel(92, 243, 156, 30, ink, rose);
        panel(264, 243, 156, 30, ink, mint);
        label("Z / Enter   Flee", 170, 253, 10, rose, true);
        label("X / Esc   Stay", 342, 253, 10, mint, true);
    } else if (b.stage == Swing || b.stage == Incoming) {
        bool attack = b.stage == Swing;
        string title = attack ? (b.action == Team ? "Pip rush" : "Strike") : b.move.name;
        if (!attack && b.move.hits > 1) title += "   " + to_string(b.hit + 1) + "/" + to_string(b.move.hits);
        label(title + "   /   " +
                  (attack       ? "HIT"
                   : b.guarding ? "GUARD + BLOCK"
                                : "BLOCK"),
              256, 218, 12, attack ? gold : mint, true);
        DrawRectangle(65, 240, 382, 13, ink);
        DrawRectangle(67, 242, 378, 9, slate);
        DrawRectangle(303, 242, 117, 9, mint);
        DrawRectangle(337, 242, 49, 9, gold);
        int x = 67 + int(378 * (b.inputTime >= 0 ? b.inputTime : progress()));
        DrawRectangle(x - 3, 236, 7, 21, ink);
        DrawRectangle(x - 1, 236, 3, 21, WHITE);
        label(b.inputTime >= 0 ? (b.inputTime < target - .155f   ? "Early!"
                                  : b.inputTime > target + .155f ? "Late!"
                                                                 : "Ready!")
                               : "Z or tap in green   *   Gold is perfect",
              256, 263, 10, cream, true);
    } else {
        string text = b.stage == End      ? (b.result == 1   ? "Victory!"
                                             : b.result == 2 ? "Retreated"
                                                             : "Defeated")
                      : b.stage == Awaken ? "The Warden calls a blizzard!"
                                          : b.message;
        label(text, 256, 239, 16, b.stage == End ? gold : b.color, true);
    }
}
void actors() {
    float t = progress(), pulse = std::sin(b.clock * 4);
    bool swing = b.stage == Swing, recover = b.stage == Recover;
    bool incomingNow = b.stage == Incoming, recoil = b.stage == Recoil;
    bool team = b.action == Team;
    float reach = swing ? ease(t / target) : recover ? 1 - ease((t - .18f) / .82f) : 0;
    float rush = incomingNow ? ease((t - .22f) / .56f) : recoil ? 1 - ease(t) : 0;
    int row = b.foe % 4;
    bool ranged = row < 2 || (b.move.hits > 1);
    float hurt = (recover || recoil) ? (1 - t) * std::sin(t * 28) * 6 : 0;
    float nx = 116 + 204 * reach - (recoil ? hurt : 0), px = 60 + 216 * reach * team;
    float ex = 392 - (ranged ? 18 : 205) * rush + (recover ? hurt : 0);
    float jump = std::sin(reach * PI);
    float fade = b.stage == End ? ease(t) : 0;
    if (b.result == 2) {
        nx -= 170 * fade;
        px -= 170 * fade;
    }
    int idle = int(b.clock * 3) % 2;
    shadow(nx, 187, 28);
    shadow(px, 193, 20);
    if (b.result != 1 || fade < .6f) shadow(ex, 184, row == 3 ? 41 : 28);
    sprite(2, team && reach > .8f ? 6 : idle, px, 193 - 36 * jump * team, 1.7f);
    int frame = recoil && b.hurt ? 7 : reach > .8f ? 6 : reach > 0 ? 2 + int(b.clock * 14) % 4 : idle;
    sprite(0, b.result == -1 ? 7 : frame, nx, 187 - 24 * jump, 1.8f);
    float hover = row == 1 || row == 2 ? 10 + 4 * pulse : 0;
    float feet = 184 - hover - std::sin(rush * PI) * 28;
    Color tint = b.foe >= 4 ? tourTints[b.foe - 4] : b.enraged ? Color{255, 199, 210, 255} : WHITE;
    float opacity = b.result == 1 ? 1 - fade : 1;
    if (b.foe >= 4) {
        for (int i = 0; i < 10; ++i) {
            float phase = std::fmod(b.clock * .65f + i * .1f, 1.f);
            float offset = (i * 37 % 91) - 45;
            Color glow = Fade(tint, opacity * std::sin(phase * PI));
            switch (b.foe) {
            case 4: // Rising shards
                DrawRectangle(int(ex + offset), int(feet - 75 * phase), 3, 7, glow);
                break;
            case 5: // Reflected lights
                sparkle(ex + 44 * std::cos(phase * 2 * PI), feet - 30 + 12 * std::sin(phase * 4 * PI), 3,
                        glow);
                break;
            case 6: // Windblown sand
                DrawRectangle(int(ex + 55 - 110 * phase), int(feet - 28 + offset * .6f + pulse * 4), 6, 2,
                              glow);
                break;
            case 7: // Drifting snow
                sparkle(ex + offset + pulse * 6, feet - 84 + 84 * phase, 2, glow);
                break;
            }
        }
    }
    sprite(6 + row,
           recover       ? 7
           : rush > .75f ? 6
                         : idle,
           ex, feet, row == 3 ? 1.92f : 1.8f, true, Fade(tint, opacity));
    if (ranged && incomingNow) {
        float x = ex - 30 - (ex - 176) * rush, y = 146 - 46 * std::sin(rush * PI);
        DrawCircle(int(x), int(y), 9, ink);
        DrawCircle(int(x), int(y), 7, b.foe >= 4 ? tint : b.foe == 0 ? gold : mint);
        sparkle(x - 2, y - 2, 4, cream);
    }
    if (b.guarding && !b.result) DrawRing({nx, 150}, 41, 44, -55, 55, 18, mint);
    if (recover || recoil || b.stage == Prepare || b.stage == Awaken) {
        float x = recover ? ex - 28 : b.stage == Awaken ? ex : nx + 18;
        for (int i = 0; i < 9; i++) {
            float a = i * 2 * PI / 9;
            sparkle(x + std::cos(a) * (10 + 44 * t), 145 + std::sin(a) * (10 + 44 * t), 1 + int(5 * (1 - t)),
                    b.color);
        }
        if (recover || recoil) {
            int cx = recover ? 377 : 119, y = 75 - int(13 * ease(t));
            int w = width(b.message, 12) + 16;
            panel(cx - w / 2, y, w, 21, navy, b.color);
            label(b.message, cx, y + 5, 12, b.color, true);
        }
    }
}
} // namespace

void start(int foe, Party& party) {
    b = Battle{};
    b.foe = std::clamp(foe, 0, 7);
    b.maxHp = foes[b.foe].hp;
    if (b.foe >= 4) b.maxHp += 7 * std::max(0, party.level - 1);
    b.hp = b.maxHp;
}
int update(float dt, const Input& in, Party& p) {
    b.time += dt;
    b.clock += dt;
    bool done = b.time >= b.duration;
    switch (b.stage) {
    case Menu:
        if (in.left || in.right || in.up || in.down) {
            b.action = Action((int(b.action) + (in.left || in.up ? 4 : 1)) % 5);
            sound(Move);
        }
        if (in.back) {
            b.action = Leave;
            choose(p);
        } else if (in.ok)
            choose(p);
        else if (in.tap)
            for (int i = 0; i < 5; i++)
                if (inside(in, buttonX(i), 216, 97, 31)) {
                    b.action = Action(i);
                    choose(p);
                    break;
                }
        break;
    case Confirm:
        if (in.back || (in.tap && inside(in, 264, 243, 156, 30)))
            menu();
        else if (in.ok || (in.tap && inside(in, 92, 243, 156, 30)))
            finish(2);
        break;
    case Swing:
    case Incoming:
        if ((in.ok || in.tap) && b.inputTime < 0) b.inputTime = progress();
        if (done || (b.inputTime >= 0 && progress() >= target)) resolve(p);
        break;
    case Recover:
        if (!done) break;
        if (!b.hp)
            finish(1);
        else if (b.foe == 3 && !b.enraged && b.hp <= foes[3].hp / 2) {
            b.enraged = true;
            b.turn = 0;
            b.color = rose;
            stage(Awaken, 1.16f);
            sound(Rumble);
        } else
            enemyTurn();
        break;
    case Prepare:
    case Awaken:
        if (done) enemyTurn();
        break;
    case Recoil:
        if (!done) break;
        if (!p.hp)
            finish(-1);
        else if (++b.hit < b.move.hits)
            incoming();
        else {
            ++b.turn;
            menu();
        }
        break;
    case End:
        if (done) return b.result;
        break;
    }
    return 0;
}
void draw(const Party& p) {
#ifdef TEST_HOOKS
    EM_ASM({ Module.combat = Array.from(arguments); }, int(b.stage), progress(), b.charge);
#endif
    actors();
    hud(p);
    commands(p);
}
} // namespace battle
