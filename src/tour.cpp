#include "places.h"
#include "battle.h"
#include "outdoors.h"
#include "presentation.h"
#include "sports.h"
#include "workshop.h"
#ifdef TEST_HOOKS
#include <emscripten.h>
#endif

namespace tour {
namespace {
using std::string;
using std::to_string;
constexpr Color grey{166, 172, 185, 255}, muted{77, 82, 98, 255}, navy{31, 29, 57, 248},
    leaf{26, 97, 88, 255};
constexpr int starts[] = {0, 3, 10, 13};
constexpr int rangeMask(int begin, int end) {
    return (1 << end) - (1 << begin);
}
constexpr int groups[] = {rangeMask(0, 3), rangeMask(3, 10), rangeMask(10, 13), rangeMask(13, count)};
enum Mode { Map, Village, Brief, Play, Stamp, Retry, Festival };
struct Journey {
    Mode mode = Map;
    int id = 0, option = 0;
    bool fresh = false, routeDone = false, flip = false, meet = false, ignoreHeld = false;
    float age = 0, x = 118, y = 249, steps = 0, warning = 0;
    Vector2 target{-1, 0};
    Party spar{};
} travel;
Texture2D map{}, sportsSheet{}, sheets[5]{}, greySheets[5]{}, thumbnails[5]{};

bool cleared(int i, int stamps) {
    return (stamps & (1 << i)) != 0;
}
bool unlocked(int i, int stamps) {
    int prev = places[i].previous;
    return prev < 0 || cleared(prev, stamps);
}
int next(int id, int stamps) {
    for (int k = 1; k <= count; k++) {
        int j = (id + k) % count;
        if (unlocked(j, stamps) && !cleared(j, stamps)) return j;
    }
    return id < 0 ? 0 : id;
}
void change(Mode m) {
    travel.mode = m;
    travel.age = 0;
    travel.option = 0;
    travel.warning = 0;
}
void loadScene(int i) {
    int n = i / 4;
    if (sheets[n].id) return;
    Image raw = LoadImage(("assets/trails/route" + to_string(n) + ".png").c_str());
    sheets[n] = LoadTextureFromImage(raw);
    ImageResize(&raw, 304, 172);
    thumbnails[n] = LoadTextureFromImage(raw);
    ImageColorGrayscale(&raw);
    ImageFormat(&raw, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    greySheets[n] = LoadTextureFromImage(raw);
    UnloadImage(raw);
}
Rectangle source(int id, bool thumb = false) {
    const float w = thumb ? 152.f : float(W), h = thumb ? 86.f : float(H);
    // Trim the inner joins of the four images so no adjacent sky bleeds through.
    return {w * (id % 2) + 1, h * ((id / 2) % 2) + 1, w - 2, h - 2};
}
void scene(int i, Rectangle dst = {0, 0, W, H}, bool locked = false) {
    loadScene(i);
    bool thumb = dst.width < W;
    Texture2D image = locked ? greySheets[i / 4] : thumb ? thumbnails[i / 4] : sheets[i / 4];
    DrawTexturePro(image, source(i, thumb), dst, {0, 0}, 0, locked ? Color{187, 190, 198, 255} : WHITE);
}
int wrap(const string& text, int x, int y, int w, Color c = cream, int size = 10, int line = 14,
         bool center = false) {
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.size();
        while (width(text.substr(start, end - start), size) > w) {
            auto cut = text.rfind(' ', end - 1);
            if (cut == string::npos || cut <= start) break;
            end = cut;
        }
        label(text.substr(start, end - start), x + (center ? w / 2 : 0), y, size, c, center);
        y += line;
        start = end + 1;
    }
    return y;
}
void stampMark(int x, int y, Color col) {
    DrawRectangle(x - 4, y, 2, 2, col);
    DrawRectangle(x - 3, y + 1, 2, 2, col);
    DrawRectangle(x - 2, y + 2, 2, 2, col);
    for (int i = 0; i < 6; i++)
        DrawRectangle(x - 1 + i, y + 2 - i, 2, 2, col);
}
void lockMark(int x, int y, Color c) {
    DrawRectangle(x - 4, y - 1, 9, 6, c);
    DrawRectangle(x - 3, y - 4, 2, 4, c);
    DrawRectangle(x + 2, y - 4, 2, 4, c);
    DrawRectangle(x - 2, y - 5, 5, 2, c);
    DrawRectangle(x, y + 1, 1, 3, muted);
}
void pin(int x, int y, int i, int stamps, float time) {
    bool open = unlocked(i, stamps), done = cleared(i, stamps);
    if (i == travel.id) {
        DrawCircle(x, y, 13, ink);
        DrawCircle(x, y, 12, cream);
        int dy = int(2 * std::sin(time * 5));
        for (int j = 0; j < 5; j++)
            DrawRectangle(x - 4 + j, y - 20 + j + dy, 9 - 2 * j, 1, open ? gold : grey);
    }
    DrawCircle(x, y + 1, 10, ink);
    DrawCircle(x, y, 9, !open ? grey : done ? mint : gold);
    DrawCircle(x, y, 7, !open ? muted : done ? leaf : ink);
    if (!open)
        lockMark(x, y, grey);
    else if (done)
        stampMark(x, y, mint);
    else
        sparkle(x, y, 5, gold);
}
constexpr int mx = 13, my = 43;
struct RouteLabel {
    int x, y;
    const char* name;
};
constexpr RouteLabel routes[] = {{52, 14, "Gilgit / Ghizer"},
                                 {161, 14, "Nagar / Hunza"},
                                 {52, 187, "Diamer / Astore"},
                                 {252, 83, "Skardu / Ghanche"}};
int routeStart(int group, int stamps) {
    int start = starts[group];
    return (stamps & groups[group]) == groups[group] ? start : next(start - 1, stamps);
}
void atlas(int stamps, float time) {
    if (!map.id) map = LoadTexture("assets/trails/map.png");
    auto& q = places[travel.id];
    bool open = unlocked(travel.id, stamps), done = cleared(travel.id, stamps);
    DrawRectangleGradientV(0, 0, W, H, {20, 37, 68, 255}, ink);
    panel(10, 40, 322, 208, ink, grey);
    DrawTexture(map, mx, my, WHITE);
    DrawRectangle(mx, my, 316, 202, Fade(ink, .20f));
    label("GB TRAVEL MAP", 14, 13, 16, gold);
    label(to_string(collected(stamps)) + " / 19 stamps", 221, 17, 10, mint);
    art::button(340, 7, 79, 27, stamps == all ? "Festival" : "Next stop", false);
    art::button(425, 7, 77, 27, "Back", false);
    for (int i = 0; i < count; i++) {
        const Place& p = places[i];
        int j = p.previous;
        int x0 = j < 0 ? 101 : places[j].x, y0 = j < 0 ? 108 : places[j].y;
        int dx = p.x - x0, dy = p.y - y0;
        int steps = std::max(1, int(std::hypot(dx, dy) / 6));
        for (int k = 1; k < steps; k++) {
            int x = mx + x0 + dx * k / steps, y = my + y0 + dy * k / steps;
            // Curve the Skardu route south, clear of the two lakeside stops.
            if (i == 13) y += int(23 * std::sin(PI * k / steps));
            DrawCircle(x, y, 2.6f, ink);
            DrawCircle(x, y, 1.6f, unlocked(i, stamps) ? (cleared(i, stamps) ? mint : gold) : grey);
        }
    }
    for (int i = 0; i < 4; i++) {
        const auto& r = routes[i];
        int x = mx + r.x, y = my + r.y, w = width(r.name) + 10;
        Color color = cleared(travel.id, groups[i]) ? gold : cream;
        DrawRectangle(x - w / 2, y - 8, w, 16, Fade(ink, .88f));
        label(r.name, x, y - 5, 10, color, true);
    }
    panel(mx + 76, my + 99, 50, 18, ink, cream);
    label("Base", mx + 101, my + 103, 10, cream, true);
    for (int i = 0; i < count; i++)
        if (i != travel.id) pin(mx + places[i].x, my + places[i].y, i, stamps, time);
    pin(mx + q.x, my + q.y, travel.id, stamps, time);

    panel(339, 40, 163, 208, navy, open ? gold : grey);
    scene(travel.id, {345, 46, 151, 85}, !open);
    panel(349, 49, width(q.district) + 12, 18, ink, open ? cream : grey);
    label(q.district, 355, 53, 10, open ? cream : grey);
    wrap(q.name, 345, 138, 151, open ? gold : grey, 12, 14, true);
    if (!open) {
        label("First finish", 420, 174, 10, grey, true);
        wrap(places[q.previous].name, 345, 187, 151, cream, 10, 12, true);
        panel(348, 215, 145, 26, muted, grey);
        lockMark(374, 227, grey);
        label("Locked", 422, 223, 10, grey, true);
    } else {
        label(done                     ? "Stamped"
              : q.activity == Battle   ? "Spirit battle"
              : q.activity == Sport    ? "Trail challenge"
              : q.activity == Workshop ? "Local workshop"
              : q.activity == Postcard ? "Postcard puzzle"
                                       : "Wildlife quest",
              420, 174, 10, mint, true);
        wrap(q.quest, 345, 189, 151, cream, 10, 12, true);
        art::button(348, 215, 145, 26, done ? "Revisit" : "Travel", true);
    }
    if (travel.warning > 0)
        label("Finish the previous stop to open this trail", 171, 261, 10, cream, true);
    else {
        sparkle(20, 266, 4, gold);
        label("Open", 29, 261, 10, gold);
        stampMark(72, 266, mint);
        label("Done", 81, 261, 10, mint);
        lockMark(127, 265, grey);
        label("Locked", 137, 261, 10, grey);
        label("Arrows or tap pins", 264, 261, 10, cream, true);
    }
    art::button(340, 253, 39, 27, "<", false);
    label(to_string(travel.id + 1) + "/19", 420, 262, 10, cream, true);
    art::button(462, 253, 40, 27, ">", false);
}
void visit() {
    change(Village);
    travel.x = 112;
    travel.y = 250;
    travel.target.x = -1;
    travel.meet = false;
    travel.flip = false;
    travel.steps = 0;
    sound(Accept);
}
bool mapUpdate(const Input& in, int stamps) {
    if (in.back || in.menu || in.atlas || (in.tap && inside(in, 422, 1, 90, 36))) return true;
    if (in.jump || (in.tap && inside(in, 337, 1, 85, 36))) {
        if (stamps == all)
            change(Festival);
        else {
            travel.id = next(travel.id, stamps);
            travel.warning = 0;
            sound(Move);
        }
        return false;
    }
    int delta = int(in.right) - in.left;
    if (in.tap && in.y >= 249 && in.x >= 337) delta = in.x < 389 ? -1 : in.x > 449 ? 1 : 0;
    if (in.up || in.down) {
        int group = 0;
        for (int i = 1; i < 4; i++)
            if (starts[i] <= travel.id) group = i;
        travel.id = routeStart((group + (in.up ? 3 : 1)) % 4, stamps);
        travel.warning = 0;
        sound(Move);
    }
    if (delta) {
        travel.id = (travel.id + count + delta) % count;
        travel.warning = 0;
        sound(Move);
    }
    bool go = in.ok || (in.tap && inside(in, 339, 40, 163, 208));
    if (in.tap && inside(in, mx, my, 316, 202)) {
        int best = 16 * 16, pick = -1;
        for (int i = 0; i < count; i++) {
            int dx = in.x - mx - places[i].x, dy = in.y - my - places[i].y;
            int d = dx * dx + dy * dy;
            if (d < best) {
                best = d;
                pick = i;
            }
        }
        if (pick >= 0) {
            go = pick == travel.id;
            travel.id = pick;
            travel.warning = 0;
            if (!go) sound(Move);
        } else if (inside(in, mx + 76, my + 99, 50, 18))
            return true;
        else
            for (int i = 0; i < 4; i++) {
                const auto& r = routes[i];
                if (inside(in, mx + r.x - 50, my + r.y - 11, 100, 22)) {
                    travel.id = routeStart(i, stamps);
                    travel.warning = 0;
                    sound(Move);
                    break;
                }
            }
    }
    if (go) {
        if (unlocked(travel.id, stamps))
            visit();
        else {
            travel.warning = 1.6f;
            sound(Cancel);
        }
    }
    return false;
}

constexpr int hostX = 356, hostY = 249;
void villageUpdate(float dt, const Input& in, bool& sprint, int stamps) {
    if (in.back || in.menu || in.atlas || (in.tap && inside(in, 0, 0, 86, 39))) {
        change(Map);
        sound(Cancel);
        return;
    }
    if (in.tap && inside(in, 427, 252, 85, 36)) {
        sprint = !sprint;
        sound(Move);
        return;
    }
    if (cleared(travel.id, stamps) && (in.jump || (in.tap && inside(in, 432, 2, 80, 36)))) {
        travel.fresh = travel.routeDone = false;
        change(Stamp);
        return;
    }
    float oldx = travel.x, oldy = travel.y, speed = dt * (sprint || in.sprint ? 172 : 103);
    if (in.guide || in.ok ||
        (in.tap && (inside(in, hostX - 32, hostY - 82, 64, 87) || inside(in, 150, 250, 212, 38)))) {
        travel.meet = true;
        // A held direction from walking up to the guide must not eat the Z press.
        travel.ignoreHeld = in.dx || in.dy;
        travel.target = {hostX - 42, hostY + 1};
    } else if (in.tap) {
        travel.meet = false;
        travel.target = {std::clamp(float(in.x), 44.f, 466.f), std::clamp(float(in.y), 231.f, 268.f)};
    }
    float dx = in.dx, dy = in.dy;
    if (!dx && !dy) travel.ignoreHeld = false;
    if (travel.meet && travel.ignoreHeld) dx = dy = 0;
    if (dx || dy) {
        travel.meet = false;
        travel.target.x = -1;
    } else if (travel.target.x >= 0) {
        dx = travel.target.x - oldx;
        dy = travel.target.y - oldy;
        speed = std::min(speed, std::hypot(dx, dy));
        if (speed < .01f) travel.target.x = -1;
    }
    float d = std::hypot(dx, dy);
    if (d > .001f) {
        travel.x = std::clamp(oldx + dx / d * speed, 44.f, 466.f);
        travel.y = std::clamp(oldy + dy / d * speed, 231.f, 268.f);
        if (dx) travel.flip = dx < 0;
        travel.steps += std::hypot(travel.x - oldx, travel.y - oldy);
    } else
        travel.steps = 0;
    if (travel.meet && std::abs(travel.x - hostX) <= 45) {
        travel.target.x = -1;
        travel.meet = false;
        travel.flip = travel.x > hostX;
        travel.steps = 0;
        change(Brief);
        sound(Accept);
    }
}
void ambient(int id, float t) {
    if (id == 0 || id == 9) {
        for (int i = 0; i < 56; i++) {
            float speed = 12 + i % 11 * 2;
            int x = (i * 117 + int(t * speed * .6f)) % W, y = (i * 61 + int(t * speed)) % H;
            DrawRectangle(x, y, 1 + i % 2, 1 + i % 2, Fade(WHITE, .75f));
        }
    } else if (id == 1 || id == 6 || id == 11 || id == 14 || id == 15) {
        constexpr int line[] = {0, 202, 0, 0, 0, 0, 195, 0, 0, 0, 0, 194, 0, 0, 190, 191};
        for (int i = 0; i < 15; i++) {
            float a = std::sin(t * 2 + i * 1.6f);
            if (a < .55f) continue;
            int x = 92 + (i * 47 + int(t * 3)) % 320, y = line[id] + i * 13 % 29;
            DrawRectangle(x - 2, y, 5, 1, Fade(WHITE, a * .8f));
            if (a > .97f) sparkle(x, y, 2, cream);
        }
    } else if (id == 4 || id == 5 || id == 17 || id == 18 || id == 19) {
        for (int i = 0; i < 21; i++) {
            int x = (i * 133 + int(t * 16 + 12 * std::cos(i + t * .9f)) + 512) % W;
            int y = (i * 53 + int(t * (11 + i % 5))) % H;
            DrawRectangle(x, y, 3, 2, i % 2 ? gold : Color{255, 185, 176, 255});
        }
    } else {
        for (int i = 0; i < 3; i++) {
            int x = int(74 + t * 10 + 16 * i) % 566 - 27;
            int y = 54 + int(6 * std::sin(t * .6f + i));
            int d = std::sin(t * 5 + i) > 0 ? 1 : -1;
            DrawRectangle(x - 1, y, 3, 1, ink);
            DrawRectangle(x - 3, y + d, 2, 1, ink);
            DrawRectangle(x + 2, y + d, 2, 1, ink);
        }
    }
}
void village(float t, bool sprint, int stamps) {
    const auto& q = places[travel.id];
    bool done = cleared(travel.id, stamps);
    int idle = int(t * 2) % 2;
    auto leo = [](int idle) {
        int f = travel.steps > 0 ? 2 + int(travel.steps / 10) % 4 : idle;
        float x = travel.x, y = travel.y;
        float px = x + (travel.flip ? 34 : -34);
        shadow(px, y + 4, 9);
        sprite(2, f, px, y + 4, .94f, travel.flip);
        shadow(x, y, 14);
        sprite(0, f, x, y, 1.12f, travel.flip);
    };
    if (travel.y < hostY) leo(idle);
    shadow(hostX, hostY, 14);
    sprite(q.host, idle, hostX, hostY, 1.13f, travel.x < hostX);
    if (travel.y >= hostY) leo(idle);
    int pip = hostY - 65 + int(2 * std::sin(t * 5));
    DrawCircle(hostX, pip, 9, ink);
    if (done)
        stampMark(hostX, pip, mint);
    else
        label("!", hostX, pip - 7, 14, gold, true);
    art::button(7, 7, 72, 26, "GB Map", false);
    int w = width(q.name, 14) + 24;
    panel(256 - w / 2, 6, w, 27, ink, gold);
    label(q.name, 256, 12, 14, cream, true);
    if (done) art::button(435, 7, 69, 26, "Notes", false);
    art::button(432, 255, 72, 26, "Sprint", sprint);
    art::button(158, 255, 196, 26, string("Meet ") + q.guide + "  /  Z", true);
}
void beginActivity(const Party& p) {
    const Place& q = places[travel.id];
    change(Play);
    switch (q.activity) {
    case Sport:
        sports::start(q.kind);
        break;
    case Workshop:
        workshop::start(q.kind);
        break;
    case Battle:
        travel.spar = p;
        travel.spar.hp = p.maxHp;
        battle::start(q.kind, travel.spar);
        break;
    case Photograph:
    case Postcard:
        outdoors::start(q.activity == Photograph, q.kind);
        break;
    }
    sound(q.activity == Battle ? Rumble : Accept);
}
void complete(int& stamps, Party& p) {
    int old = bonus(stamps);
    travel.fresh = !cleared(travel.id, stamps);
    stamps |= 1 << travel.id;
    int gain = bonus(stamps) - old;
    travel.routeDone = gain != 0;
    if (travel.fresh) {
        p.fruit = std::min(p.fruit + 1, 99);
        p.maxHp += gain;
        if (gain) p.hp = p.maxHp;
    }
    change(Stamp);
    sound(Chime);
}
void play(float dt, const Input& in, int& stamps, Party& party) {
    auto& q = places[travel.id];
    int result = 0;
    switch (q.activity) {
    case Sport:
        result = sports::update(dt, in);
        break;
    case Workshop:
        result = workshop::update(dt, in);
        break;
    case Battle:
        result = battle::update(dt, in, travel.spar);
        if (result < 0) {
            change(Retry);
            return;
        }
        if (result == 2) result = -1;
        break;
    case Photograph:
    case Postcard:
        result = outdoors::update(dt, in);
        break;
    }
    if (result < 0) {
        change(Village);
        sound(Cancel);
    } else if (result == 1)
        complete(stamps, party);
}
void drawActivity(float time) {
    auto& q = places[travel.id];
    switch (q.activity) {
    case Sport:
        sports::draw(time);
        break;
    case Workshop:
        workshop::draw(time);
        break;
    case Battle:
        battle::draw(travel.spar);
        break;
    case Photograph:
    case Postcard:
        outdoors::draw(sheets[travel.id / 4], source(travel.id));
        break;
    }
}
void brief(float time) {
    bool retry = travel.mode == Retry;
    auto& q = places[travel.id];
    panel(12, 151, 488, 126, navy, gold);
    panel(21, 161, 66, 71, {56, 52, 86, 255}, grey);
    sprite(q.host, int(time * 2) % 2, 54, 224, 1.28f);
    label(string(q.guide) + "   /   " + q.quest, 97, 163, 12, gold);
    wrap(retry ? "A good spar! I'll lend you fresh supplies for another round. Your own bag is safe."
               : q.invitation,
         97, 183, 384, cream, 11, 15);
    if (q.activity == Battle && !retry)
        label("Friendly spar  /  Full HP and no supplies lost", 96, 228, 10, mint);
    art::button(102, 244, 149, 26, retry ? "Try again" : "Start quest", travel.option == 0);
    art::button(261, 244, 149, 26, "Later", travel.option == 1);
}
void stamp(float t, int stamps) {
    auto& q = places[travel.id];
    panel(12, 158, 488, 119, navy, mint);
    panel(22, 168, 63, 68, {44, 62, 83, 255}, gold);
    sprite(0, int(t * 2) % 2, 54, 229, 1.26f);
    label("Leo's notes   /   " + string(q.name), 97, 169, 12, gold);
    wrap(q.memory, 97, 189, 387, cream, 11, 15);
    if (travel.fresh && travel.age < 1.5f) {
        for (int i = 0; i < 17; i++) {
            int x = (i * 173 + 53) % 490;
            int y = 150 - int((24 + i % 6 * 9) * travel.age);
            sparkle(x, y, 2 + i % 4, (i % 2) ? mint : gold);
        }
    }
    string reward = travel.routeDone ? "Route complete! +2 max HP and full health"
                    : travel.fresh   ? "Stamp earned!  +1 dried apricot"
                                     : "Stamp collected";
    label(reward, 24, 250, 10, mint);
    art::button(346, 241, 143, 27, stamps == all && travel.fresh ? "Festival" : "GB Map", true);
    panel(135, 10, 242, 30, ink, gold);
    art::patch(154, 25, travel.id % 3, true);
    label("Travel journal   /   " + to_string(collected(stamps)) + " of 19", 264, 19, 12, cream, true);
}
void festival(float t) {
    scene(count);
    ambient(count, t);
    for (int i = 0; i < 13; i++) {
        int x = 18 + i * 41, y = 20 + (i * 23) % 92;
        sparkle(x, y, 2 + int(2 * std::sin(t * 3 + i)), i % 2 ? mint : gold);
    }
    panel(100, 12, 312, 58, navy, gold);
    label("ALL-ROUNDER GB", 256, 20, 20, gold, true);
    label("19 stamps   /   Four routes   /   All friends", 256, 48, 10, mint, true);
    for (int i = 0; i < 6; i++) {
        int row[] = {10, 11, 0, 2, 12, 13};
        int x = 135 + 47 * i;
        int y = 218 - int(std::max(0.f, std::sin(t * 4 + i * .6f)) * 6);
        shadow(x, 218, 13);
        sprite(row[i], int(t * 3 + i) % 2, x, y, 1.1f, i > 2);
    }
    panel(34, 226, 444, 50, navy, cream);
    label("Leo: I came here with one letter. Now I have 19 stories to tell.", 256, 235, 10, cream, true);
    label("Return to the map   /   Z", 256, 253, 10, mint, true);
}
} // namespace

int collected(int stamps) {
    int n = 0;
    for (int bits = stamps & all; bits; bits &= bits - 1)
        ++n;
    return n;
}
int bonus(int stamps) {
    int n = 0;
    for (int g : groups)
        if ((stamps & g) == g) n += 2;
    return n;
}
bool valid(int stamps) {
    if (stamps & ~all) return false;
    for (int i = 0; i < count; i++)
        if (cleared(i, stamps) && !unlocked(i, stamps)) return false;
    return true;
}
void open(int stamps, int route) {
    travel = Journey{};
    travel.id = route >= 0 && route < 4 ? routeStart(route, stamps) : next(-1, stamps);
    change(Map);
}
bool fighting() {
    return travel.mode == Play && places[travel.id].activity == Battle;
}
bool update(float dt, const Input& in, Party& party, int& stamps, bool& sprint) {
    travel.age += dt;
    travel.warning -= dt;
    switch (travel.mode) {
    case Map:
        return mapUpdate(in, stamps);
    case Village:
        villageUpdate(dt, in, sprint, stamps);
        break;
    case Brief:
    case Retry: {
        if (in.left || in.right || in.down || in.up) {
            travel.option ^= 1;
            sound(Move);
        }
        bool yes = in.ok;
        for (int i = 0; i < 2; i++)
            if (in.tap && inside(in, 99 + i * 159, 240, 156, 34)) {
                travel.option = i;
                yes = true;
            }
        if (in.back || (yes && travel.option)) {
            change(Village);
            sound(Cancel);
        } else if (yes)
            beginActivity(party);
        break;
    }
    case Play:
        play(dt, in, stamps, party);
        break;
    case Stamp:
        if ((in.back || in.ok || in.tap) && travel.age > .18f) {
            if (stamps == all && travel.fresh && !in.back)
                change(Festival);
            else {
                if (travel.fresh && !in.back) travel.id = next(travel.id, stamps);
                change(Map);
            }
            sound(Accept);
        }
        break;
    case Festival:
        if (in.ok || in.tap || in.back) {
            change(Map);
            sound(Accept);
        }
        break;
    }
    return false;
}
void draw(float time, int stamps, bool sprint) {
#ifdef TEST_HOOKS
    EM_ASM(
        { Module.tour = Array.from(arguments); }, int(travel.mode), travel.id, stamps, int(travel.x),
        int(travel.y), travel.option, unlocked(travel.id, stamps), int(places[travel.id].activity),
        places[travel.id].kind);
#endif
    if (travel.mode == Map) {
        atlas(stamps, time);
        return;
    }
    if (travel.mode == Festival) {
        festival(time);
        return;
    }
    if (travel.mode == Play && places[travel.id].activity == Sport) {
        if (!sportsSheet.id) sportsSheet = LoadTexture("assets/trails/sports.png");
        DrawTexturePro(sportsSheet, source(places[travel.id].kind), {0, 0, W, H}, {0, 0}, 0, WHITE);
    } else {
        scene(travel.id);
        ambient(travel.id, time);
    }
    switch (travel.mode) {
    case Village:
        village(time, sprint, stamps);
        break;
    case Retry:
    case Brief:
        brief(time);
        break;
    case Play:
        drawActivity(time);
        break;
    case Stamp:
        stamp(time, stamps);
        break;
    default:
        break;
    }
}
} // namespace tour
