#include "field.h"
#include <array>
#include <deque>
#include <queue>
#include <tuple>

namespace field {
std::vector<Actor> actors;
Vector2 player{}, camera{};
int nearId = -1;

namespace {
constexpr int tile = 2, cols = MW / tile, rows = MH / tile, count = cols * rows;
Texture2D maps[3]{}, closeups[3]{}, charts[3]{};
bool ground[3][count]{};
int area = 0, target = -1;
Vector2 view{}, pip{};
std::deque<Vector2> route, trail;
float jump = 0, stride = 0, pipStride = 0;
bool left = false, back = false, walking = false, pipLeft = false, trotting = false;

// Trace foreground silhouettes once into horizontal texture strips. Reusing
// the field texture keeps the pixel art aligned at every camera position.
struct Foreground {
    int depth;
    std::vector<Rectangle> strips;
};
std::vector<Foreground> scenery[3];

void trace(int map, int depth, std::initializer_list<Vector2> outline) {
    Foreground layer{depth, {}};
    std::vector<float> edges;
    for (float y = 0.5f; y < MH; ++y) {
        edges.clear();
        auto a = *(outline.end() - 1);
        for (auto b : outline) {
            if ((a.y > y) != (b.y > y)) edges.push_back(a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y));
            a = b;
        }
        std::sort(edges.begin(), edges.end());
        for (size_t i = 1; i < edges.size(); i += 2) {
            float x = std::round(edges[i - 1]), w = std::round(edges[i]) - x;
            if (w > 0) layer.strips.push_back({x, y - .5f, w, 1});
        }
    }
    scenery[map].push_back(std::move(layer));
}
void foreground() {
    for (auto& layers : scenery)
        layers.clear();
    trace(0, 311,
          {{325, 311}, {332, 281}, {304, 283}, {301, 276}, {277, 277}, {263, 263}, {277, 254}, {272, 238},
           {289, 228}, {301, 215}, {325, 211}, {341, 199}, {364, 206}, {379, 201}, {395, 216}, {408, 233},
           {399, 243}, {404, 262}, {389, 276}, {372, 272}, {348, 284}, {343, 308}});
    trace(0, 189,
          {{536, 190}, {540, 159}, {523, 148}, {505, 158}, {480, 154}, {487, 137}, {473, 124}, {483, 113},
           {481, 98},  {501, 91},  {518, 73},  {546, 68},  {568, 76},  {583, 92},  {602, 99},  {617, 127},
           {609, 146}, {592, 143}, {578, 151}, {569, 144}, {554, 157}, {556, 190}});
    trace(0, 101,
          {{641, 100},
           {648, 64},
           {626, 55},
           {610, 64},
           {584, 48},
           {564, 43},
           {568, 25},
           {548, 16},
           {547, 0},
           {718, 0},
           {704, 26},
           {722, 45},
           {704, 57},
           {682, 50},
           {660, 66},
           {657, 99}});
    trace(0, 209,
          {{845, 209},
           {851, 166},
           {830, 157},
           {813, 158},
           {797, 140},
           {810, 122},
           {803, 105},
           {819, 96},
           {827, 74},
           {851, 69},
           {864, 57},
           {895, 72},
           {895, 164},
           {879, 157},
           {864, 177},
           {862, 209}});
    auto orchard = [](int x, int y, float size) {
        auto p = [=](int u, int v) { return Vector2{x + u * size, y + v * size}; };
        trace(0, y, {p(-9, 0),    p(-5, -34),  p(-26, -49),  p(-44, -43),  p(-54, -52),  p(-76, -53),
                     p(-85, -73), p(-68, -89), p(-67, -108), p(-39, -117), p(-27, -110), p(-7, -129),
                     p(15, -124), p(28, -112), p(47, -111),  p(59, -92),   p(73, -87),   p(76, -66),
                     p(87, -54),  p(68, -41),  p(44, -55),   p(28, -49),   p(8, -30),    p(11, 0)});
    };
    orchard(463, 480, 1);
    orchard(547, 398, .68f);
    orchard(649, 340, .78f);
    orchard(761, 323, .54f);
    orchard(882, 382, 1);
    orchard(857, 525, .98f);
    orchard(268, 546, .86f);
    trace(1, 332, {{254, 308}, {268, 302}, {279, 307}, {279, 331}, {268, 334}, {255, 328}});
    trace(1, 310, {{303, 258}, {318, 253}, {331, 257}, {337, 303}, {316, 312}, {304, 307}});
    trace(1, 369, {{331, 356}, {344, 351}, {357, 355}, {357, 374}, {332, 382}});
    trace(1, 365, {{370, 304}, {386, 298}, {402, 304}, {410, 373}, {387, 383}, {369, 374}});
    trace(1, 187, {{605, 137}, {621, 133}, {635, 137}, {639, 181}, {615, 190}, {604, 184}});
    trace(1, 229, {{688, 172}, {704, 167}, {720, 172}, {726, 230}, {702, 241}, {689, 235}});
    // The near rope hangs in front of the entire deck.
    trace(1, 360,
          {{401, 311},
           {441, 302},
           {487, 288},
           {536, 268},
           {579, 248},
           {623, 225},
           {662, 199},
           {691, 174},
           {691, 179},
           {664, 203},
           {625, 229},
           {581, 252},
           {538, 272},
           {489, 292},
           {442, 306},
           {401, 315}});
    for (Vector2 post : {Vector2{414, 310},
                         {440, 304},
                         {464, 297},
                         {488, 290},
                         {513, 280},
                         {536, 270},
                         {558, 260},
                         {579, 250},
                         {602, 238},
                         {623, 226},
                         {645, 213},
                         {666, 198}}) {
        float x = post.x, y = post.y;
        trace(1, 360, {{x - 2, y}, {x + 2, y}, {x + 2, y + 35}, {x - 2, y + 35}});
    }
    auto pine = [](int x, int y, float size) {
        auto p = [=](int u, int v) { return Vector2{x + u * size, y + v * size}; };
        trace(2, y, {p(-5, 0),    p(-5, -18),  p(-32, -9),  p(-26, -23), p(-35, -26), p(-17, -42),
                     p(-27, -42), p(-14, -56), p(-21, -56), p(-8, -74),  p(-14, -74), p(0, -104),
                     p(12, -73),  p(7, -75),   p(22, -53),  p(14, -55),  p(29, -37),  p(19, -40),
                     p(34, -19),  p(21, -22),  p(28, -12),  p(5, -18),   p(5, 0)});
    };
    pine(300, 165, 1.1f);
    pine(484, 110, 1);
    pine(759, 326, .95f);
    pine(461, 242, .95f);
    pine(510, 419, 1.1f);
    pine(218, 527, 1.1f);
}
float distance(Vector2 a, Vector2 b, float aspect = 1) {
    return std::hypot(a.x - b.x, (a.y - b.y) * aspect);
}
Vector2 center(int i) {
    return {float(i % cols * tile + tile / 2), float(i / cols * tile + tile / 2)};
}
int cell(Vector2 p) {
    return int(p.y / tile) * cols + int(p.x / tile);
}
bool open(Vector2 p) {
    return p.x >= 0 && p.x < MW && p.y >= 0 && p.y < MH && ground[area][cell(p)];
}
Vector2 follow() {
    return {std::clamp(player.x - W / 2, 0.f, float(MW - W)),
            std::clamp(player.y - H / 2 - 12, 0.f, float(MH - H))};
}
float range(const Actor& a) {
    return distance(player, {a.x, a.y}, 1.28f);
}
int nearest() {
    float best = 44.01f;
    int id = -1;
    for (auto& a : actors) {
        float d = range(a);
        if (d < best) {
            best = d;
            id = a.id;
        }
    }
    return id;
}
int height(int row) {
    if (row == 9) return 57;
    if (row == 2) return 28;
    if (row >= 10) return 47;
    if (row >= 0) return row >= 6 ? 40 : 44;
    return row == -3 ? 25 : 18;
}
const Actor* hit(Vector2 p) {
    const Actor* result = nullptr;
    float best = 1e6f;
    for (auto& a : actors) {
        int h = height(a.row);
        float dx = std::abs(p.x - a.x), dy = p.y - a.y;
        if (dx > (a.row == 9 ? 26 : 17) || dy > 9 || dy < -h - (a.quest ? 21 : 5)) continue;
        float score = dx + std::abs(dy + h * .45f) * .5f;
        if (score < best) {
            best = score;
            result = &a;
        }
    }
    return result;
}

// Snap taps on walls to the nearest walkable cell. The exported maps are
// checked for connectivity. This cheap scan avoids flooding the entire area
// with the path search when the tapped pixel itself cannot be reached.
int closest(Vector2 dest) {
    if (open(dest)) return cell(dest);
    int goal = 0;
    float best = 1e9f;
    for (int i = 0; i < count; i++)
        if (ground[area][i]) {
            auto p = center(i);
            float dx = p.x - dest.x, dy = p.y - dest.y, d = dx * dx + dy * dy;
            if (d < best) {
                best = d;
                goal = i;
            }
        }
    return goal;
}

void plan(Vector2 dest) {
    // A* with 10/14 cardinal and diagonal movement costs. For actors, the
    // bounding box of the interaction ellipse gives an admissible estimate.
    static std::array<int, count> parent, cost;
    cost.fill(1000000);
    using Step = std::tuple<int, int, int>;
    std::priority_queue<Step, std::vector<Step>, std::greater<Step>> pending;
    int start = cell(player), end = start;
    const int goal = target >= 0 ? cell(dest) : closest(dest);
    auto estimate = [&](int i) {
        int x = std::abs(i % cols - goal % cols), y = std::abs(i / cols - goal / cols);
        if (target >= 0) {
            x = std::max(0, x - 21);
            y = std::max(0, y - 17);
        }
        return 10 * std::max(x, y) + 4 * std::min(x, y);
    };
    cost[start] = 0;
    pending.emplace(estimate(start), 0, start);
    float best = 1e9f;
    while (!pending.empty()) {
        auto [score, negCost, i] = pending.top();
        pending.pop();
        int g = -negCost;
        if (g != cost[i]) continue;
        Vector2 v = center(i);
        float dx = v.x - dest.x, dy = (v.y - dest.y) * (target >= 0 ? 1.28f : 1.f);
        float d = dx * dx + dy * dy;
        if (d < best) {
            best = d;
            end = i;
        }
        if (target >= 0 ? d <= 42 * 42 : i == goal) {
            end = i;
            break;
        }
        for (int y = -1; y <= 1; y++)
            for (int x = -1; x <= 1; x++) {
                if (x == 0 && y == 0) continue;
                int nx = i % cols + x, ny = i / cols + y;
                if (nx < 0 || nx >= cols || ny < 0 || ny >= rows) continue;
                int j = ny * cols + nx;
                if (!ground[area][j] || (x && y && (!ground[area][i + x] || !ground[area][i + y * cols])))
                    continue;
                int next = g + (x && y ? 14 : 10);
                if (next >= cost[j]) continue;
                parent[j] = i;
                cost[j] = next;
                pending.emplace(next + estimate(j), -next, j);
            }
    }
    for (int i = end; i != start; i = parent[i])
        route.push_front(center(i));
    if (target < 0 && open(dest) && end == cell(dest)) {
        if (!route.empty()) route.pop_back();
        route.push_back(dest);
    } else if (route.empty())
        route.push_back(center(end));
}

void move(float x, float y) {
    Vector2 next{player.x + x, player.y + y};
    bool horizontal = open({next.x, player.y}), vertical = open({player.x, next.y});
    if (open(next) && (horizontal || vertical))
        player = next;
    else if (horizontal && x && (!vertical || std::abs(x) >= std::abs(y)))
        player.x = next.x;
    else if (vertical && y)
        player.y = next.y;
    else if (!x || !y) {
        // Follow shallow diagonal edges on cardinal input. Only steer when
        // the nearby lane is clear ahead, so a flat wall stops movement.
        float step = std::abs(x + y);
        for (int offset = 1; offset <= 5; ++offset)
            for (int side : {-1, 1}) {
                float dx = x ? 0.f : float(side), dy = y ? 0.f : float(side);
                if (!open({next.x + dx * offset, next.y + dy * offset})) continue;
                Vector2 slide{player.x + dx * step, player.y + dy * step};
                if (open(slide)) {
                    player = slide;
                    return;
                }
            }
    }
}
void advance(Vector2& p, Vector2 goal, float amount) {
    float d = distance(p, goal);
    if (d <= amount)
        p = goal;
    else {
        p.x += (goal.x - p.x) * amount / d;
        p.y += (goal.y - p.y) * amount / d;
    }
}
void recordStep() {
    if (trail.empty() || distance(trail.back(), player) >= 3) trail.push_back(player);
}
void companion(float dt, float speed) {
    Vector2 old = pip;
    float budget = dt * 120 * speed;
    while (trail.size() > 9 && budget > 0) {
        float d = distance(pip, trail.front());
        advance(pip, trail.front(), budget);
        if (d <= budget) trail.pop_front();
        budget -= d;
    }
    trotting = distance(old, pip) > .01f;
    if (std::abs(old.x - pip.x) > .01f) pipLeft = pip.x < old.x;
    pipStride += distance(old, pip);
}
} // namespace

