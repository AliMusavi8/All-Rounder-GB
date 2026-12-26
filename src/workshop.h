#pragma once
#include "common.h"

namespace workshop {
void start(int kind);
int update(float dt, const Input& in);
void draw(float time);
} // namespace workshop
