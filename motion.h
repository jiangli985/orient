#ifndef MOTION_H
#define MOTION_H
#include <cmath>
#include <functional>
#include "attack.h"
#include "enemy.h"
#include "player.h"
#include "raymath.h"
#include "spellManager.h"
using std::atan2;
using std::cos;
using std::max;
using std::min;
using std::remainder;
using std::sin;

// 敌人移动轨迹，返回相对于出生点的偏移量。
namespace motion {
struct Point { float time; Vector2 offset; };

// 重复坐标即悬停，末点回原点后循环。
inline auto path(vector<Point> points) {
    return [points](float age) {
        const float t = std::fmod(age, points.back().time);
        Point prev{0, {}};
        for (const Point& p : points) {
            if (t < p.time) {
                const float u = (t - prev.time) / (p.time - prev.time);
                return Vector2Lerp(prev.offset, p.offset, u * u * (3 - 2 * u));
            }
            prev = p;
        }
        return Vector2{};
    };
}

inline auto orbit(float radius_x, float radius_y) {
    return [radius_x, radius_y](float t) {
        return Vector2{radius_x * sin(1.5F * t), radius_y * (1 - cos(1.5F * t))};
    };
}

inline const auto hover = path({{2.6F,{}}, {3.4F,{-156,58}}, {5.6F,{-156,58}},
                                {6.6F,{156,30}}, {9,{156,30}}, {10,{}}});
}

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
inline Vector2 motion_laser(Spell& spell, float amplitude) {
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
inline Vector2 motion_aim(Spell& spell, Vector2 player_position, Vector2 center,
                          float fire_time, float radius, float track) {
    const float dt = GetFrameTime();
    const float spin_max = 4.0F * PI;  // 最高转速
    const float spin_accel = 8.0F * PI; // 转速加速度
    const float charge = 0.5F;         // 蓄力时长
    const float shrink_rate = 0.35F;   // 蓄力收拢后的半径比例
    const float launch_speed = 800.0F; // 发射初速
    const float decel = 400.0F;        // 发射后减速度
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

// 常驻外圈跟随敌人移动，阶段结束时停转并延迟散射；内圈固定圆心
inline void spawn_ring(SpellManager& spells, Vector2 position, const Player& target, const Enemy* enemy,
                       int total, float fire_time, float radius, float track) {
    const Player* aim = &target;
    for (int i = 0; i < total; ++i) {
        const float angle = i * 360.0F / total * DEG2RAD;
        const Vector2 direction = Vector2Rotate({1.0F, 0.0F}, angle);
        const Vector2 spawn = Vector2Add(position, Vector2Scale(direction, radius));
        spells.add_enemy_spell(spawn, {}, {}, 8.0F,
            [position, aim, enemy, fire_time, radius, track, wait = 0.0F](Spell& spell) mutable {
                if (enemy) {
                    if (Vector2LengthSqr(spell.velocity) > 0.0F) return spell.velocity; // 已散射
                    if (enemy->hp <= 0) {
                        wait += GetFrameTime();
                        if (wait < 1.0F) return Vector2{};
                        return Vector2Rotate({800.0F, 0.0F}, spell.angle * DEG2RAD);
                    }
                    const Vector2 moved = enemy->get_position();
                    spell.position = Vector2Add(spell.position, Vector2Subtract(moved, position));
                    position = moved;
                }
                return motion_aim(spell, aim->get_position(), position, fire_time, radius, track);
            }, angle * RAD2DEG).tint = Color{73, 229, 197, 255};
    }
}
#endif
