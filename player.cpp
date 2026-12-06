#include "player.h"
#include "layout.h"
#include "motion.h"
#include "raymath.h"

Player::Player(Vector2 position, SpellManager& sm):position(position), spell_manager(sm){
    texture = LoadTexture("asset/character_and_spell.png");
}

Player::~Player(){
    UnloadTexture(texture);
}

void Player::normal(){
    if (IsKeyPressed(KEY_X) && invincible_cards > 0) { // 用无敌卡
        --invincible_cards;
        invincible_timer = 3.0f;
        status = [this](){ invincible(); };
        return;
    }
    if (hp <= 0) { // 血耗尽，进入死亡结算
        status = [this](){ dead(); };
    }
}

void Player::invincible(){
    if (IsKeyPressed(KEY_X) && invincible_cards > 0) { // 无敌中再用卡，时间回满
        --invincible_cards;
        invincible_timer = 3.0f;
    }

    invincible_timer -= GetFrameTime(); // 无敌倒计时，不叠加
    if (invincible_timer <= 0) { // 无敌结束，回到普通
        status = [this](){ normal(); };
    }
}

void Player::dead(){
    if (revive_cards <= 0) return; // 没复活卡，一直躺着

    --revive_cards; // 消耗复活卡，满血回来并短暂无敌
    hp = 3;
    invincible_timer = invincible_time;
    status = [this](){ invincible(); };
}

void Player::update(){

    if (!is_alive()) return;
    status();
    if (shoot_timer > 0) shoot_timer -= GetFrameTime();

    float move_speed = speed;
    if (IsKeyDown(KEY_LEFT_SHIFT)) move_speed *= slow;

    moving = false;
    anim_row = 0;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  { position.x -= move_speed * GetFrameTime(); moving = true; anim_row = 1; }
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) { position.x += move_speed * GetFrameTime(); moving = true; anim_row = 2; }
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))    { position.y -= move_speed * GetFrameTime(); moving = true; }
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))  { position.y += move_speed * GetFrameTime(); moving = true; }

    // 动画：移动时播放第 2 行动画，停下回第一帧
    if (moving) {
        anim_timer += GetFrameTime();
        if (anim_timer >= 0.1F) {
            anim_frame = (anim_frame + 1) % 8;
            anim_timer = 0.0F;
        }
    } else {
        anim_frame = 0;
        anim_timer = 0.0F;
    }

    // 不超出屏幕
    // AI 帮助完成：移动限位改以战斗区为准
    position.x = Clamp(position.x, BATTLE_AREA.x + radius, BATTLE_AREA.x + BATTLE_AREA.width - radius);
    position.y = Clamp(position.y, BATTLE_AREA.y + radius, BATTLE_AREA.y + BATTLE_AREA.height - radius);

    if (IsKeyDown(KEY_SPACE)) shoot();
}

bool Player::is_alive() const { return hp > 0 || revive_cards > 0; }
bool Player::is_invincible() const { return invincible_timer > 0; }
Vector2 Player::get_position() const { return position; }
float Player::get_radius() const { return radius; }
int Player::get_invincible_cards() const { return invincible_cards; }
int Player::get_revive_cards() const { return revive_cards; }
int Player::get_hp() const { return hp; }
float Player::get_invincible_timer() const { return invincible_timer; }

const char* Player::get_state_name() const {
    if (!is_alive()) return "Dead";
    if (is_invincible()) return "Invincible";
    return "Normal";
}

void Player::shoot() {
    if (shoot_timer > 0.0F) return;
    shoot_timer = shoot_cool_down;
    // 蓝色阴阳玉子弹，从头顶向上，速度不变
    spell_manager.add_spell({0.0F, 0.0F, 16.0F, 16.0F},
                 {position.x - 8.0F, position.y - 24.0F},
                 {0.0F, -700.0F},
                 motion, -PI / 2.0F, spell_manager.blue_texture);
}

void Player::hit() {
    if (!is_alive() || is_invincible()) return;
    --hp;
}

// 图像
void Player::draw() const{
    if (!is_alive()) return;
    if (is_invincible() && static_cast<int>(GetTime() * 10) % 2 == 0) return; // 无敌闪烁

    Rectangle src{16.0F + 32.0F * anim_frame, 16.0F + 48.0F * anim_row, 32.0F, 48.0F};
    const Rectangle dest{position.x - 16.0F, position.y - 24.0F, 32.0F, 48.0F};
    DrawTexturePro(texture, src, dest, {0.0F, 0.0F}, 0.0F, WHITE);
    DrawCircleV(position, radius, RED); // 判定点
}