#pragma once
#include "common.h"
#include <vector>
namespace field {
constexpr int MW = 896, MH = 504;
struct Actor {
    int id; // user id, globally unique >=0
    float x, y;
    int row; // sprite row, -1 invisible, -2 fruit, -3 signpost, -4 glowing crystal, -5 exit, -6 valve, -7
             // chest
    std::string name;   // short action verb or name
    bool quest = false; // floating ! marker
    bool flip = false;
};
extern std::vector<Actor> actors;
extern Vector2 player, camera; // world coords; camera is top left
extern int nearId;             // closest interactable (-1 none)
void init(); // load assets/field0.png..field2.png (896x504), maps/ground.bin (448x252 grid of 2px,
             // 0 blocked,1 walkable)
void enter(int area, Vector2 spawn);   // area 0-2
int update(float dt, const Input& in); // returns actor id on interact else -1
void draw(float time);                 // world only incl animated markers, no HUD, no text prompts
void resetPath();                      // cancel movement if interrupted
void guide(int id);
Texture2D mapTexture();
void mapView(Rectangle dest);
} // namespace field
