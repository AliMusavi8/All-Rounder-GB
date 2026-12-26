#pragma once
#include "common.h"
namespace battle {
void start(int foe, Party& party);                   // 0..3 story, 4..7 Passu, Kachura, Katpana, Khunjerab
int update(float dt, const Input& in, Party& party); // 0 ongoing, 1 victory, -1 defeat, 2 fled
void draw(const Party& party);                       // parent draws landscape first
} // namespace battle