void init() {
    foreground();
    int n = 0;
    unsigned char* bytes = LoadFileData("maps/ground.bin", &n);
    if (!bytes || n * 8 != count * 3) {
        TraceLog(LOG_FATAL, "Missing or malformed ground map");
        return;
    }
    for (int a = 0; a < 3; a++) {
        Image image = LoadImage(("assets/field" + std::to_string(a) + ".png").c_str());
        maps[a] = LoadTextureFromImage(image);
        // Low-pass once, so the map stays readable as the camera moves.
        ImageResize(&image, 288, 162);
        charts[a] = LoadTextureFromImage(image);
        ImageResize(&image, 128, 72);
        closeups[a] = LoadTextureFromImage(image);
        UnloadImage(image);
        for (int i = 0; i < count; i++)
            ground[a][i] = (bytes[(a * count + i) / 8] >> (i % 8)) & 1;
    }
    UnloadFileData(bytes);
}
void resetPath() {
    route.clear();
    target = -1;
    walking = false;
}
void enter(int index, Vector2 spawn) {
    area = index;
    actors.clear();
    resetPath();
    nearId = -1;
    player = spawn;
    if (!open(player)) player = center(closest(player));
    view = follow();
    camera = {std::round(view.x), std::round(view.y)};
    trail.clear();
    pip = player;
    for (int side : {-1, 1}) {
        for (int i = 1; i <= 32; i++) {
            Vector2 p{player.x + side * i, player.y};
            if (!open(p)) break;
            pip = p;
        }
        if (distance(player, pip) >= 16) break;
    }
    pipLeft = pip.x > player.x;
    for (int i = 0; i < 9; i++)
        trail.push_back({pip.x + (player.x - pip.x) * i / 9, player.y});
    back = left = trotting = false;
    jump = stride = pipStride = 0;
}

