#include "player.h"
#include "layout.h"
#include "motion.h"
#include "raymath.h"
#include <cmath>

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

    const bool slow_mode = IsKeyDown(KEY_LEFT_SHIFT);
    float move_speed = speed;
    if (slow_mode) move_speed *= slow;

    constexpr float orb_transition_time = 0.20F;
    const float dt = GetFrameTime();
    const float orb_step = dt / orb_transition_time;
    orb_transition = Clamp(orb_transition + (slow_mode ? orb_step : -orb_step), 0.0F, 1.0F);

    Vector2 direction{};
    moving = false;
    anim_row = 0;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  { direction.x -= 1.0F; moving = true; anim_row = 1; }
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) { direction.x += 1.0F; moving = true; anim_row = 2; }
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))    { direction.y -= 1.0F; moving = true; }
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))  { direction.y += 1.0F; moving = true; }
    const Vector2 previous_position = position;
    const Vector2 displacement = Vector2Scale(Vector2Normalize(direction), move_speed * dt);
    position = Vector2Add(position, displacement);

    // 动画：静止时同样循环播放
    anim_timer += GetFrameTime();
    if (anim_timer >= 0.1F) {
        anim_frame = (anim_frame + 1) % 8;
        anim_timer = 0.0F;
    }

    // 不超出屏幕
    // AI 帮助完成：移动限位改以战斗区为准
    position.x = Clamp(position.x, BATTLE_AREA.x + radius, BATTLE_AREA.x + BATTLE_AREA.width - radius);
    position.y = Clamp(position.y, BATTLE_AREA.y + radius, BATTLE_AREA.y + BATTLE_AREA.height - radius);

    // AI 协助完成：后排僚机随主机移动产生拖尾，转向和停下时平滑过渡
    const Vector2 move_direction = Vector2Normalize(Vector2Subtract(position, previous_position));
    const float trail_distance = slow_mode ? 3.0F : 5.0F;
    const Vector2 target_trail = Vector2Scale(move_direction, -trail_distance);
    constexpr float trail_transition_time = 0.08F;
    const float follow = 1.0F - std::exp(-3.0F * dt / trail_transition_time);
    rear_orb_trail = Vector2Lerp(rear_orb_trail, target_trail, follow);

    shoot();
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
    spell_manager.add_player_spell({0.0F, 0.0F, 16.0F, 16.0F},
                 {position.x, position.y - 16.0F},
                 {0.0F, -700.0F},
                 {0.0F, 0.0F}, 8.0F, motion_constant);
}

void Player::hit() {
    if (!is_alive() || is_invincible()) return;
    --hp;
}

// 图像
void Player::draw() const{
    if (!is_alive()) return;
    if (is_invincible() && static_cast<int>(GetTime() * 10) % 2 == 0) return; // 无敌闪烁

    // 高速形态
    constexpr Vector2 fast_offsets[4] = {
        {-42.0F, 11.0F}, {42.0F, 11.0F},
        {-21.0F, 47.0F}, {21.0F, 47.0F}
    };
    // 低速形态
    constexpr Vector2 slow_offsets[4] = {
        {-22.0F, 22.0F}, {22.0F, 22.0F},
        {-11.0F, 41.0F}, {11.0F, 41.0F}
    };

    constexpr float scale = 1.25F;
    const float progress = orb_transition * orb_transition * (3.0F - 2.0F * orb_transition);
    const Texture2D& orb = spell_manager.blue_texture;
    const Rectangle orb_src{0.0F, 0.0F, static_cast<float>(orb.width), static_cast<float>(orb.height)};
    const float orb_width = orb_src.width * scale;
    const float orb_height = orb_src.height * scale;
    const Vector2 orb_origin{orb_width / 2.0F, orb_height / 2.0F};
    const float rotation = static_cast<float>(std::fmod(GetTime() * 180.0, 360.0));
    for (int i = 0; i < 4; ++i) {
        const Vector2 offset = Vector2Lerp(fast_offsets[i], slow_offsets[i], progress);
        // 外侧僚机贴随主机，后排僚机额外应用拖尾偏移
        const Vector2 anchor = i < 2 ? position : Vector2Add(position, rear_orb_trail);
        const Rectangle orb_dest{anchor.x + offset.x, anchor.y + offset.y, orb_width, orb_height};
        DrawTexturePro(orb, orb_src, orb_dest, orb_origin, rotation, WHITE);
    }

    Rectangle src{16.0F + 32.0F * anim_frame, 16.0F + 48.0F * anim_row, 32.0F, 48.0F};
    const float width = src.width * scale;
    const float height = src.height * scale;
    const Rectangle dest{position.x - width / 2.0F, position.y - height / 2.0F, width, height};
    DrawTexturePro(texture, src, dest, {0.0F, 0.0F}, 0.0F, WHITE);
    DrawCircleV(position, radius, RED); // 判定点
}
