#pragma once
#include "common.h"

namespace sports {
void start(int kind);
int update(float dt, const Input& in);
void draw(float time);
} // namespace sports
