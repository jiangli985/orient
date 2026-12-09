#include "enemy.h"
#include "motion.h"
void Enemy::normal() {
    if (shoot_timer < 0.2F) return;
    shoot_timer = 0.0F;

    const Vector2 velocity = Vector2Rotate({400.0F, 0.0F}, GetRandomValue(60, 120) * DEG2RAD);
    spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F},
                            position,
                            velocity,
                            {0.0F, 0.0F}, 8.0F, motion_constant);
}
void Enemy::spiral(){
    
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
    if (invincible_timer > 0.0F) invincible_timer -= GetFrameTime();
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
    DrawTextureRec(texture, frame_rec, {position.x - 32.0F, position.y - 48.0F}, WHITE);
}

void Enemy::hit(int damage) {
    if (!is_alive() || invincible_timer > 0.0F) return;
    hp -= damage;
    if (hp < 0) hp = 0;
    if (hp > 0 || revived) return; // 首次阵亡：满血、无敌并进入螺旋模式

    revived = true;
    spiral_mode = true;
    hp = max_hp;
    invincible_timer = 2.0F;
    status = [this](){ spiral(); };
}

bool Enemy::is_alive() const { return hp > 0; }
Vector2 Enemy::get_position() const { return position; }
float Enemy::get_radius() const { return radius; }

void Enemy::aim(const Player& player) {
    if (!is_alive() || !player.is_alive() || spiral_mode) return;

    aim_timer += GetFrameTime();
    if (aim_timer < 0.5F) return;
    aim_timer = 0.0F;

    const Vector2 direction = Vector2Normalize(Vector2Subtract(player.get_position(), position));  // 获取速度方向向量
    const Vector2 velocity = Vector2Scale(direction, 400.0F);
    spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F}, position,
                                  velocity, {0.0F, 0.0F}, 8.0F, motion_constant);
} // 自机狙
