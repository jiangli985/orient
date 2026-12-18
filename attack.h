#ifndef ATTACK_H
#define ATTACK_H

#include "spellManager.h"
#include <memory>
#include <vector>
using std::shared_ptr;
using std::vector;

class Player;
class Enemy;

// 每个攻击单独计时。换阶段或销毁敌人时释放仍在等待的卡牌。
struct AttackState {
    float timer = 0.0F;
    float aim_timer = 0.0F;
    float angle = 0.0F;
    int count = 0;
    shared_ptr<bool> holding;

    AttackState() = default;
    AttackState(const AttackState&) = delete;
    AttackState(AttackState&&) noexcept = default;
    void release();
    ~AttackState() { release(); }
};

enum class LaserStyle { Straight, Sine };

class Attack {
public:
    static Attack normal(float speed = 400.0F, int min_angle = 60, int max_angle = 120,
                         float interval = 0.2F, float aim_interval = 0.5F);
    static Attack aim(float speed, float interval, int shots = 1, float spread = 0);
    static Attack spiral(int directions = 6, float rotation = 180.0F,
                         float speed = 400.0F, float interval = 0.05F);
    static Attack gold(int cards = 100, float density = 14.0F, float interval = 0.1F,
                       float speed = 700.0F);
    static Attack aimed(float radius = 150.0F, int rings = 5, float track = 0.5F,
                        int cards = 36, float interval = 0.6F);
    static Attack laser(LaserStyle style = LaserStyle::Sine, int beams = 1, float width = 16.0F,
                        float duration = 2.0F, float amplitude = 40.0F, float spread = 20.0F,
                        float length = 1000.0F, float wait = 1.2F);

    void update(AttackState& state, SpellManager& spells, Vector2 position,
                const Player& target, const Enemy* enemy = nullptr) const;

private:
    struct Frame {
        AttackState& state;
        SpellManager& spells;
        Vector2 position;
        const Player& target;
        float dt;
        const Enemy* enemy;
    };
    using Pattern = void (Attack::*)(const Frame&) const;
    explicit Attack(Pattern pattern) : pattern(pattern) {}
    Pattern pattern;
    void shoot_normal(const Frame& frame) const;
    void shoot_aim(const Frame& frame) const;
    void shoot_spiral(const Frame& frame) const;
    void shoot_gold(const Frame& frame) const;
    void shoot_aimed(const Frame& frame) const;
    void shoot_laser(const Frame& frame) const;

    float interval = 0.0F;
    float speed = 0.0F;
    int min_angle = 0, max_angle = 0;
    float aim_interval = 0.0F;
    int directions = 0;
    float rotation = 0.0F;
    int cards = 0;
    float density = 0.0F;
    float radius = 0.0F;
    int rings = 0;
    float track = 0.0F;
    int beams = 0;
    float width = 0.0F, duration = 0.0F, amplitude = 0.0F, spread = 0.0F, length = 0.0F;
};

// 组合攻击函数
void flower_rain(Enemy& enemy, SpellManager& spells);
void spring_breeze(Enemy& enemy, SpellManager& spells);
void golden_scales(Enemy& enemy, SpellManager& spells);
void mountain_mist(Enemy& enemy, SpellManager& spells);
void downpour(Enemy& enemy, SpellManager& spells);
void star_sand(Enemy& enemy, SpellManager& spells);
void stone_vortex(Enemy& enemy, SpellManager& spells);
void twin_dance(Enemy& enemy, SpellManager& spells);
void mai_spiral(Enemy& enemy, SpellManager& spells);
void satono_spiral(Enemy& enemy, SpellManager& spells);
void four_seasons(Enemy& enemy, SpellManager& spells);
void chase_moon(Enemy& enemy, SpellManager& spells);
void secret_gate(Enemy& enemy, SpellManager& spells);
void reverse_seasons(Enemy& enemy, SpellManager& spells);
void lunar_eclipse(Enemy& enemy, SpellManager& spells);
void endless_night(Enemy& enemy, SpellManager& spells);
void gap_ring(Enemy& enemy, SpellManager& spells);

#endif
