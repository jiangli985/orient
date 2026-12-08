#ifndef MOTION_H
#define MOTION_H
#include <functional>
#include "raymath.h"
#include "spellManager.h"

// 弹道速度更新公式集合

// 匀速：速度不变
inline Vector2 motion_constant(Spell& spell) {
    return spell.velocity;
}

inline Vector2 motion_aimed(Spell& spell){

}
#endif