int update(float dt, const Input& in) {
    dt = std::clamp(dt, 0.f, .1f);
    nearId = nearest();
    if (in.ok && nearId >= 0) {
        resetPath();
        return nearId;
    }
    if (in.jump && jump <= 0) {
        jump = .44f;
        sound(Hop);
    }
    jump = std::max(0.f, jump - dt);
    Vector2 old = player;
    float speed = in.sprint ? 1.7f : 1.f;
    float budget = 92 * dt * speed;
    float axis = std::hypot(in.dx, in.dy);
    if (axis > .01f) {
        resetPath();
        while (budget > 0) {
            float step = std::min(1.f, budget);
            move(in.dx * step / axis, in.dy * step / axis);
            recordStep();
            budget -= step;
        }
    } else {
        if (in.tap) {
            resetPath();
            Vector2 dest{camera.x + in.x, camera.y + in.y};
            if (auto a = hit(dest)) {
                if (range(*a) <= 44) return a->id;
                target = a->id;
                dest = {a->x, a->y};
            }
            plan(dest);
        }
        while (!route.empty() && budget > 0) {
            float d = distance(player, route.front());
            advance(player, route.front(), budget);
            recordStep();
            if (d <= budget) route.pop_front();
            budget -= d;
        }
    }
    float moved = distance(old, player);
    walking = moved > .01f;
    stride += moved;
    if (std::abs(player.x - old.x) > .01f) left = player.x < old.x;
    if (walking) back = player.y < old.y - .01f;
    companion(dt, speed);
    Vector2 goal = follow();
    float k = 1 - std::exp(-12 * dt);
    view.x += (goal.x - view.x) * k;
    view.y += (goal.y - view.y) * k;
    camera = {std::round(view.x), std::round(view.y)};
    nearId = nearest();
    if (target >= 0) {
        for (auto& a : actors)
            if (a.id == target && range(a) <= 44) {
                resetPath();
                return a.id;
            }
        if (route.empty()) resetPath();
    }
    return -1;
}

