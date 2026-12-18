#include "enemy.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
using std::abs;
using std::fmod;
using std::max;

// Rectangle 是raylib里面的矩形结构体，用于精灵图的处理

Rectangle Sheet::source(int row, float seconds) const {
    const int line = abs(row);
    const int col = static_cast<int>(seconds * 10) % frames[line];
    return {float(col * width), float(line * height), float(row < 0 ? -width : width), float(height)};
}

Enemy::Enemy(const Enemy::Config& config, Vector2 start)
    : config(&config), hp(phase().hp), start(start), position(start) {}

void Enemy::next_phase() {
    states.clear(); // 释放本阶段的黄金角余卡和追踪外圈
    ++phase_index;
    hp = phase().hp;
    phase_time = action_time = action_cooldown = 0;
    intro = 1.6F;
}

void Enemy::fire(SpellManager& spells, int slot, const Attack& attack) {
    // 同一阶段的每种攻击用固定编号，分别保存计时和蓄力状态。
    if (slot >= states.size()) states.resize(slot + 1);
    attack.update(states[slot], spells, position, *target, this);
}

void Enemy::update(SpellManager& spells, const Player& player) {
    const float dt = GetFrameTime();
    target = &player;
    if (intro > 0) { // 阶段衔接期间停在原地
        intro -= dt;
        return;
    }
    alive_time += dt;
    phase_time += dt;
    const float old_x = position.x;
    if (phase().approach) position = start;
    else position = Vector2Add(start, config->movement(alive_time));
    const auto before = spells.enemy_spells.size();
    if (CheckCollisionPointRec(position, BATTLE_AREA)) phase().update(*this, spells);

    const Sheet& sheet = config->sheet;
    action_time -= dt;
    action_cooldown -= dt;
    if (spells.enemy_spells.size() > before && action_cooldown <= 0 && sheet.cast > 0) {
        action_time = sheet.frames[sheet.cast] * 0.1F;
        action_cooldown = action_time + 1.1F;
    }
    int next = 0;
    if (action_time > 0) next = sheet.cast;
    else if (sheet.special >= 0 && fmod(alive_time, 3.6F) < 0.85F) next = sheet.special;
    else if (abs(position.x - old_x) > 0.15F) next = position.x < old_x ? sheet.left : sheet.right;
    frame_time = next == row ? frame_time + dt : 0;
    row = next;
}

void Enemy::hit(int damage) {
    hp = max(0, hp - damage);
}
