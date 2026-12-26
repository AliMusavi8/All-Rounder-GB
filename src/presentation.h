#pragma once
#include "common.h"
namespace art {
extern Texture2D landscape, arena;
void init();
void logo(int y);
void titleSky(float t);
void fruit(int x, int y);
void heart(int x, int y);
void patch(int x, int y, int id, bool on);
void arrow(int x, int y, int sign, Color c);
void button(int x, int y, int w, int h, const std::string& s, bool selected);
} // namespace art
namespace audio {
extern bool muted;
void init();
void update(bool combat, bool activated);
void toggle();
} // namespace audio
