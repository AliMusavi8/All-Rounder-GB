#include "presentation.h"
#include <vector>
#include <cstdint>
#include <emscripten.h>
namespace audio {
bool muted = false;
static bool ready = false;
static Music music[2];
static int track = -1;
static Sound fx[Rumble + 1];

// Short non-musical game cues, generated once to avoid loading 13 tiny files.
static Sound effect(float from, float to, float length, float noise) {
    constexpr int rate = 24000;
    const int n = int(length * rate);
    std::vector<short> samples(n);
    float phase = 0, lp = 0;
    uint32_t seed = 1321;
    for (int i = 0; i < n; i++) {
        float t = float(i) / n;
        phase += 2 * PI * (from + (to - from) * t) / rate;
        seed = 1664525u * seed + 1013904223u;
        lp = .72f * lp + .28f * (float(seed >> 16) / 32768.f - 1);
        float env = std::min(1.f, t * 38) * (1 - t) * (1 - t);
        samples[i] = short(12500 * env * ((1 - noise) * std::sin(phase) + noise * lp * 2));
    }
    Wave wave{unsigned(n), rate, 16, 1, samples.data()};
    return LoadSoundFromWave(wave);
}
void init() {
    muted = EM_ASM_INT({
        try {
            return localStorage.getItem("gb.apricot.muted") == "1" ? 1 : 0;
        } catch (e) {
            return 0;
        }
    });
    InitAudioDevice();
    ready = IsAudioDeviceReady();
    if (!ready) return;
    music[0] = LoadMusicStream("assets/valley.mp3");
    music[1] = LoadMusicStream("assets/battle.mp3");
    for (auto& m : music)
        if (IsMusicValid(m)) {
            m.looping = true;
            SetMusicVolume(m, .44f);
        }
    fx[Move] = effect(810, 615, .075f, .05f);
    fx[Accept] = effect(540, 1150, .14f, 0);
    fx[Cancel] = effect(430, 146, .17f, .11f);
    fx[Hop] = effect(218, 699, .22f, 0);
    fx[Hit] = effect(176, 32, .22f, .65f);
    fx[Block] = effect(1070, 330, .17f, .45f);
    fx[Good] = effect(833, 1475, .25f, .08f);
    fx[Bad] = effect(282, 55, .5f, .27f);
    fx[Heal] = effect(320, 1480, .51f, 0);
    fx[Win] = effect(422, 1310, .6f, .04f);
    fx[Pickup] = effect(1050, 1900, .24f, 0);
    fx[Chime] = effect(1389, 1272, .47f, 0);
    fx[Rumble] = effect(85, 36, .9f, .74f);
    SetMasterVolume(muted ? 0.f : .8f);
}
void update(bool combat, bool activated) {
    if (!ready || !activated) return;
    int desired = combat ? 1 : 0;
    if (track != desired) {
        if (track >= 0 && IsMusicValid(music[track])) PauseMusicStream(music[track]);
        track = desired;
        if (IsMusicValid(music[track])) {
            if (GetMusicTimePlayed(music[track]) > 0)
                ResumeMusicStream(music[track]);
            else
                PlayMusicStream(music[track]);
        }
    }
    if (IsMusicValid(music[track])) UpdateMusicStream(music[track]);
}
void toggle() {
    muted = !muted;
    EM_ASM(
        {
            try {
                localStorage.setItem("gb.apricot.muted", $0 ? "1" : "0");
            } catch (e) {
            }
        },
        muted);
    if (ready) SetMasterVolume(muted ? 0.f : .8f);
}
} // namespace audio
void sound(Sfx id) {
    if (audio::ready && !audio::muted) PlaySound(audio::fx[id]);
}
