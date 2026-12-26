#pragma once
#include "common.h"

namespace outdoors {
void start(bool photo, int kind);
int update(float dt, const Input& in);
void draw(Texture2D sheet, Rectangle scene);
} // namespace outdoors
