#include "presentation.h"
#include "adventure.h"
#include <emscripten.h>

static Input input() {
    Input i;
    // A quick press and release can both arrive before the next browser frame.
    bool keys[512]{};
    while (int key = GetKeyPressed()) {
        if (key > 0 && key < 512) keys[key] = true;
    }
    bool pad = IsGamepadAvailable(0);
    auto pressed = [&](int b) { return pad && IsGamepadButtonPressed(0, b); };
    auto held = [&](int b) { return pad && IsGamepadButtonDown(0, b); };
    auto down = [&](int a, int b, int button) {
        return keys[a] || keys[b] || IsKeyDown(a) || IsKeyDown(b) || held(button);
    };
    auto edge = [&](int a, int b, int button) { return keys[a] || keys[b] || pressed(button); };
    i.left = edge(KEY_LEFT, KEY_A, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
    i.right = edge(KEY_RIGHT, KEY_D, GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
    i.up = edge(KEY_UP, KEY_W, GAMEPAD_BUTTON_LEFT_FACE_UP);
    i.down = edge(KEY_DOWN, KEY_S, GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    i.dx = down(KEY_RIGHT, KEY_D, GAMEPAD_BUTTON_LEFT_FACE_RIGHT) -
           down(KEY_LEFT, KEY_A, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
    i.dy = down(KEY_DOWN, KEY_S, GAMEPAD_BUTTON_LEFT_FACE_DOWN) -
           down(KEY_UP, KEY_W, GAMEPAD_BUTTON_LEFT_FACE_UP);
    if (pad && i.dx == 0 && i.dy == 0) {
        float x = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X),
              y = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);
        if (x * x + y * y > .12f) {
            i.dx = x;
            i.dy = y;
        }
    }
    i.ok = edge(KEY_Z, KEY_ENTER, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || keys[KEY_SPACE];
    i.back = edge(KEY_ESCAPE, KEY_X, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
    i.menu = keys[KEY_P] || pressed(GAMEPAD_BUTTON_MIDDLE_RIGHT);
    i.jump = keys[KEY_C] || pressed(GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
    i.guide = keys[KEY_G];
    i.sprint =
        IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) || held(GAMEPAD_BUTTON_RIGHT_TRIGGER_1);
    i.atlas = keys[KEY_B] || pressed(GAMEPAD_BUTTON_RIGHT_FACE_UP);
    i.mute = keys[KEY_M];
    const int tap = EM_ASM_INT({
        const t = Module.tap | 0;
        Module.tap = 0;
        return t;
    });
    if (tap > 0) {
        i.tap = true;
        i.x = (tap - 1) & 1023;
        i.y = (tap - 1) >> 10;
    }
    return i;
}
static void frame() {
    static bool active = false;
    Input in = input();
    if (in.tap || in.ok || in.back || in.dx || in.dy || in.mute) active = true;
    if (in.mute) audio::toggle();
    float dt = std::min(GetFrameTime(), .075f);
    BeginDrawing();
    ClearBackground(ink);
    game::frame(dt, in);
    EndDrawing();
    static bool firstFrame = true;
    if (firstFrame) {
        EM_ASM({ Module.firstFrame(); });
        firstFrame = false;
    }
    audio::update(game::inBattle(), active);
}
int main() {
    InitWindow(W, H, "All-Rounder GB");
    if (!IsWindowReady() || !EM_ASM_INT({ return !!Module.ctx; })) {
        EM_ASM({ Module.graphicsError(); });
        return 1;
    }
    SetExitKey(KEY_NULL);
    audio::init();
    game::init();
    emscripten_set_main_loop(frame, 0, 1);
}
