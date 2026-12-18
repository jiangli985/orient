#include "attack.h"
#include "enemy.h"
#include "motion.h"
#include "player.h"
#include <cmath>
#include <limits>
using std::numeric_limits;
using std::atan2;
using std::make_shared;
using std::max;
using std::pow;
using std::sqrt;

void AttackState::release() {
    if (holding) *holding = false;
    holding.reset();
}

void Attack::update(AttackState& state, SpellManager& spells, Vector2 position,
                    const Player& target, const Enemy* enemy) const {
    (this->*pattern)({state, spells, position, target, GetFrameTime(), enemy});
}

Attack Attack::normal(float speed, int min_angle, int max_angle, float interval, float aim_interval) {
    Attack attack(&Attack::shoot_normal);
    attack.speed = speed;
    attack.min_angle = min_angle;
    attack.max_angle = max_angle;
    attack.interval = interval;
    attack.aim_interval = aim_interval;
    attack.directions = 1;
    return attack;
}

void Attack::shoot_normal(const Frame& frame) const {
    auto& [state, spells, position, target, dt, enemy] = frame;
    if (state.timer >= interval) {
        state.timer = 0.0F;
        const float angle = GetRandomValue(min_angle, max_angle) * DEG2RAD;
        const Vector2 velocity = Vector2Rotate({speed, 0.0F}, angle);
        spells.add_enemy_spell(position, velocity, {}, 8.0F, motion_constant);
    }
    state.timer += dt;

    if (aim_interval > 0) shoot_aim(frame);
}

Attack Attack::aim(float speed, float interval, int shots, float spread) {
    Attack attack(&Attack::shoot_aim);
    attack.speed = speed;
    attack.aim_interval = interval;
    attack.directions = shots;
    attack.spread = spread;
    return attack;
}

void Attack::shoot_aim(const Frame& frame) const {
    auto& [state, spells, position, target, dt, enemy] = frame;
    if (!target.is_alive()) return;
    state.aim_timer += dt;
    if (state.aim_timer < aim_interval) return;
    state.aim_timer -= aim_interval;
    const Vector2 direction = Vector2Normalize(Vector2Subtract(target.get_position(), position));
    for (int i = 0; i < directions; ++i) {
        const float offset = (i - (directions - 1) * 0.5F) * spread * DEG2RAD;
        const Vector2 velocity = Vector2Scale(Vector2Rotate(direction, offset), speed);
        spells.add_enemy_spell(position, velocity, {}, 8.0F, motion_constant);
    }
}

Attack Attack::spiral(int directions, float rotation, float speed, float interval) {
    Attack attack(&Attack::shoot_spiral);
    attack.directions = directions;
    attack.rotation = rotation;
    attack.speed = speed;
    attack.interval = interval;
    return attack;
}

void Attack::shoot_spiral(const Frame& frame) const {
    auto& [state, spells, position, target, dt, enemy] = frame;
    state.angle += rotation * dt;
    if (state.angle >= 360.0F) state.angle -= 360.0F;
    state.timer += dt;
    if (state.timer < interval) return;
    state.timer = 0.0F;
    for (int i = 0; i < directions; ++i) {
        const float angle = (state.angle + 360.0F * i / directions) * DEG2RAD;
        const Vector2 velocity = Vector2Rotate({speed, 0.0F}, angle);
        spells.add_enemy_spell(position, velocity, {}, 8.0F, motion_constant).tint =
            rotation > 0 ? Color{102, 181, 255, 255} : Color{255, 111, 184, 255};
    }
}

Attack Attack::gold(int cards, float density, float interval, float speed) {
    Attack attack(&Attack::shoot_gold);
    attack.cards = cards;
    attack.density = density;
    attack.interval = interval;
    attack.speed = speed;
    return attack;
}