namespace {
void prop(int row, int x, int y, float t) {
    auto box = [&](int dx, int dy, int w, int h, Color c) { DrawRectangle(x + dx, y + dy, w, h, c); };
    constexpr Color wood = {150, 75, 52, 255}, oak = {231, 149, 78, 255};
    switch (row) {
    case -2:
        box(-5, -10, 10, 9, ink);
        box(-7, -8, 14, 5, ink);
        box(-5, -8, 10, 6, ORANGE);
        box(-4, -9, 7, 5, gold);
        box(-4, -8, 3, 2, cream);
        box(0, -13, 2, 5, wood);
        box(2, -13, 5, 3, DARKGREEN);
        box(2, -14, 4, 2, LIME);
        break;
    case -3:
        box(-3, -23, 6, 24, ink);
        box(-1, -22, 2, 21, wood);
        box(-12, -21, 24, 13, ink);
        box(-10, -19, 20, 9, oak);
        box(-10, -12, 20, 2, wood);
        box(-6, -16, 12, 2, ink);
        box(2, -18, 2, 6, ink);
        break;
    case -4: {
        int b = int(2 * std::sin(t * 3));
        for (int i = -10; i <= 10; i++) {
            int w = (10 - std::abs(i)) * 2 / 3;
            box(-w - 1, i - 15 + b, 2 * w + 3, 1, ink);
            box(-w, i - 15 + b, w + 1, 1, mint);
            box(1, i - 15 + b, w, 1, SKYBLUE);
        }
        sparkle(x - 3, y - 18 + b, 3, cream);
        break;
    }
    case -5:
        for (int i = 0; i < 2; i++) {
            int b = int(2 * std::sin(t * 4)) - i * 6;
            for (int j = 0; j < 6; j++)
                box(j - 3, b - j - 5, 7, 2, i ? cream : gold);
        }
        break;
    case -6:
        box(-3, -14, 6, 15, ink);
        DrawCircle(x, y - 12, 10, ink);
        DrawCircle(x, y - 12, 8, rose);
        DrawCircle(x, y - 12, 6, wood);
        box(-7, -13, 15, 3, rose);
        box(-1, -19, 3, 15, rose);
        box(-2, -14, 5, 5, gold);
        break;
    case -7:
        box(-12, -15, 24, 16, ink);
        box(-10, -17, 20, 3, ink);
        box(-10, -13, 20, 12, wood);
        box(-9, -15, 18, 6, oak);
        for (int i : {-9, 6})
            box(i, -14, 3, 13, gold);
        box(-10, -9, 20, 2, ink);
        box(-3, -10, 6, 6, gold);
        box(-1, -9, 2, 3, ink);
        break;
    }
}
void weather(float t) {
    // Limit moving glints to the water, avoiding stationary cliffs and rooftops.
    static constexpr Vector2 stream[][13] = {{{9, 263},
                                              {37, 276},
                                              {78, 293},
                                              {104, 318},
                                              {128, 340},
                                              {156, 377},
                                              {148, 403},
                                              {120, 422},
                                              {91, 439},
                                              {54, 455},
                                              {33, 474},
                                              {26, 491},
                                              {131, 413}},
                                             {{240, 18},
                                              {307, 56},
                                              {291, 111},
                                              {336, 148},
                                              {387, 176},
                                              {417, 212},
                                              {487, 341},
                                              {542, 394},
                                              {611, 409},
                                              {686, 432},
                                              {693, 466},
                                              {755, 446},
                                              {806, 482}},
                                             {{85, 247},
                                              {128, 244},
                                              {144, 278},
                                              {232, 241},
                                              {196, 225},
                                              {281, 267},
                                              {304, 240},
                                              {612, 82},
                                              {816, 112},
                                              {856, 184},
                                              {876, 231},
                                              {860, 309},
                                              {634, 416}}};
    for (int i = 0; i < 39; i++) {
        float f = t * (area == 1 ? 1.6f : .85f) + i * 1.79f;
        float a = std::sin(f);
        if (a < .35f) continue;
        auto v = stream[area][i % 13];
        int x = int(v.x - camera.x + std::sin(i * 13.f) * 10 + std::cos(f) * 7);
        int y = int(v.y - camera.y + std::cos(i * 41.f) * 6);
        if (x < 0 || x >= W || y < 0 || y >= H) continue;
        DrawRectangle(x - 3, y, 7, 1, Fade(WHITE, (a - .35f) * .8f));
        if (a > .97f) sparkle(x, y, 2, WHITE);
    }
    for (int i = 0; i < (area == 2 ? 82 : 36); i++) {
        float phase = i * 2.39f, speed = 1 + (i % 5) * .16f;
        float drift = area == 1 ? 2 : area == 0 ? 12 : 6;
        float fall = area == 1 ? -3 : area == 0 ? 10 : 20;
        int x = int(std::fmod(1000 + (i * 317) % 920 + drift * t * speed + 7 * std::sin(t + phase), 920.f) -
                    camera.x) -
                12;
        int y =
            int(std::fmod(5280 + (i * 193) % 528 + fall * t * speed + 3 * std::sin(t * 2 + phase), 528.f) -
                camera.y) -
            12;
        if (x < 0 || x >= W || y < 0 || y >= H) continue;
        if (area == 0) {
            Color c = i % 2 ? Color{255, 181, 65, 235} : Color{255, 204, 193, 245};
            DrawRectangle(x, y, 3, 2, c);
            DrawPixel(x + (std::sin(t * 3 + phase) > 0 ? 3 : -1), y - 1, cream);
        } else if (area == 1) {
            float pulse = .5f + .5f * std::sin(t * 2 + phase);
            if (pulse > .92f)
                sparkle(x, y, 2, Fade(cream, pulse));
            else
                DrawRectangle(x, y, 2, 2, Fade(gold, pulse));
        } else
            DrawRectangle(x, y, 1 + i % 2, 1 + i % 2, Fade(WHITE, .55f + i % 4 * .12f));
    }
}
} // namespace

