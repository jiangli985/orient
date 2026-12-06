#ifndef MOTION_H
#define MOTION_H
#include <cmath>
#include <functional>
#include "raymath.h"
#include "spellManager.h"

// 弹道速度更新公式集合

// 匀速：速度不变
inline Vector2 motion_constant(Spell& spell) {
    return spell.velocity;
}

inline Vector2 motion(Spell& spell) {
    const float dt = GetFrameTime();
    spell.time += dt;

    const float speed = Vector2Length(spell.velocity);
    return Vector2{speed * cosf(spell.angle), speed * sinf(spell.angle)};
}

#endif
