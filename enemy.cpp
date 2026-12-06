#include "enemy.h"
#include "motion.h"
void Enemy::normal() {
    if (shoot_timer < 0.2F) return;
    shoot_timer = 0.0F;

    constexpr float low = 60.0F * DEG2RAD;
    constexpr int range = 60; // 60° ~ 120° 共 60° 宽

    const float fire_angle = low + GetRandomValue(0, range) * DEG2RAD;
    spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F},
                            {position.x + 24.0F, position.y + 40.0F},
                            {0.0F, 400.0F}, motion_scatter, fire_angle);
}



Enemy::Enemy(Vector2 position, SpellManager& sm) : position(position), spell_manager(sm) {
    texture = LoadTexture("asset/aunn.png");
}

Enemy::~Enemy() {
    UnloadTexture(texture);
}

void Enemy::update() {
    if (!is_alive()) return;
    status();
    shoot_timer += GetFrameTime();
    frame_timer += GetFrameTime();

    // 动画循环
    if (frame_timer >= 0.15F) {
        frame = (frame + 1) % 8;
        frame_timer = 0.0F;
    }
}

void Enemy::draw() const {
    if (!is_alive()) return;
    const Rectangle frame_rec{64.0F * frame, 0.0F, 64.0F, 96.0F};
    DrawTextureRec(texture, frame_rec, position, WHITE);
}

void Enemy::hit(int damage) {
    if (!is_alive()) return;
    hp -= damage;
    if (hp < 0) hp = 0;
}

bool Enemy::is_alive() const { return hp > 0; }
Vector2 Enemy::get_position() const { return position; }
float Enemy::get_radius() const { return radius; }