void draw(float time) {
    DrawTexture(maps[area], -int(camera.x), -int(camera.y), WHITE);
    if (!route.empty() && target < 0) {
        int x = int(route.back().x - camera.x), y = int(route.back().y - camera.y);
        DrawEllipseLines(x, y, 7, 3, cream);
        DrawRectangle(x - 1, y - 1, 3, 2, gold);
    }
    struct Item {
        float y;
        int index;
    };
    static std::vector<Item> order;
    order.clear();
    order.push_back({pip.y, -2});
    order.push_back({player.y, -1});
    for (int i = 0; i < int(actors.size()); i++)
        if (actors[i].row != -1) order.push_back({actors[i].y, i});
    for (int i = 0; i < int(scenery[area].size()); ++i)
        order.push_back({float(scenery[area][i].depth), -3 - i});
    // Tie-break explicitly so no temporary stable-sort buffer is needed per frame.
    std::sort(order.begin(), order.end(),
              [](Item a, Item b) { return a.y == b.y ? a.index < b.index : a.y < b.y; });
    int idle = int(time * 2) % 2;
    for (auto item : order) {
        int i = item.index;
        int y = int(std::round(item.y - camera.y));
        if (i <= -3) {
            const auto& layer = scenery[area][-3 - i];
            Color tint = WHITE;
            // Fade the overlapping canopy when it would hide Leo's face.
            // Keep thin railings and partially overlapping masonry opaque.
            if (player.y < layer.depth) {
                float faceY = player.y - 30 - 16 * std::sin(PI * jump / .44f);
                for (auto strip : layer.strips) {
                    if (strip.y > faceY + 2) break;
                    if (strip.y < faceY - 2) continue;
                    float overlap = std::min(player.x - strip.x, strip.x + strip.width - player.x);
                    if (overlap > 0) tint.a = std::min<int>(tint.a, 255 - int(std::min(overlap, 10.f) * 18));
                }
            }
            for (auto strip : layer.strips) {
                Vector2 pos{strip.x - camera.x, strip.y - camera.y};
                if (pos.y >= 0 && pos.y < H && pos.x < W && pos.x + strip.width > 0)
                    DrawTextureRec(maps[area], strip, pos, tint);
            }
            continue;
        }
        if (y < -10 || y > H + 65) continue;
        if (i == -1) {
            int x = int(std::round(player.x - camera.x));
            shadow(x, y, 12);
            int lift = int(16 * std::sin(PI * jump / .44f));
            sprite(back ? 1 : 0,
                   jump > 0  ? 6
                   : walking ? 2 + int(stride / 10) % 4
                             : idle,
                   x, y - lift, 1, left);
        } else if (i == -2) {
            int x = int(std::round(pip.x - camera.x));
            shadow(x, y, 9);
            sprite(2, trotting ? 2 + int(pipStride / 7) % 4 : 1 - idle, x, y, 1, pipLeft);
        } else {
            auto& a = actors[i];
            int x = int(std::round(a.x - camera.x));
            if (x < -40 || x > W + 40) continue;
            if (a.row != -5) shadow(x, y, a.row == 9 ? 19 : a.row < 0 ? 8 : 12);
            if ((a.row == -2 || a.row == -7) && std::sin(time * 2.6f + i) > .72f)
                sparkle(x + 7, y - (a.row == -7 ? 18 : 12), 3, cream);
            if (a.row >= 0) {
                bool face = (a.row >= 3 && distance(player, {a.x, a.y}) < 75) ? player.x < a.x : a.flip;
                sprite(a.row, int(time * 1.8f + i * .37f) % 2, x, y, 1, face);
            } else
                prop(a.row, x, y, time + i);
        }
    }
    weather(time);
    for (auto& a : actors)
        if (a.quest || a.row >= 10) {
            int x = int(std::round(a.x - camera.x)),
                y = int(std::round(a.y - camera.y)) - height(a.row) - 11 + int(2 * std::sin(time * 4));
            DrawCircle(x, y, 8, ink);
            DrawRectangle(x - 2, y + 7, 5, 2, ink);
            if (a.row >= 10) {
                sparkle(x, y, 5, mint);
                DrawPixel(x, y, cream);
                continue;
            }
            DrawRectangle(x - 1, y - 5, 3, 6, gold);
            DrawRectangle(x - 1, y + 3, 3, 2, cream);
        }
}
} // namespace field

namespace field {
void guide(int id) {
    resetPath();
    for (const auto& a : actors)
        if (a.id == id) {
            target = id;
            plan({a.x, a.y});
            return;
        }
}
Texture2D mapTexture() {
    return closeups[area];
}
void mapView(Rectangle dest) {
    DrawTexturePro(charts[area], {0, 0, 288, 162}, dest, {0, 0}, 0, WHITE);
}
} // namespace field
