#include "adventure.h"
#include "presentation.h"
#include "field.h"
#include "battle.h"
#include "puzzle.h"
#include "compass.h"
#include "tour.h"
#include <cstdio>
#include <vector>
#include <utility>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace game {
using std::string;
using std::to_string;
namespace {
enum Screen { Title, Replace, Explore, Talk, Fight, Challenge, Journal, Guide, Defeat, Ending, Travel };
enum Id {
    Keeper = 1,
    Gate,
    Imp,
    BazaarRoad,
    OrchardRoad,
    Carpenter,
    Wisp,
    Relay,
    PassRoad,
    MarketRoad,
    Owl,
    Warden,
    Spring,
    Weaver,
    Baker,
    Hut,
    Chest0,
    Chest1,
    Chest2,
    Fruit0,
    Fruit1,
    Fruit2,
    Stone0,
    Stone1,
    Stone2,
    Optional0,
    Optional1,
    Optional2,
    Hina,
    Amin,
    Mina,
    Zohra
};
constexpr const char* areaName[] = {"Apricot Terraces", "River Bazaar", "Glacier Pass"};
constexpr const char* objective[] = {
    "Meet the water keeper",  "Fix the water channel", "Calm the Shale Imp",     "Take the bazaar road",
    "Find the bridge keeper", "Calm the River Wisp",   "Light the signal tower", "Climb to Glacier Pass",
    "Find the Frost Owl",     "Face the Snow Warden",  "Open the spring",        "Water restored"};
constexpr int goals[] = {Keeper, Gate,     Imp, BazaarRoad, Carpenter, Wisp,
                         Relay,  PassRoad, Owl, Warden,     Spring,    -1};
constexpr int stageArea[] = {0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2};
constexpr Color steel = {113, 127, 155, 255}, deep = {36, 32, 62, 252};
struct Progress {
    Party party{};
    int area = 0, stage = 0, patches = 0, fruits = 0, extras = 0, sash = 0, stamps = 0;
    Vector2 pos = {202, 238};
} p, saved;
struct Page {
    int row;
    string who, text;
};
enum After { Walk, Combat, Channel, Lantern, Finale, OpenRoute };
int requestedRoute = -1;
void atlasOpen(int route = -1);
std::vector<Page> pages;
Screen screen = Title, fromHelp = Title, fromMap = Explore;
int choice = 0, foe = 0, side = -1, indexPage = 0, selectedPin = 0;
After after = Walk;
float timeNow = 0, fade = 0, intro = 0, toastTime = 0, pageTime = 0, endTimer = 0, saveTime = 0;
bool hasSave = false, canSave = true, guideActive = false;
bool sprint = false, fast = false;
Party before;
string toast;
int countBits(int flags) {
    return (flags & 1) + ((flags >> 1) & 1) + ((flags >> 2) & 1);
}
void notice(const string& s) {
    toast = s;
    toastTime = 2.1f;
}
void save() {
    p.pos = field::player;
    saved = p;
    hasSave = true;
    saveTime = 0;
    const Party& a = p.party;
    char buf[180];
    std::snprintf(buf, sizeof buf, "2 %d %d %d %d %d %d %d %d %d %d %d", p.area, p.stage, p.patches, p.fruits,
                  p.extras, p.sash, a.hp, a.fruit, int(p.pos.x), int(p.pos.y), p.stamps);
#ifdef __EMSCRIPTEN__
    canSave = EM_ASM_INT(
        {
            try {
                localStorage.setItem("gb.apricot.v2", UTF8ToString($0));
                return 1;
            } catch (e) {
                return 0;
            }
        },
        buf);
#endif
}
void readSave() {
    char buf[180] = {};
#ifdef __EMSCRIPTEN__
    EM_ASM(
        {
            try {
                stringToUTF8(localStorage.getItem("gb.apricot.v2") || "", $0, 180);
            } catch (e) {
            }
        },
        buf);
#endif
    int version = 0, x = 0, y = 0;
    auto& s = saved;
    // Existing ten-field progress records predate the travel journal.
    s.stamps = 0;
    int fields = std::sscanf(buf, "%d%d%d%d%d%d%d%d%d%d%d%d", &version, &s.area, &s.stage, &s.patches,
                             &s.fruits, &s.extras, &s.sash, &s.party.hp, &s.party.fruit, &x, &y, &s.stamps);
    if (fields < 11 || !tour::valid(s.stamps)) return;
    if (version != 2 || s.stage < 0 || s.stage > 11 || s.area < 0 || s.area > stageArea[s.stage] ||
        s.sash < 0 || s.sash > 1 || x < 0 || y < 0 || x >= field::MW || y >= field::MH ||
        (s.patches | s.extras | s.fruits) & ~7 || s.party.fruit < 0 || s.party.fruit > 99)
        return;
    s.party.level = 1 + (s.stage > 2) + (s.stage > 5) + (s.stage > 8) + (s.stage > 9);
    s.party.maxHp = 28 + (s.party.level - 1) * 5 + s.sash * 6 + tour::bonus(s.stamps);
    s.pos = {float(x), float(y)};
    hasSave = s.party.hp > 0 && s.party.hp <= s.party.maxHp;
}
int goal() {
    if (p.stage == 11) return p.area == 1 && p.patches == 7 && !p.sash ? Weaver : -1;
    if (p.area < stageArea[p.stage]) return p.area == 0 ? BazaarRoad : PassRoad;
    return goals[p.stage];
}
void populate() {
    field::actors.clear();
    auto add = [](int id, int x, int y, int row, const string& name, bool flip = false) {
        field::actors.push_back({id, float(x), float(y), row, name, id == goal(), flip});
    };
    int bit = 1 << p.area;
    if (p.area == 0) {
        add(Keeper, 253, 211, 3, "Baba Karim", true);
        add(Gate, 99, 369, -6, "Headgate");
        if (p.stage <= 2) add(Imp, 517, 272, 6, "Shale Imp", true);
        add(BazaarRoad, 832, 65, -5, "River Bazaar");
        add(Baker, 445, 165, 4, "Zara", true);
        if (!(p.patches & bit)) add(Chest0, 797, 198, -7, "Stitched chest");
        if (!(p.fruits & bit)) add(Fruit0, 155, 451, -2, "Apricots");
        if (!(p.extras & bit)) add(Optional0, 657, 195, 7, "Wandering wisp", true);
        add(Stone0, 317, 353, -3, "Trail sign");
        add(Hina, 224, 313, 10, "Hina / Naltar", true);
        add(Amin, 580, 245, 11, "Amin / Nagar", true);
    } else if (p.area == 1) {
        add(OrchardRoad, 57, 466, -5, "Apricot Terraces", true);
        add(Weaver, 173, 280, 4, "Saira");
        add(Carpenter, 284, 354, 5, "Mir", true);
        if (p.stage <= 5) add(Wisp, 484, 261, 7, "River Wisp", true);
        add(Relay, 721, 185, -4, "Signal tower");
        add(PassRoad, 810, 52, -5, "Glacier Pass");
        if (!(p.patches & bit)) add(Chest1, 845, 268, -7, "Stitched chest");
        if (!(p.fruits & bit)) add(Fruit1, 202, 373, -2, "Apricots");
        if (!(p.extras & bit)) add(Optional1, 815, 151, 6, "Restless shale", true);
        add(Stone1, 114, 398, -3, "Price board");
        add(Zohra, 238, 310, 13, "Zohra / Skardu", true);
    } else {
        add(MarketRoad, 53, 469, -5, "River Bazaar", true);
        if (p.stage <= 8) add(Owl, 187, 145, 8, "Frost Owl");
        add(Hut, 132, 137, -3, "Shepherd's hut");
        if (p.stage <= 9) add(Warden, 722, 130, 9, "Snow Warden", true);
        add(Spring, 798, 130, -4, "Glacial spring");
        if (!(p.patches & bit)) add(Chest2, 504, 133, -7, "Stitched chest");
        if (!(p.fruits & bit)) add(Fruit2, 677, 335, -2, "Apricots");
        if (!(p.extras & bit)) add(Optional2, 359, 238, 7, "Ice wisp", true);
        add(Stone2, 408, 344, -3, "Pass marker");
        add(Mina, 246, 392, 12, "Mina / Diamer", true);
    }
    field::nearId = -1;
}
void enter(int area, Vector2 spawn) {
    p.area = area;
    field::enter(area, spawn);
    populate();
    screen = Explore;
    intro = 2.2f;
    fade = .28f;
    toastTime = 0;
    guideActive = false;
    save();
}
void step() {
    ++p.stage;
    populate();
    save();
}
void dialog(std::initializer_list<Page> script, After action = Walk) {
    pages = script;
    indexPage = 0;
    after = action;
    pageTime = 0;
    screen = Talk;
    field::resetPath();
    sound(Accept);
}
void newGame() {
    p = Progress{};
    sprint = false;
    enter(0, p.pos);
    dialog({{0, "Leo",
             "My first day in Gilgit-Baltistan! Pip, which way to the water keeper? I promised to deliver "
             "this letter."},
            {3, "Baba Karim",
             "Welcome, Leo! Come see our water channel. Take this GB map, too. My friends will stamp it as "
             "you travel."}});
}
void beginBattle() {
    before = p.party;
    battle::start(foe, p.party);
    screen = Fight;
    fade = .23f;
    sound(Rumble);
}
void finishPages() {
    screen = Explore;
    switch (after) {
    case OpenRoute:
        atlasOpen(requestedRoute);
        break;
    case Combat:
        beginBattle();
        break;
    case Channel:
    case Lantern:
        puzzle::start(after == Lantern);
        screen = Challenge;
        break;
    case Finale:
        screen = Ending;
        endTimer = 0;
        fade = .4f;
        sound(Win);
        break;
    default:
        break;
    }
}
void battleRequest(int enemy, int optional = -1) {
    foe = enemy;
    side = optional;
    if (side >= 0) {
        dialog({{6 + enemy, "Wild spirit",
                 "A stray spirit challenges Pip! Win this optional spar to earn two apricots. You can flee "
                 "at any time."}},
               Combat);
    } else if (enemy == 0) {
        dialog(
            {{6, "Shale Imp", "I was taking a nap. Then your water tickled my toes!"},
             {0, "Leo", "Go easy, Pip. A friendly spar should wake it up."},
             {2, "Pip's tip",
              "Pick Strike. Press Z or tap when the marker reaches green to hit or block. Gold is perfect!"}},
            Combat);
    } else if (enemy == 1) {
        dialog({{7, "River Wisp",
                 "I caught a voice in the river. It asked for help. Can you hear it above my waves?"},
                {0, "Leo", "Two ripples! Watch for a second block, Pip."}},
               Combat);
    } else if (enemy == 2) {
        dialog(
            {{8, "Frost Owl", "I guard the Warden's letters. Prove you can carry one through a storm."},
             {2, "Pip's tip", "Guard charges two bars. At three bars, pick Pip for a powerful team attack!"}},
            Combat);
    } else {
        dialog(
            {{9, "Snow Warden", "Every year the ice pulls farther back. I will keep what remains up here."},
             {0, "Leo", "The villages need water. Read what the villages promised. Please!"},
             {9, "Snow Warden", "Then stand your ground, young traveller."}},
            Combat);
    }
}
void interact(int id) {
    if (id < 0) return;
    guideActive = false;
    field::resetPath();
    toastTime = 0;
    if (id >= Chest0 && id <= Chest2) {
        p.patches |= 1 << p.area;
        populate();
        save();
        sound(Pickup);
        const char* names[] = {"sun", "river", "peak"};
        dialog({{0, "Leo",
                 string("A ") + names[p.area] + " patch! The stitching matches the rugs at the bazaar. " +
                     to_string(countBits(p.patches)) + " of 3 found."},
                {2, "Pip's tip", "Bring all three to Saira at the River Bazaar for a woven sash."}});
        return;
    }
    if (id >= Fruit0 && id <= Fruit2) {
        p.fruits |= 1 << p.area;
        p.party.fruit += 2;
        populate();
        save();
        sound(Pickup);
        notice("Dried apricots  +2");
        return;
    }
    if (id >= Hina && id <= Zohra) {
        requestedRoute = id - Hina;
        const Page guides[] = {{10, "Hina",
                                "Looking for adventure? I coach skiers in Naltar. Come with me through "
                                "Ghizer to the polo ground at Shandur!"},
                               {11, "Amin",
                                "My carving tools and I are heading north. Meet Rafi at Rakaposhi first. "
                                "Then come find me at Baltit Fort."},
                               {12, "Mina",
                                "Have you tried wildlife photography? I'll lend you a camera at Fairy "
                                "Meadows. We'll take it to Deosai, too."},
                               {13, "Zohra",
                                "I brought my cooking pot all the way from Skardu. Come see how we make "
                                "balay back home. I'll give you a stamp!"}};
        dialog({guides[requestedRoute]}, OpenRoute);
        return;
    }
    if (id >= Optional0 && id <= Optional2) {
        battleRequest(p.area == 1 ? 0 : 1, p.area);
        return;
    }
    switch (id) {
    case Keeper:
        if (p.stage == 0) {
            step();
            dialog({{3, "Baba Karim",
                     "No water since sunrise. Even the mill has gone quiet. What's in that letter?"},
                    {0, "Leo",
                     "A water-sharing plan, signed by every village along the river. It needs the seal of "
                     "the Snow Warden."},
                    {3, "Baba Karim",
                     "First, turn the channel stones by the little bridge. Then follow the water uphill. "
                     "Take Pip."}});
        } else {
            p.party.hp = p.party.maxHp;
            save();
            sound(Heal);
            dialog({{3, "Baba Karim",
                     p.stage == 11 ? "Listen! The mill is singing again. The first bag of flour is yours."
                                   : "Sit in the shade a moment. A cup of tea and you'll be ready for the "
                                     "trail. Your health is full."}});
        }
        break;
    case Gate:
        if (p.stage == 1)
            dialog(
                {{0, "Leo",
                  "These channel stones have slipped. I'll turn them until the water can reach the fields."}},
                Channel);
        else
            dialog({{0, "Leo",
                     p.stage == 0 ? "I should deliver the letter to Baba Karim first."
                                  : "The stones are lined up. I can hear water running underneath."}});
        break;
    case Imp:
    case Wisp:
    case Owl:
    case Warden:
        if (goal() == id)
            battleRequest(id == Imp ? 0 : id == Wisp ? 1 : id == Owl ? 2 : 3);
        else
            dialog({{0, "Leo", string("Before we do that, Pip... ") + objective[p.stage] + "."}});
        break;
    case BazaarRoad:
        if (p.stage < 3)
            dialog({{0, "Leo", "The path is blocked by loose shale. Let's help the orchard first."}});
        else {
            if (p.stage == 3) step();
            enter(1, {99, 436});
        }
        break;
    case OrchardRoad:
        enter(0, {771, 108});
        break;
    case Carpenter:
        if (p.stage == 4) {
            step();
            dialog({{5, "Mir", "The bridge is sound. It's the water underneath that's in a temper."},
                    {5, "Mir",
                     "Calm that wisp and light the three signal lanterns across the river. The owl will see "
                     "you coming."}});
        } else
            dialog({{5, "Mir",
                     "I replaced every board in this bridge. Except that one Pip keeps trying to eat."}});
        break;
    case Relay:
        if (p.stage == 6)
            dialog({{0, "Leo", "Somebody's flashing a pattern from the pass. Let's send it back!"}}, Lantern);
        else
            dialog({{0, "Leo",
                     p.stage < 6 ? "The signal glass is misted over. The river needs to settle."
                                 : "Three lights. The way to the pass is clear."}});
        break;
    case PassRoad:
        if (p.stage < 7)
            dialog({{0, "Leo", "It's too dark to climb without the tower lights."}});
        else {
            if (p.stage == 7) step();
            enter(2, {115, 441});
        }
        break;
    case MarketRoad:
        enter(1, {779, 119});
        break;
    case Spring:
        if (p.stage == 10) {
            // Commit the final stage only when the ending is dismissed.
            dialog({{9, "Snow Warden", "The seal is yours. Open the spring, and take only your share."},
                    {0, "Leo", "One turn for each village. And a little for the wild apricot trees."},
                    {2, "Pip", "Baa!"}},
                   Finale);
        } else
            dialog({{0, "Leo",
                     p.stage == 11 ? "There it goes, all the way down to Karim's mill."
                                   : "The spring is locked under a sheet of blue ice."}});
        break;
    case Baker:
        if (!p.party.fruit) {
            p.party.fruit = 2;
            save();
            dialog({{4, "Zara", "Your satchel's empty! Here, have two dried apricots from our roof."}});
        } else
            dialog({{4, "Zara",
                     "Here in Gilgit-Baltistan we dry our apricots on sunny roofs. Eat an apricot in a fight "
                     "to recover half your health."}});
        break;
    case Weaver:
        if (p.patches == 7 && !p.sash) {
            p.sash = 1;
            p.party.maxHp += 6;
            p.party.hp = p.party.maxHp;
            save();
            populate();
            sound(Heal);
            dialog({{4, "Saira",
                     "Sun, river and peak! My mother stitched these. Let me sew them onto your sash."},
                    {0, "Woven sash", "Maximum health increased by 6. Health restored!"}});
        } else
            dialog({{4, "Saira",
                     p.sash ? "That sash looks better on you than on my loom!"
                            : "I've lost three embroidered patches. Find a stitched chest on each trail, and "
                              "I'll make you a sash."}});
        break;
    case Hut:
        p.party.hp = p.party.maxHp;
        save();
        sound(Heal);
        dialog({{0, "Shepherd's hut",
                 "A banked fire, a wool blanket and two cups of hot tea. Health restored."}});
        break;
    case Stone0:
        dialog({{0, "Orchard trail",
                 "West to the headgate. East to the River Bazaar. Look behind the apricot trees for a "
                 "stitched chest."}});
        break;
    case Stone1:
        dialog({{0, "Market board",
                 "Today's special: walnut cake. Payment accepted in coins, wool or a very good story."}});
        break;
    case Stone2:
        dialog(
            {{0, "Pass marker",
              "Karakoram trail. Left fork to the shepherd's hut. Follow the tracks uphill to the spring."}});
        break;
    default:
        break;
    }
}
void battleDone(int result) {
    screen = Explore;
    fade = .22f;
    if (result == -1) {
        screen = Defeat;
        choice = 0;
        return;
    }
    if (result == 2) {
        p.party = before;
        notice("Back on the trail");
        return;
    }
    if (side >= 0) {
        p.extras |= 1 << side;
        p.party.fruit += 2;
        populate();
        save();
        dialog({{2, "Friendly spar",
                 "Pip wins two dried apricots! Open your journal to eat one if you need health."}});
        return;
    }
    auto& a = p.party;
    a.level++;
    a.maxHp += 5;
    a.hp = a.maxHp;
    a.fruit++;
    step();
    Page level = {0, "Leo   /   Level " + to_string(a.level),
                  "Maximum health +5. Health restored! Pip found a dried apricot."};
    switch (foe) {
    case 0:
        dialog({level,
                {6, "Shale Imp",
                 "Fine, I'll roll these stones off the path. Tell Mir at the bazaar his bridge is next!"}});
        break;
    case 1:
        dialog({level,
                {7, "River Wisp",
                 "The Snow Warden has closed the spring. Send a signal from the tower, across the bridge."}});
        break;
    case 2:
        dialog({level,
                {8, "Frost Owl",
                 "The Warden sent a hundred letters warning us about the shrinking ice. Not one came back."},
                {0, "Leo", "I've got an answer from every village in this bag. Let's get to the spring."}});
        break;
    case 3:
        dialog({level,
                {9, "Snow Warden",
                 "You fixed the leaks and agreed to take turns? I thought nobody had read my letters."},
                {0, "Leo", "They read them together. Now, will you lend us your seal?"},
                {9, "Snow Warden", "Take it to the blue crystal beside the spring."}});
        break;
    }
}
void titleChoice(int i) {
    sound(Accept);
    if (i == 0 && hasSave) {
        p = saved;
        enter(p.area, p.pos);
    } else if (i == (hasSave ? 1 : 0)) {
        if (hasSave) {
            screen = Replace;
            choice = 0;
        } else
            newGame();
    } else {
        screen = Guide;
        fromHelp = Title;
    }
}
void keyChoice(const Input& in, int n) {
    if (in.left || in.up || in.right || in.down) {
        choice = (choice + (in.left || in.up ? n - 1 : 1)) % n;
        sound(Move);
    }
}
int titleY() {
    return hasSave ? 153 : 181;
}
void titleUpdate(const Input& in) {
    const int count = hasSave ? 3 : 2;
    keyChoice(in, count);
    if (in.ok)
        titleChoice(choice);
    else if (in.tap) {
        if (inside(in, 467, 6, 40, 28)) {
            audio::toggle();
            return;
        }
        for (int i = 0; i < count; i++)
            if (inside(in, 175, titleY() + 29 * i, 162, 29)) {
                titleChoice(i);
                return;
            }
    }
}
void drawTitle() {
    art::titleSky(timeNow);
    int y = 23 + int(std::sin(timeNow * 2) * 1.5f);
    art::logo(y);
    for (int i = 0; i < 3; i++) {
        float glitter = std::sin(timeNow * 2.5f + 2.1f * i);
        if (glitter > .4f) sparkle(90 + 163 * i, y + 6 + (i == 1 ? 27 : 0), int(5 * glitter), WHITE);
    }
    DrawRectangleGradientV(0, 140, W, 148, BLANK, Color{23, 18, 54, 175});
    if (hasSave) {
        string where = string(areaName[saved.area]) + "  /  Lv " + to_string(saved.party.level) + "  /  " +
                       to_string(tour::collected(saved.stamps)) + " stamps";
        int w = width(where) + 20;
        panel(256 - w / 2, 129, w, 20, ink, mint);
        label(where, 256, 134, 10, mint, true);
    }
    for (int j = 0; j < (hasSave ? 3 : 2); j++) {
        int item = j - (hasSave ? 1 : 0);
        art::button(175, titleY() + 29 * j, 162, 26,
                    item < 0    ? "Continue"
                    : item == 0 ? "New Journey"
                                : "How to Play",
                    j == choice);
    }
    panel(8, 7, 30, 22, deep, steel);
    for (int dx : {-1, 1})
        for (int dy : {-1, 1}) {
            DrawRectangle(23 + dx * 7 - (dx > 0 ? 5 : 0), 18 + dy * 6, 6, 2, cream);
            DrawRectangle(23 + dx * 7, 18 + dy * 6 - (dy > 0 ? 4 : 0), 2, 6, cream);
        }
    panel(468, 7, 36, 22, deep, steel);
    label(audio::muted ? "Off" : "On", 490, 13, 10, cream, true);
    for (int i = 0; i < 3; i++)
        DrawRectangle(474 + i * 3, 19 - i * 3, 2, 3 + i * 3, audio::muted ? rose : mint);
    label("G I L G I T  -  B A L T I S T A N", 256, 263, 10, ink, true);
    label("G I L G I T  -  B A L T I S T A N", 256, 262, 10, cream, true);
}
void drawHelp() {
    DrawRectangle(0, 0, W, H, Fade(ink, .64f));
    panel(48, 15, 416, 258);
    label("TRAIL GUIDE", 256, 29, 16, gold, true);
    const char* lines[][2] = {{"Move", "Arrows / WASD or tap the trail"},
                              {"Talk / inspect", "Z, Space, Enter or tap a character"},
                              {"Sprint / hop", "Hold Shift or tap Sprint   /   C to hop"},
                              {"Local map", "Tap the circle for places and paths"},
                              {"Travel in GB", "B or GB Map   /   Collect 19 stamps"},
                              {"Find your goal", "G or tap the gold task to walk there"},
                              {"Journal", "Esc, X or tap the menu icon"},
                              {"In combat", "Tap or press Z in green. Gold is perfect!"},
                              {"Pip rush", "Charge with strikes, guards and blocks"},
                              {"Sound / full screen", "M / F"}};
    for (int j = 0; j < 10; j++) {
        int y = 53 + j * 17;
        label(lines[j][0], 68, y, 10, mint);
        label(lines[j][1], 202, y);
    }
    art::button(196, 234, 120, 26, "Back", true);
}
void drawDialog() {
    auto& page = pages[indexPage];
    int y = field::player.y - field::camera.y > 201 ? 30 : 193;
    panel(14, y, 484, 83);
    panel(21, y + 8, 62, 66, {51, 52, 82, 255}, steel);
    // Keep tall guardian portraits inside their frame.
    BeginScissorMode(24, y + 11, 56, 60);
    sprite(page.row, int(timeNow * 2) % 2, 52, y + 67, page.row == 9 ? 1 : 1.36f);
    EndScissorMode();
    label(page.who, 94, y + 9, 12, gold);
    size_t start = 0;
    for (int j = 0; start < page.text.size() && j < 3; j++) {
        size_t end = page.text.size();
        while (end > start && width(page.text.substr(start, end - start)) > 382) {
            size_t space = page.text.rfind(' ', end - 1);
            if (space <= start || space == string::npos) break;
            end = space;
        }
        label(page.text.substr(start, end - start), 94, y + 27 + 14 * j);
        start = end + 1;
    }
    for (int j = 0; j < int(pages.size()); j++)
        DrawRectangle(94 + 8 * j, y + 70, 5, 3, indexPage == j ? gold : steel);
    label(indexPage + 1 == int(pages.size()) ? "OK" : "Next", 452, y + 65, 10, mint, true);
    art::arrow(479 + int(std::sin(timeNow * 6)), y + 70, 1, gold);
}
int lockedRoad() {
    return p.area == 0 && p.stage < 3 ? BazaarRoad : p.area == 1 && p.stage < 7 ? PassRoad : -1;
}
void guideTo(int id) {
    if (id < 0) return;
    if (id == lockedRoad()) {
        sound(Cancel);
        return;
    }
    screen = Explore;
    field::guide(id);
    guideActive = true;
    intro = 0;
    sound(Accept);
}
string taskName() {
    if (p.stage == 11 && goal() == Weaver) return "Return to Saira";
    if (p.stage == 11 && p.stamps != tour::all)
        return "GB stamps   " + to_string(tour::collected(p.stamps)) + "/19";
    if (p.stage != 11 && p.area < stageArea[p.stage]) return string("Go to ") + areaName[p.area + 1];
    return objective[p.stage];
}
void drawFieldHud() {
    compass::draw(timeNow, lockedRoad());
    panel(7, 255, 78, 26, deep, gold);
    label("GB Map", 46, 263, 10, gold, true);
    panel(427, 255, 78, 26, fast ? gold : deep, fast ? cream : mint);
    for (int x : {437, 443})
        art::arrow(x, 267, 1, fast ? ink : mint);
    label("Sprint", 473, 263, 10, fast ? ink : cream, true);
    const auto& a = p.party;
    panel(7, 6, 134, 26, deep, steel);
    art::heart(21, 19);
    label(to_string(a.hp) + "/" + to_string(a.maxHp), 31, 14, 10, cream);
    art::fruit(81, 19);
    label(to_string(a.fruit), 91, 14, 10, gold);
    label("Lv" + to_string(a.level), 113, 14, 10, mint);
    panel(473, 6, 32, 26, deep, cream);
    for (int j = 0; j < 3; j++)
        DrawRectangle(481, 13 + j * 5, 16, 2, cream);
    string task = taskName();
    int w = width(task) + 28;
    panel(466 - w, 6, w, 26, deep, gold);
    if (goal() >= 0)
        art::arrow(478 - w, 19, 1, guideActive ? mint : gold);
    else
        sparkle(478 - w, 19, 4, mint);
    label(task, 486 - w, 14, 10, gold);
    if (intro > 0 && p.stage != 0) {
        string name = areaName[p.area];
        int sw = width(name, 16) + 36;
        int x = field::player.x - field::camera.x < W / 2 ? W - sw - 9 : 9;
        panel(x, 42, sw, 33);
        label(name, x + sw / 2, 50, 16, cream, true);
    }
    string line;
    if (toastTime > 0)
        line = toast;
    else if (guideActive)
        line = "Following the trail   /   Move to stop";
    else if (field::nearId >= 0) {
        for (auto& a : field::actors)
            if (a.id == field::nearId) line = "Z   /   " + a.name;
    } else if (p.stage == 0)
        line = "Arrows to move    /    Tap a person to talk";
    else if (p.stage == 1)
        line = "G or tap the gold task to walk there";
    if (!line.empty()) {
        int size = width(line) + 24;
        panel(256 - size / 2, 257, size, 24, deep, mint);
        label(line, 256, 264, 10, cream, true);
    }
}
void journalOpen() {
    field::resetPath();
    guideActive = false;
    screen = Journal;
    choice = 0;
    save();
    sound(Accept);
    selectedPin = -1;
}
void atlasOpen(int route) {
    field::resetPath();
    guideActive = false;
    fromMap = screen;
    screen = Travel;
    save();
    tour::open(p.stamps, route);
    sound(Accept);
}
void journalAction(int i) {
    sound(Accept);
    auto& a = p.party;
    switch (i) {
    case 0:
        screen = Explore;
        break;
    case 1:
        atlasOpen();
        break;
    case 2:
        if (a.fruit && a.hp < a.maxHp) {
            --a.fruit;
            a.hp = std::min(a.maxHp, a.hp + (a.maxHp + 1) / 2);
            save();
            sound(Heal);
        } else
            sound(Cancel);
        break;
    case 3:
        screen = Guide;
        fromHelp = Journal;
        break;
    case 4:
        audio::toggle();
        break;
    case 5:
        screen = Title;
        choice = 0;
        fade = .24f;
        break;
    }
}
constexpr Rectangle mapRect = {27, 60, 288, 162};
int pinX(const field::Actor& a) {
    return int(mapRect.x + a.x * mapRect.width / field::MW);
}
int pinY(const field::Actor& a) {
    return int(mapRect.y + a.y * mapRect.height / field::MH);
}
void journalUpdate(const Input& in) {
    if (in.atlas) {
        atlasOpen();
        return;
    }
    if (in.back || in.menu) {
        screen = Explore;
        sound(Cancel);
        return;
    }
    if (in.tap) {
        for (int j = 0; j < 6; j++)
            if (inside(in, 330, 81 + j * 27, 158, 27)) {
                choice = j;
                journalAction(j);
                return;
            }
        int best = 14 * 14;
        for (const auto& a : field::actors) {
            int dx = pinX(a) - in.x, dy = pinY(a) - in.y;
            if (dx * dx + dy * dy < best) {
                best = dx * dx + dy * dy;
                selectedPin = a.id;
            }
        }
        if (best < 14 * 14) {
            guideTo(selectedPin);
            return;
        }
        if (inside(in, 26, 228, 289, 29)) {
            if (selectedPin < 0 && goal() < 0)
                atlasOpen();
            else
                guideTo(selectedPin >= 0 ? selectedPin : goal());
        }
    } else {
        if (in.left || in.right) {
            const int n = int(field::actors.size());
            int i = 0;
            for (int j = 0; j < n; j++)
                if (field::actors[j].id == selectedPin) i = j;
            if (selectedPin >= 0) i = (i + (in.right ? 1 : n - 1)) % n;
            selectedPin = field::actors[i].id;
            sound(Move);
        } else if (in.up || in.down) {
            selectedPin = -1;
            keyChoice(in, 6);
        } else if (in.ok) {
            if (selectedPin >= 0)
                guideTo(selectedPin);
            else
                journalAction(choice);
        }
    }
}
void drawJournal() {
    DrawRectangle(0, 0, W, H, Fade(ink, .65f));
    panel(12, 12, 488, 264);
    label(areaName[p.area], 27, 27, 16, gold);
    label("Leo  /  Lv " + to_string(p.party.level), 334, 23, 12, cream);
    art::heart(340, 49);
    label(to_string(p.party.hp) + " / " + to_string(p.party.maxHp), 352, 44);
    art::fruit(420, 49);
    label(to_string(p.party.fruit), 431, 44, 10, gold);
    panel(24, 57, 294, 168, ink, steel);
    field::mapView(mapRect);
    for (auto& a : field::actors) {
        int x = pinX(a), y = pinY(a);
        DrawCircle(x, y, a.quest ? 6 : 4, ink);
        if (a.id == lockedRoad()) {
            compass::lock(x, y);
            continue;
        }
        Color c = compass::color(a, false);
        if (a.quest)
            label("!", x, y - 5, 10, gold, true);
        else if (a.row >= 10)
            sparkle(x, y, 4, mint);
        else
            DrawRectangle(x - 2, y - 2, 5, 5, c);
    }
    int x = int(mapRect.x + field::player.x * mapRect.width / field::MW),
        y = int(mapRect.y + field::player.y * mapRect.height / field::MH);
    DrawCircle(x, y, 4, ink);
    DrawCircle(x, y, 3, mint);
    DrawCircleLines(x, y, 6 + int(std::sin(timeNow * 5)), WHITE);
    string pinName;
    for (auto& a : field::actors)
        if (a.id == selectedPin) {
            DrawCircleLines(pinX(a), pinY(a), 8, gold);
            DrawCircleLines(pinX(a), pinY(a), 9, ink);
            pinName = a.name;
        }
    if (pinName.empty()) {
        label("Tap a pin   /   Mint stars are local guides", 28, 232, 10, mint);
        label(taskName(), 28, 248, 10, gold);
    } else {
        bool locked = selectedPin == lockedRoad();
        label(pinName + (locked ? "  /  Locked" : ""), 28, 232, 10, locked ? LIGHTGRAY : gold);
        label(locked
                  ? (selectedPin == BazaarRoad ? "Calm the Shale Imp first" : "Light the signal tower first")
                  : "Z to visit   /   Up or Down for menu",
              28, 248, 10, locked ? LIGHTGRAY : mint);
    }
    for (int i = 0; i < 3; i++)
        art::patch(344 + i * 22, 68, i, p.patches & (1 << i));
    label(p.sash ? "Sash +6" : "Patches  " + to_string(countBits(p.patches)) + "/3", 407, 63, 10, cream);
    string options[] = {"Resume",
                        "GB Map   " + to_string(tour::collected(p.stamps)) + "/19",
                        p.party.hp == p.party.maxHp ? "Health full"
                        : !p.party.fruit            ? "No apricots"
                                                    : "Eat apricot",
                        "How to Play",
                        audio::muted ? "Sound off" : "Sound on",
                        "Save & Title"};
    for (int j = 0; j < 6; j++)
        art::button(330, 81 + j * 27, 155, 25, options[j], j == choice && selectedPin < 0);
    label(canSave ? "Progress saved locally" : "Session save only", 408, 251, 10, canSave ? mint : rose,
          true);
}
void drawConfirmation(bool retry) {
    DrawRectangle(0, 0, W, H, Fade(ink, .68f));
    panel(78, 84, 356, 120);
    label(retry ? "A stumble on the trail" : "Start a new journey?", 256, 102, 16, gold, true);
    label(retry ? "Retry with your supplies restored." : "Your current local save will be replaced.", 256,
          130, 10, cream, true);
    for (int j = 0; j < 2; j++)
        art::button(98 + 163 * j, 157, 153, 28,
                    retry ? (j ? "Leave" : "Retry") : (j ? "Start over" : "Cancel"), choice == j);
}
void drawEnding() {
    art::titleSky(timeNow);
    DrawRectangleGradientV(0, 0, W, H, Fade(ink, .45f), Fade(ink, .15f));
    panel(63, 43, 386, 198);
    label("THE WATER RETURNS", 256, 60, 20, gold, true);
    label("From the ice to the last apricot tree,", 256, 93, 10, cream, true);
    label("every village gets a turn.", 256, 108, 10, cream, true);
    sprite(0, int(timeNow * 2) % 2, 237, 175, 1.15f);
    sprite(2, 1 - int(timeNow * 2) % 2, 279, 175, 1.12f, true);
    for (int i = 0; i < 3; i++)
        art::patch(233 + i * 23, 189, i, p.patches & (1 << i));
    label("Lv " + to_string(p.party.level), 175, 184, 10, mint);
    label(p.sash ? "Sash" : "Patches", 305, 184, 10, mint);
    art::button(161, 207, 190, 25, "Explore the valley", true);
}
void update(float dt, const Input& in) {
    timeNow += dt;
    fade = std::max(0.f, fade - dt);
    switch (screen) {
    case Title:
        titleUpdate(in);
        break;
    case Replace:
    case Defeat: {
        bool retry = screen == Defeat;
        keyChoice(in, 2);
        bool choose = in.ok || in.back;
        if (in.back) choice = retry ? 1 : 0;
        if (in.tap)
            for (int i = 0; i < 2; i++)
                if (inside(in, 98 + i * 163, 157, 153, 28)) {
                    choose = true;
                    choice = i;
                }
        if (choose) {
            if (retry) {
                p.party = before;
                if (choice == 0)
                    beginBattle();
                else
                    screen = Explore;
            } else if (choice == 1)
                newGame();
            else
                screen = Title;
            choice = 0;
        }
        break;
    }
    case Guide:
        if (in.back || in.ok || in.tap || in.menu) {
            screen = fromHelp;
            sound(Cancel);
        }
        break;
    case Journal:
        journalUpdate(in);
        break;
    case Travel: {
        int old = p.stamps;
        if (tour::update(dt, in, p.party, p.stamps, sprint)) {
            screen = fromMap;
            sound(Cancel);
        }
        if (old != p.stamps) save();
        break;
    }
    case Explore: {
        toastTime -= dt;
        intro -= dt;
        saveTime += dt;
        if (in.atlas || (in.tap && inside(in, 0, 251, 91, 37))) {
            atlasOpen();
            break;
        }
        if (in.menu || in.back || compass::hit(in) || (in.tap && inside(in, 469, 0, 43, 37))) {
            journalOpen();
            break;
        }
        if ((in.tap && inside(in, 438 - width(taskName()), 4, width(taskName()) + 30, 30)) || in.guide) {
            if (goal() >= 0)
                guideTo(goal());
            else if (p.stamps != tour::all)
                atlasOpen();
            else
                journalOpen();
            break;
        }
        if (in.tap && inside(in, 6, 5, 137, 29)) {
            journalOpen();
            break;
        }
        if (field::nearId >= 0 && in.tap && in.y >= 257 && in.y < 281 && !guideActive && toastTime <= 0) {
            for (const auto& a : field::actors)
                if (a.id == field::nearId) {
                    int w = width("Z   /   " + a.name) + 24;
                    if (inside(in, 256 - w / 2, 257, w, 24)) {
                        interact(a.id);
                        return;
                    }
                }
        }
        Input motion = in;
        if (in.tap && inside(in, 422, 251, 90, 37)) {
            sprint = !sprint;
            motion.tap = false;
            sound(Move);
        }
        fast = motion.sprint = (sprint || in.sprint);
        if (motion.tap || in.dx != 0 || in.dy != 0) guideActive = false;
        int id = field::update(dt, motion);
        if (id >= 0) interact(id);
        if (saveTime > 3 && (int(field::player.x) != int(p.pos.x) || int(field::player.y) != int(p.pos.y)))
            save();
        break;
    }
    case Talk:
        pageTime += dt;
        if (pageTime > .08f && (in.ok || in.tap || in.back)) {
            sound(Move);
            pageTime = 0;
            if (++indexPage >= int(pages.size())) finishPages();
        }
        break;
    case Challenge: {
        int result = puzzle::update(dt, in);
        if (result < 0)
            screen = Explore;
        else if (result > 0) {
            step();
            if (p.stage == 2)
                dialog({{0, "Leo",
                         "A trickle! But a pile of shale is still blocking the main channel. Wait... it just "
                         "sneezed."}});
            else
                dialog({{5, "Mir",
                         "See that white flash on the ridge? The owl saw you! Look for the hut by the frozen "
                         "lake."}});
        }
        break;
    }
    case Fight: {
        int result = battle::update(dt, in, p.party);
        if (result) battleDone(result);
        break;
    }
    case Ending:
        endTimer += dt;
        if (endTimer > .6f && (in.tap || in.ok || in.back)) {
            p.stage = 11;
            enter(0, {202, 238});
            notice("The valley is yours to explore");
        }
        break;
    }
}
} // namespace
void init() {
    art::init();
    field::init();
    readSave();
}
bool inBattle() {
    return screen == Fight || (screen == Travel && tour::fighting());
}
void frame(float dt, Input in) {
    Screen previous = screen;
    update(dt, in);
#ifdef __EMSCRIPTEN__
    static bool first = true;
    if (first || previous != screen) {
        EM_ASM({ Module.onTitle = !!$0; }, screen == Title);
        first = false;
    }
#endif
    if (screen == Title || screen == Replace || (screen == Guide && fromHelp == Title)) {
        drawTitle();
        if (screen == Replace) drawConfirmation(false);
        if (screen == Guide) drawHelp();
    } else if (screen == Fight || screen == Defeat) {
        DrawTextureRec(art::arena, {0, float(p.area * H), W, H}, {0, 0}, WHITE);
        battle::draw(p.party);
        if (screen == Defeat) drawConfirmation(true);
    } else if (screen == Travel)
        tour::draw(timeNow, p.stamps, sprint || in.sprint);
    else if (screen == Ending)
        drawEnding();
    else {
        field::draw(timeNow);
        if (screen == Explore) drawFieldHud();
        if (screen == Talk) drawDialog();
        if (screen == Challenge) puzzle::draw(timeNow);
        if (screen == Journal) drawJournal();
        if (screen == Guide) drawHelp();
    }
    if (fade > 0) DrawRectangle(0, 0, W, H, Fade(ink, std::min(1.f, fade * 3.3f)));
#ifdef TEST_HOOKS
    EM_ASM(
        { Module.state = Array.prototype.slice.call(arguments); }, int(screen), p.stage, p.area,
        int(field::player.x), int(field::player.y), field::nearId, indexPage, p.party.hp, p.party.fruit,
        p.patches, p.sash, int(field::camera.x), int(field::camera.y), p.extras, p.stamps, fast,
        p.party.maxHp);
#endif
}
} // namespace game
