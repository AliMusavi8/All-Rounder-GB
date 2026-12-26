#pragma once
#include "common.h"

namespace puzzle {
void start(int kind);
int update(float dt, const Input& in);
void draw(float time);
} // namespace puzzle
