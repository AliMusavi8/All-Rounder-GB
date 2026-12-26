#pragma once
#include "common.h"

// Stamps are stored in the save slot. IDs follow the order of the scene sheets.
namespace tour {
constexpr int count = 19, all = (1 << count) - 1;
int collected(int stamps);
int bonus(int stamps);
bool valid(int stamps);
void open(int stamps, int route = -1);
bool fighting();
// Returns true to leave the map. The calling game saves after a stamp changes.
bool update(float dt, const Input& in, Party& party, int& stamps, bool& sprint);
void draw(float time, int stamps, bool sprint);
} // namespace tour
