#pragma once
#include "field.h"

namespace compass {
Color color(const field::Actor& a, bool locked);
bool hit(const Input& in);
void draw(float t, int lockedId);
void lock(int x, int y);
} // namespace compass
