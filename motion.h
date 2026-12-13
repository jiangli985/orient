#ifndef MOTION_H
#define MOTION_H
#include <cmath>
#include <functional>
#include "player.h"
#include "raymath.h"
#include "spellManager.h"
using std::atan2;
using std::cos;
using std::max;
using std::min;
using std::remainder;
using std::sin;

// 弹道速度更新公式集合
/*
inline 的作用：
允许在头文件里定义函数，多个 cpp 包含也不会重复定义错误；顺带建议编译器内联，省函数调用开销。
不用的效果：
会链接错误，头文件被 main.cpp、enemy.cpp 等同时包含，各翻译单元都生成一份定义，链接器报重复定义。
*/

// 匀速：速度不变
inline Vector2 motion_constant(Spell& spell) {
    return spell.velocity;
}

// 正弦激光：发射点固定，波峰沿发射方向移动
inline Vector2 motion_laser(Spell& spell) {
    const float amplitude = 40.0F;   // 振幅（像素）
    const float wavelength = 240.0F; // 波长（像素）
    const float wave_speed = 240.0F; // 波峰前进速度（像素/秒）
    const int segments = 100;
    spell.laser_points.resize(segments + 1);
    for (int i = 0; i <= segments; ++i) {
        const float distance = spell.length * i / segments;
        const float phase = 2.0F * PI * (distance - wave_speed * spell.time) / wavelength;
        const float scale = min(1.0F, distance / 60.0F); // 前 60 像素逐渐展开
        const float offset = amplitude * scale * sin(phase);
        spell.laser_points[i] = Vector2Add(spell.position, Vector2Rotate({distance, offset}, spell.angle * DEG2RAD));
    }
    return {};
}

// 公转加速，发射前向中心蓄力，飞行中逐渐转向玩家并减速
inline Vector2 motion_aim(Spell& spell, const Player* target, const Vector2& center,
                          float fire_time) {
    const float dt = GetFrameTime();
    const float radius = 150.0F;       // 环绕半径
    const float spin_max = 4.0F * PI;  // 最高转速
    const float spin_accel = 8.0F * PI; // 转速加速度
    const float charge = 0.5F;         // 蓄力时长
    const float shrink_rate = 0.35F;   // 蓄力收拢后的半径比例
    const float launch_speed = 800.0F; // 发射初速
    const float decel = 400.0F;        // 发射后减速度
    const float track = 0.5F;          // 追踪系数：角速度为角度差的一半（度/秒）
    const float charge_start = fire_time - charge;
    float speed = max(100.0F, launch_speed - decel * (spell.time - fire_time)); // 发射后按时间递减
    if (spell.time < fire_time) {
        const float turn = min(spin_max, spin_accel * spell.time) * dt; // 转速逐渐提高
        // Lerp(起, 终, t) 
        // 线性插值：t=0 返回起，t=1 返回终，中间按比例取，就是 起 + (终-起)*t。这里 Lerp(1.0F, shrink_rate, 进度) 用来让半径随蓄力进度从 1 平滑缩到 0.35 倍。
        const float shrink = spell.time < charge_start ? 1.0F
            : Lerp(1.0F, shrink_rate, (spell.time - charge_start) / charge); // 蓄力收拢
        const Vector2 offset = Vector2Normalize(Vector2Subtract(spell.position, center)); // 方向向量
        spell.position = Vector2Add(center, Vector2Scale(Vector2Rotate(offset, turn), radius * shrink));
        spell.angle += turn * RAD2DEG;
        speed = 0.0F;
    } else {
        const Vector2 player_position = target ? target->get_position() : center;
        const float to_player = atan2(player_position.y - spell.position.y,
                                      player_position.x - spell.position.x) * RAD2DEG;
        if (!spell.aimed) { // 发射时先对准玩家
            spell.angle = to_player;
            spell.aimed = true;
            speed = launch_speed;
        } else {
            const float diff = remainder(to_player - spell.angle, 360.0F); // 最短转向角
            const float angular_speed = diff * track;
            spell.angle += angular_speed * dt;
        }
    }
    const float rad = spell.angle * DEG2RAD;
    return {speed * cos(rad), speed * sin(rad)};
}

// 追踪阶段结束时，只有常驻外圈停转并延迟散射
inline void spawn_ring(SpellManager& spell_manager, const Vector2& center, const Player* target,
                       const bool* orbiting, int total, float fire_time) {
    for (int i = 0; i < total; ++i) {
        const float angle = i * 360.0F / total * DEG2RAD;
        const Vector2 direction = Vector2Rotate({1.0F, 0.0F}, angle);
        const Vector2 spawn_position = Vector2Add(center, Vector2Scale(direction, 150.0F));
        spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F}, spawn_position, {}, {}, 8.0F,
                                      [center, target, orbiting, fire_time, wait = 0.0F](Spell& spell) mutable {
                                          if (orbiting && !*orbiting) {
                                              if (Vector2LengthSqr(spell.velocity) > 0.0F) return spell.velocity;
                                              const float scatter_delay = 1.0F; // 停转后到散射的间隔
                                              wait += GetFrameTime();
                                              if (wait < scatter_delay) return Vector2{};
                                              return Vector2Rotate({800.0F, 0.0F}, spell.angle * DEG2RAD);
                                          }
                                          return motion_aim(spell, target, center, fire_time);
                                      }, angle * RAD2DEG);
    }
}
#endif
