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
// 返回子弹生成方向
inline Vector2 motion_spiral(Spell& spell){
    spell.time+=geriFrametime();
    // 用spiralVelocity 
}
#endif