void Attack::shoot_gold(const Frame& frame) const {
    auto& [state, spells, position, target, dt, enemy] = frame;
    const float stay = 0.5F;
    state.timer += dt;
    const float delay = (state.count == 0 || state.count == cards) ? stay
        : max(0.01F, interval * pow(0.85F, static_cast<float>(state.count)));
    if (state.timer < delay) return;
    state.timer = 0.0F;
    if (state.count == cards) {
        state.release();
        state.count = 0;
        return;
    }
    if (!state.holding) state.holding = make_shared<bool>(true);
    const float angle = state.count * 137.50776F * DEG2RAD;
    ++state.count;
    const float distance = density * sqrt(state.count);
    const Vector2 direction = Vector2Rotate({1.0F, 0.0F}, angle);
    const Vector2 spawn = Vector2Add(position, Vector2Scale(direction, distance));
    const Vector2 velocity = Vector2Scale(direction, speed);
    spells.add_enemy_spell(spawn, {}, {}, 8.0F,
        [holding = state.holding, velocity](Spell&) {
            return *holding ? Vector2{} : velocity;
        }, angle * RAD2DEG).tint = Color{255, 184, 46, 255};
}

Attack Attack::aimed(float radius, int rings, float track, int cards, float interval) {
    Attack attack(&Attack::shoot_aimed);
    attack.radius = radius;
    attack.rings = rings;
    attack.track = track;
    attack.cards = cards;
    attack.interval = interval;
    return attack;
}

void Attack::shoot_aimed(const Frame& frame) const {
    auto& [state, spells, position, target, dt, enemy] = frame;
    if (!state.holding) {
        state.holding = make_shared<bool>(true);
        const float no_timeout = numeric_limits<float>::infinity(); // 外圈只在退出时散射
        spawn_ring(spells, position, target, enemy, cards, no_timeout, radius, track);
    }
    state.timer += dt;
    if (state.count < rings) {
        if (state.timer < interval) return;
        state.timer = 0.0F;
        ++state.count;
        const float fire_time = 0.4F * (rings - state.count + 1);
        spawn_ring(spells, position, target, nullptr, cards, fire_time, radius, track);
    } else if (state.timer >= 2.0F) {
        state.timer = 0.0F;
        state.count = 0;
    }
}

Attack Attack::laser(LaserStyle style, int beams, float width, float duration, float amplitude,
                     float spread, float length, float wait) {
    Attack attack(&Attack::shoot_laser);
    attack.beams = beams;
    attack.width = width;
    attack.duration = duration;
    attack.amplitude = style == LaserStyle::Sine ? amplitude : 0.0F;
    attack.spread = spread;
    attack.length = length;
    attack.interval = wait;
    return attack;
}

void Attack::shoot_laser(const Frame& frame) const {
    auto& [state, spells, position, target, dt, enemy] = frame;
    if (!target.is_alive()) return;
    if (state.timer > 0.0F) {
        state.timer -= dt;
        return;
    }
    state.timer = Spell::laser_warning + duration + interval;
    const Vector2 direction = Vector2Subtract(target.get_position(), position);
    const float angle = atan2(direction.y, direction.x) * RAD2DEG;
    for (int i = 0; i < beams; ++i) {
        const float offset = (i - (beams - 1) * 0.5F) * spread;
        spells.add_enemy_spell(position, {}, {}, width / 2.0F,
            [wave = amplitude](Spell& spell) { return motion_laser(spell, wave); },
            angle + offset, length, duration);
    }
}

// 组合攻击函数 
// 第一关
void flower_rain(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::normal(180, 45, 135, 0.30F, 0.0F));
    enemy.fire(spells, 1, Attack::aim(220, 0.75F));
}

// 第二关
void spring_breeze(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::normal(195, 25, 155, 0.09F, 0.0F));
}

void golden_scales(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::gold(42, 14, 0.08F, 195));
}

// 第三关
void mountain_mist(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::aim(300, 0.55F, 15, 12));
}

void downpour(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::aim(340, 0.42F, 13, 10));
    enemy.fire(spells, 1, Attack::normal(230, 30, 150, 0.10F, 0.0F));
}

