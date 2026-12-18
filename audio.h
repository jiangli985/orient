#ifndef AUDIO_H
#define AUDIO_H

namespace audio {
enum Effect { Confirm, Shot, Break, Hurt, Shield, Revive, Stage, Lost, Clear, EffectCount };

void init();
void close();
void update();
void play(Effect effect);
}
#endif
