#pragma once
#include "raylib.h"
#include <string>
#include <cmath>
#include <algorithm>
constexpr int W = 512, H = 288;
struct Input {
    bool left = false, right = false, up = false, down = false; // pressed
    bool ok = false, back = false, menu = false, jump = false;  // pressed
    float dx = 0, dy = 0;                                       // held directions
    bool guide = false, mute = false;
    bool sprint = false, atlas = false;
    bool tap = false;
    int x = 0, y = 0; // virtual coords
};
struct Party {
    int hp = 28, maxHp = 28, fruit = 3, level = 1, xp = 0;
};
enum Sfx { Move, Accept, Cancel, Hop, Hit, Block, Good, Bad, Heal, Win, Pickup, Chime, Rumble };
void sound(Sfx id);
constexpr Color cream = {255, 242, 200, 255}, gold = {255, 199, 88, 255}, mint = {119, 241, 207, 255},
                ink = {33, 26, 54, 255}, rose = {255, 124, 116, 255};
// UI functions at logical pixels. font size is full height, use 10 for normal, 12/16 for large.
void label(const std::string& s, int x, int y, int size = 10, Color c = cream, bool centered = false);
int width(const std::string& s, int size = 10);
void panel(int x, int y, int w, int h, Color fill = {34, 31, 61, 248}, Color border = gold);
void sprite(int row, int frame, float feetX, float feetY, float scale = 1, bool flip = false,
            Color tint = WHITE);
void shadow(float x, float y, float radius = 14);
void sparkle(float x, float y, int r, Color c);
bool inside(const Input& in, int x, int y, int w, int h);
