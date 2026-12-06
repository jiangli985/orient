#include "enemy.h"
#include "motion.h"
void Enemy::normal() {
    if (shoot_timer < 0.5F) return;
    shoot_timer = 0.0F;

    constexpr float low = 60.0F * DEG2RAD;
    constexpr float high = 120.0F * DEG2RAD;

    static float fire_angle = PI / 2.0F;
    static float dir = -1.0F;
    spell_manager.add_spell({0.0F, 0.0F, 16.0F, 16.0F},
                            {position.x + 36.0F, position.y + 60.0F},
                            {0.0F, 400.0F}, motion, fire_angle, spell_manager.red_texture);
    fire_angle += dir * 10.0F * DEG2RAD;
    if (fire_angle > high) {
        fire_angle = high;
        dir = -1.0F;
    } else if (fire_angle < low) {
        fire_angle = low;
        dir = 1.0F;
    }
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
    const Rectangle dest{position.x, position.y, frame_rec.width * 1.5F, frame_rec.height * 1.5F};
    DrawTexturePro(texture, frame_rec, dest, {0.0F, 0.0F}, 0.0F, WHITE);
}

void Enemy::hit(int damage) {
    if (!is_alive()) return;
    hp -= damage;
    if (hp < 0) hp = 0;
}

bool Enemy::is_alive() const { return hp > 0; }
Vector2 Enemy::get_position() const { return position; }
float Enemy::get_radius() const { return radius; }
