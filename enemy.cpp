#include "enemy.h"
#include "motion.h"
#include <cmath>
using std::max;
using std::powf;
using std::sqrt;
void Enemy::normal() {
    if (hp <= 0) { // 阵亡：满血、无敌，进入螺旋
        stage = 1;
        hp = max_hp;
        invincible_timer = 2.0F;
        status = [this](){ spiral(); };
        return;
    }
    if (shoot_timer < 0.2F) return;
    shoot_timer = 0.0F;

    const Vector2 velocity = Vector2Rotate({400.0F, 0.0F}, GetRandomValue(60, 120) * DEG2RAD);
    spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F},
                            position,
                            velocity,
                            {0.0F, 0.0F}, 8.0F, motion_constant);
}
void Enemy::spiral(){
    if (hp <= 0) { // 阵亡：满血、无敌，进入黄金角
        stage = 2;
        hp = max_hp;
        invincible_timer = 2.0F;
        status = [this](){ gold(); };
        return;
    }
    // 发射角每两秒转一圈
    spell_angle += 180.0F * GetFrameTime();
    if (spell_angle >= 360.0F) spell_angle -= 360.0F;

    if (shoot_timer < 0.05F) return;
    shoot_timer = 0.0F;

    // 六个方向，各隔 60 度，飞行用匀速直线
    for (int i = 0; i < 6; ++i) {
        const Vector2 velocity = Vector2Rotate({400.0F, 0.0F}, (spell_angle + 60.0F * i) * DEG2RAD);
        spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F}, position, velocity,
                                      {0.0F, 0.0F}, 8.0F, motion_constant);
    }
}
void Enemy::gold(){
    static int count = 0;
    if (hp <= 0) { // 阵亡：放完余卡，满血、无敌，进入追踪
        count = 0;
        stage = 3;
        hp = max_hp;
        invincible_timer = 2.0F;
        status = [this](){ aimed(); };
        return;
    }

    static float cooldown = 0.0F;
    static float stay = 0.5F;
    const float angle = count * 137.50776F * DEG2RAD;
    const float c = 14.0F; // 调整疏密

    cooldown += GetFrameTime();
    const float interval = (count == 0 || count == 100) ? stay
        : max(0.01F, 0.1F * powf(0.85F, count)); // 指数加速
    if (cooldown < interval) return;
    cooldown = 0.0F;

    if (count == 100) {
        count = 0; // 清零时整轮卡牌一起射出
        return;//stay等于0再射 //这里遇到一点小问题，速度为零的时候angle也是0，所以我添加了一个angle朝向参数来构造
    }
    ++count;

    const float distance = c * sqrt(count);
    const Vector2 direction = Vector2Rotate({1.0F, 0.0F}, angle);
    const Vector2 target = Vector2Add(position, Vector2Scale(direction, distance));
    const Vector2 launch_velocity = Vector2Scale(direction, 700.0F);
    spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F}, target, {}, {}, 8.0F,
                                  [launch_velocity](Spell& spell) {
                                      return count == 0 ? launch_velocity : spell.velocity;
                                  }, angle * RAD2DEG);
}
void Enemy::aimed(){
    static bool base = false;
    if (hp <= 0) { // 外圈停转，满血、无敌，进入激光
        base = false;
        stage = 4;
        hp = max_hp;
        invincible_timer = 2.0F;
        status = [this](){ laser(); };
        return;
    }

    static float cooldown = 0.0F;
    static int count = 0;

    if (!base) { // 一圈随角色存在的卡牌
        base = true;
        spawn_ring(spell_manager, position, target, &base, 36, 999.0F);
    }

    cooldown += GetFrameTime();
    if (count < 5) {
        if (cooldown < 0.6F) return;
        cooldown = 0.0F;
        ++count;
        spawn_ring(spell_manager, position, target, nullptr, 36, 2.4F - 0.4F * count); // 依次蓄力发射
    } else if (cooldown >= 2.0F) { // 大冷却，等追踪弹全部飞出
        cooldown = 0.0F;
        count = 0;
    }
}

void Enemy::laser(){ // 激光
    if (hp <= 0 || !target || !target->is_alive()) return;

    static float cooldown = 0.0F;
    const float wait = 1.2F; // 激光结束后的间隔
    if (cooldown > 0.0F) {
        cooldown -= GetFrameTime();
        return;
    }
    cooldown = Spell::laser_warning + Spell::laser_duration + wait;

    const Vector2 direction = Vector2Subtract(target->get_position(), position);
    const float angle = atan2(direction.y, direction.x) * RAD2DEG;
    spell_manager.add_enemy_spell({}, position, {}, {}, 8.0F, motion_laser, angle, 1000.0F);
}


Enemy::Enemy(Vector2 position, SpellManager& sm) : position(position), spell_manager(sm) {
    texture = LoadTexture("asset/aunn.png");
}

Enemy::~Enemy() {
    UnloadTexture(texture);
}

void Enemy::update() {
    status(); // 阵亡时也要跑，由状态函数负责复活
    if (!is_alive()) {
        position.y = 9999.0F; // 死了移到屏幕下方极远处，供瞄准
        return;
    }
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
    const float scale = 1.5F;
    const Rectangle frame_rec{64.0F * frame, 0.0F, 64.0F, 96.0F};
    const Rectangle dest{position.x - 32.0F * scale, position.y - 48.0F * scale,
                         64.0F * scale, 96.0F * scale};
    DrawTexturePro(texture, frame_rec, dest, {0.0F, 0.0F}, 0.0F, WHITE);
}

void Enemy::hit(int damage) {
    if (!is_alive() || invincible_timer > 0.0F) return;
    hp -= damage;
    if (hp < 0) hp = 0;
}

bool Enemy::is_alive() const { return hp > 0; }
Vector2 Enemy::get_position() const { return position; }
float Enemy::get_radius() const { return radius; }

void Enemy::aim(const Player& player) {
    target = &player;
    if (!is_alive() || !player.is_alive() || stage > 0) return;

    aim_timer += GetFrameTime();
    if (aim_timer < 0.5F) return;
    aim_timer = 0.0F;

    const Vector2 direction = Vector2Normalize(Vector2Subtract(player.get_position(), position));  // 获取速度方向向量
    const Vector2 velocity = Vector2Scale(direction, 400.0F);
    spell_manager.add_enemy_spell({0.0F, 0.0F, 16.0F, 16.0F}, position,
                                  velocity, {0.0F, 0.0F}, 8.0F, motion_constant);
} // 自机狙
