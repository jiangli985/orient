#include "audio.h"
#include "raylib.h"

namespace audio {
namespace {
Music music{};
// 跳过这首 MP3 首尾的静音，保留乐曲的自然收尾。
constexpr float loop_start = 1.85F;
constexpr float loop_end = 316.2F;
Sound effects[EffectCount]{};
}

void init() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    music = LoadMusicStream("asset/audio/M800002RTjwE4ClFel.mp3");
    if (IsMusicValid(music)) {
        music.looping = true;
        SetMusicVolume(music, 0.15F);
        PlayMusicStream(music);
        SeekMusicStream(music, loop_start);
    }

    auto load = [](Effect effect, const char* name, float volume) {
        effects[effect] = LoadSound(TextFormat("asset/audio/%s.wav", name));
        SetSoundVolume(effects[effect], volume);
    };
    load(Confirm, "confirm", 0.23F);
    load(Shot, "shot", 0.045F);
    load(Break, "break", 0.29F);
    load(Hurt, "hurt", 0.34F);
    load(Shield, "shield", 0.38F);
    load(Revive, "revive", 0.32F);
    load(Stage, "stage", 0.40F);
    load(Lost, "lost", 0.30F);
    load(Clear, "clear", 0.32F);
}

void close() {
    if (!IsAudioDeviceReady()) return;
    UnloadMusicStream(music);
    for (Sound sound : effects) UnloadSound(sound);
    CloseAudioDevice();
}

void update() {
    if (!IsMusicValid(music)) return;
    if (GetMusicTimePlayed(music) >= loop_end) SeekMusicStream(music, loop_start);
    UpdateMusicStream(music);
}

void play(Effect effect) {
    const Sound sound = effects[effect];
    if (!IsSoundValid(sound)) return;
    if (effect == Break && IsSoundPlaying(sound)) return;
    PlaySound(sound);
}
}
