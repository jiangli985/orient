#include "player.h"
#include "audio.h"
#include "enemy.h"
#include "raymath.h"
#include "spellManager.h"
#include <algorithm>
#include <cmath>
using std::exp;
using std::atan2;
using std::fmod;

void Player::use_card() {
    if (invincible_cards <= 0 || invincible_timer > 3) return;
    --invincible_cards;
    invincible_timer = 3;
    audio::play(audio::Shield);
}

void Player::update(const vector<Enemy>& enemies) {
    if (IsKeyPressed(KEY_X)) use_card();
    if (IsKeyPressed(KEY_F)) debug_invincible();
    if (IsKeyPressed(KEY_H)) hit();

    Vector2 direction{};
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) --direction.x;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) ++direction.x;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) --direction.y;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) ++direction.y;
    const bool slow_mode = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    const float dt = GetFrameTime();
    invincible_timer = std::max(0.0F, invincible_timer - dt);
    shoot_timer -= dt;
    const float move_speed = speed * (slow_mode ? 0.4F : 1.0F);
    const float orb_transition_time = 0.20F;
    const float orb_step = dt / orb_transition_time;
    orb_transition = Clamp(orb_transition + (slow_mode ? orb_step : -orb_step), 0.0F, 1.0F);

    const int next_row = direction.x < 0 ? 1 : direction.x > 0 ? 2 : 0;
    anim_timer = anim_row == next_row ? anim_timer + dt : 0;
    anim_row = next_row;
    const Vector2 previous_position = position;
    const Vector2 displacement = Vector2Scale(Vector2Normalize(direction), move_speed * dt);
    position = Vector2Add(position, displacement);
    if (revive_time > 0) { // 复活期间沿平滑曲线回到起点
        revive_time -= dt;
        const float u = Clamp(1.0F - revive_time / 0.6F, 0.0F, 1.0F);
        position = Vector2Lerp(revive_from, PLAYER_START, u * u * (3 - 2 * u));
    }

    position.x = Clamp(position.x, BATTLE_AREA.x + radius, BATTLE_AREA.x + BATTLE_AREA.width - radius);
    position.y = Clamp(position.y, BATTLE_AREA.y + radius, BATTLE_AREA.y + BATTLE_AREA.height - radius);

    // AI 协助完成：后排僚机随主机移动产生拖尾，转向和停下时平滑过渡
    const Vector2 move_direction = Vector2Normalize(Vector2Subtract(position, previous_position));
    const float trail_distance = slow_mode ? 3.0F : 5.0F;
    const Vector2 target_trail = Vector2Scale(move_direction, -trail_distance);
    const float trail_transition_time = 0.08F;
    const float follow = 1.0F - exp(-3.0F * dt / trail_transition_time);
    rear_orb_trail = Vector2Lerp(rear_orb_trail, target_trail, follow);

    // 高速形态
    const Vector2 fast_offsets[4] = {
        {-42.0F, 11.0F}, {42.0F, 11.0F},
        {-21.0F, 47.0F}, {21.0F, 47.0F}
    };
    // 低速形态
    const Vector2 slow_offsets[4] = {
        {-22.0F, 22.0F}, {22.0F, 22.0F},
        {-11.0F, 41.0F}, {11.0F, 41.0F}
    };

    const float progress = orb_transition * orb_transition * (3.0F - 2.0F * orb_transition);
    wingman_offsets.clear();
    for (int i = 0; i < 4; ++i) {
        Vector2 offset = Vector2Lerp(fast_offsets[i], slow_offsets[i], progress);
        if (i >= 2) offset = Vector2Add(offset, rear_orb_trail);
        wingman_offsets.push_back(offset);
    }

    shoot();
    const Enemy* nearest = nullptr;
    for (const auto& enemy : enemies) {
        if (!nearest || Vector2DistanceSqr(position, enemy.get_position()) <
                        Vector2DistanceSqr(position, nearest->get_position())) nearest = &enemy;
    }
    aim(nearest);
    if (nearest) spell_manager.guide_wingmen(nearest->get_position());
}

void Player::shoot() {
    if (shoot_timer > 0.0F) return;
    shoot_timer += cooldown;
    audio::play(audio::Shot);
    spell_manager.add_player_spell({position.x - 10.0F, position.y - 16.0F});
    spell_manager.add_player_spell({position.x + 10.0F, position.y - 16.0F});
}

void Player::aim(const Enemy* enemy) {
    const float aim_cool_down = 0.125F;
    aim_timer += GetFrameTime();
    if (aim_timer < aim_cool_down) return;
    aim_timer -= aim_cool_down;

    for (const Vector2& offset : wingman_offsets)
        spell_manager.add_player_spell(Vector2Add(position, offset), true);

    if (!enemy) return;
    const Vector2 direction = Vector2Normalize(Vector2Subtract(enemy->get_position(), position));
    spell_manager.add_player_spell(position, false, atan2(direction.y, direction.x) * RAD2DEG);
    spell_manager.set_last_player_velocity(Vector2Scale(direction, 1170.0F));
}

void Player::hit() {
    if (!is_alive() || is_invincible()) return;
    --hp;
    invincible_timer = 2;
    if (hp == 0 && revive_cards > 0) {
        --revive_cards;
        revive_from = position;
        revive_time = 0.6F; // 从阵亡处滑回起点
        hp = max_hp;
        audio::play(audio::Revive);
    } else audio::play(audio::Hurt);
}

void Player::draw(Texture2D texture) const {
    if (!is_alive()) return;
    const float scale = 1.25F;
    const Texture2D& orb = spell_manager.blue_texture;
    const Rectangle orb_src{0.0F, 0.0F, static_cast<float>(orb.width), static_cast<float>(orb.height)};
    const float orb_width = orb_src.width * scale;
    const float orb_height = orb_src.height * scale;
    const Vector2 orb_origin{orb_width / 2.0F, orb_height / 2.0F};
    const float rotation = static_cast<float>(fmod(GetTime() * 180.0, 360.0));
    for (const Vector2& offset : wingman_offsets) {
        const Rectangle orb_dest{position.x + offset.x, position.y + offset.y, orb_width, orb_height};
        DrawTexturePro(orb, orb_src, orb_dest, orb_origin, rotation, WHITE);
    }

    const Rectangle src{float(static_cast<int>(anim_timer * 10) % 8 * 32), float(anim_row * 48),
                        float(32), float(48)};
    const float width = src.width * scale;
    const float height = src.height * scale;
    const Rectangle dest{position.x - width / 2.0F, position.y - height / 2.0F, width, height};
    const bool blink = is_invincible() && static_cast<int>(GetTime() * 10) % 2 == 0;
    DrawTexturePro(texture, src, dest, {}, 0, blink ? Fade(WHITE, 0.48F) : WHITE);
    if (is_invincible()) DrawCircleLinesV(position, 30, SKYBLUE);
    DrawCircleV(position, radius + 2, MAROON);
    DrawCircleV(position, radius, WHITE);
}