// 第四关
void star_sand(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::gold(58, 15, 0.08F, 185));
    enemy.fire(spells, 1, Attack::aim(240, 1.2F, 3, 12));
}

void stone_vortex(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::spiral(12, 55, 165, 0.13F));
    enemy.fire(spells, 1, Attack::spiral(6, -38, 140, 0.26F));
    enemy.fire(spells, 2, Attack::aim(260, 1.0F, 3, 12));
}

// 第五关
void twin_dance(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::aim(230, 0.90F, 7, 13));
}

void mai_spiral(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::spiral(8, 48, 165, 0.18F));
}

void satono_spiral(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::spiral(8, -48, 155, 0.19F));
}

// 第六关
void four_seasons(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::spiral(12, 45, 165, 0.12F));
    enemy.fire(spells, 1, Attack::gold(44, 16, 0.08F, 185));
}

void chase_moon(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::aimed(120, 6, 0.38F, 16, 0.70F));
    enemy.fire(spells, 1, Attack::spiral(7, 35, 130, 0.22F));
}

void secret_gate(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::laser(LaserStyle::Straight, 4, 44, 1, 0, 24));
    enemy.fire(spells, 1, Attack::spiral(12, -48, 165, 0.13F));
}

// 第七关
// 逆转四季：反向双螺旋 + 黄金弹幕
void reverse_seasons(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::spiral(15, 48, 185, 0.11F));
    enemy.fire(spells, 1, Attack::spiral(12, -37, 125, 0.14F));
    enemy.fire(spells, 2, Attack::gold(48, 14, 0.07F, 155));
}

// 月蚀：慢速封锁 + 追踪弹 + 高速自机狙
void lunar_eclipse(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::spiral(16, -32, 105, 0.15F));
    enemy.fire(spells, 1, Attack::aimed(165, 6, 0.38F, 18, 0.70F));
    enemy.fire(spells, 2, Attack::aim(320, 0.65F, 5, 12));
}

// 无尽之夜：双重激光 + 高密度旋转弹幕
void endless_night(Enemy& enemy, SpellManager& spells) {
    enemy.fire(spells, 0, Attack::laser(LaserStyle::Sine, 4, 30, 1.3F, 30, 23));
    enemy.fire(spells, 1, Attack::laser(LaserStyle::Straight, 3, 44, 1, 0, 20));
    enemy.fire(spells, 2, Attack::spiral(20, -43, 165, 0.09F));
}

// 秘神之环：匀速向外扩的圆环，六点钟方向留缺口
void gap_ring(Enemy& enemy, SpellManager& spells) {
    constexpr float interval = 0.1F; // 相邻两环的发射间隔
    constexpr float speed = 260.0F;   // 子弹速度
    constexpr int count = 120;        // 每环子弹数量
    constexpr float gap = 24.0F;      // 六点钟方向的缺口宽度
    constexpr float radius = 70.0F;   // 从敌人贴图外面生成，中心不会堆一撮弹

    if (std::fmod(enemy.phase_time, interval) >= GetFrameTime()) return;

    // 缺口在六点钟方向小幅摆动
    const float gap_angle = 90.0F + 10.0F * std::sin(enemy.phase_time * 1.5F);

    const Vector2 center = enemy.get_position();
    for (int i = 0; i < count; ++i) {
        const float angle = i * 360.0F / count;

        // 与缺口中心的最短角度差
        const float diff = std::fmod(angle - gap_angle + 540.0F, 360.0F) - 180.0F;

        // 位于缺口范围内则不发射
        if (std::fabs(diff) < gap * 0.5F) continue;

        const Vector2 direction = Vector2Rotate({1.0F, 0.0F}, angle * DEG2RAD);
        const Vector2 spawn = Vector2Add(center, Vector2Scale(direction, radius));
        spells.add_enemy_spell(spawn, Vector2Scale(direction, speed), {}, 8.0F,
                               motion_constant).tint = Color{171, 214, 255, 255};
    }
}
