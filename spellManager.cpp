#include "spellManager.h"
#include "layout.h"
#include "motion.h"
#include "raymath.h"
#include <cmath>
#include <utility>
using std::erase_if;
using std::function;
using std::atan2;

SpellManager::SpellManager() {
    Image blue_sheet = LoadImage("asset/yin_yang_01.png"); // 读取自机弹贴图到内存
    Image red_sheet = LoadImage("asset/yin_yang_02.png"); // 读取敌弹贴图到内存
    blue_texture = LoadTextureFromImage(blue_sheet); // 将图片载入显存
    red_texture = LoadTextureFromImage(red_sheet);
    UnloadImage(blue_sheet);
    UnloadImage(red_sheet);

    Image main_shot = LoadImage("asset/reimu_blocks/red_streak.png");
    ImageRotateCCW(&main_shot); // 将弹头从朝右转为朝上
    main_shot_texture = LoadTextureFromImage(main_shot);
    UnloadImage(main_shot);
    main_hit_texture = LoadTexture("asset/reimu_blocks/red_talismans.png");
    wingman_shot_texture = LoadTexture("asset/reimu_blocks/blue_squares.png");
}

SpellManager::~SpellManager() {
    UnloadTexture(blue_texture); // 卸载贴图
    UnloadTexture(red_texture);
    UnloadTexture(main_shot_texture);
    UnloadTexture(main_hit_texture);
    UnloadTexture(wingman_shot_texture);
}

void SpellManager::update() {
    const float dt = GetFrameTime();
    const float hit_duration = 0.18F; // 命中特效存在时长
    for (auto& spell : hit_spells) {
        spell.time += dt;
        spell.position = Vector2Add(spell.position, Vector2Scale(spell.velocity, dt));
    }
    erase_if(hit_spells, [hit_duration](const Spell& spell) {
        return spell.time >= hit_duration;
    });

    for (auto it = player_spells.begin(); it != player_spells.end();) {
        it->update();

        // 用贴图左上角和宽高判断子弹是否还在战斗区
        const Vector2 top_left = it->texture_position();
        const Rectangle rec{top_left.x, top_left.y, it->frame_rec.width, it->frame_rec.height};
        if (CheckCollisionRecs(rec, BATTLE_AREA)) {
            ++it;
        } else {
            it = player_spells.erase(it); // 离开战斗区即清理
        }
    }
    for (auto it = enemy_spells.begin(); it != enemy_spells.end();) {
        it->update();
        if (it->length > 0.0F) {
            if (it->time >= Spell::laser_warning + Spell::laser_duration) it = enemy_spells.erase(it);
            else ++it;
            continue;
        }

        // 用贴图左上角和宽高判断子弹是否还在战斗区
        const Vector2 top_left = it->texture_position();
        const Rectangle rec{top_left.x, top_left.y, it->frame_rec.width, it->frame_rec.height};
        if (CheckCollisionRecs(rec, BATTLE_AREA)) {
            ++it;
        } else {
            it = enemy_spells.erase(it); // 离开战斗区即清理
        }
    }
}

void SpellManager::draw() const {
    for (const auto& spell : enemy_spells) {
        spell.draw();
    }
}

void SpellManager::draw_player_spells() const {
    const Color faded = Fade(WHITE, 0.5F);
    for (const auto& spell : player_spells) {
        const float scale = spell.texture.id == wingman_shot_texture.id ? 1.25F : 1.0F;
        const Rectangle dest{spell.position.x, spell.position.y,
                             spell.frame_rec.width * scale, spell.frame_rec.height * scale};
        DrawTexturePro(spell.texture, spell.frame_rec, dest,
                       {dest.width / 2.0F, dest.height / 2.0F}, 0.0F, faded);
    }
}

void SpellManager::draw_impacts() const {
    for (const auto& spell : hit_spells) {
        // 随机朝向，避免排得太方正
        const Rectangle dest{spell.position.x, spell.position.y,
                             spell.frame_rec.width * 1.25F, spell.frame_rec.height * 1.25F};
        DrawTexturePro(spell.texture, spell.frame_rec, dest,
                       {dest.width / 2.0F, dest.height / 2.0F}, spell.angularvelocity.x, WHITE);
    }
}

void SpellManager::add_player_spell(const Vector2& position, bool from_wingman) {
    const Rectangle frame{0.0F, 0.0F, 16.0F, from_wingman ? 16.0F : 64.0F};
    const Texture2D& texture = from_wingman ? wingman_shot_texture : main_shot_texture;
    const float speed = from_wingman ? 975.0F : 1170.0F;
    player_spells.emplace_back(frame, position, Vector2{0.0F, -speed}, Vector2{},
                               8.0F, motion_constant, texture);
}

void SpellManager::add_player_spell(const Vector2& position, bool from_wingman, float angle) {
    const Rectangle frame{0.0F, 0.0F, 16.0F, from_wingman ? 16.0F : 64.0F};
    const Texture2D& texture = from_wingman ? wingman_shot_texture : main_shot_texture;
    const float speed = from_wingman ? 975.0F : 1170.0F;
    player_spells.emplace_back(frame, position, Vector2{0.0F, -speed}, Vector2{},
                               8.0F, motion_constant, texture, angle);
}

void SpellManager::set_last_player_velocity(const Vector2& velocity) {
    if (!player_spells.empty()) player_spells.back().velocity = velocity;
}

void SpellManager::add_player_impact(const Spell& spell) {
    const bool main_shot = spell.texture.id == main_shot_texture.id;
    const Texture2D& texture = main_shot ? main_hit_texture : wingman_shot_texture;
    // 后三格特效随机方向散开
    for (int i = 0; i < 3; ++i) {
        Spell& impact = hit_spells.emplace_back(spell);
        impact.texture = texture;
        impact.frame_rec = {16.0F * (i + 1), 0.0F, 16.0F, 16.0F};
        impact.time = 0.0F;
        // 以弹道方向为基准呈扇形散开
        const Vector2 forward = Vector2Normalize(spell.velocity);
        const float jitter = static_cast<float>(GetRandomValue(-8, 8)) * DEG2RAD;
        const float spread = (static_cast<float>(i) - 1.0F) * 40.0F * DEG2RAD + jitter;
        impact.velocity = Vector2Scale(Vector2Rotate(forward, spread), 60.0F);
        impact.angularvelocity.x = static_cast<float>(GetRandomValue(0, 359));
    }
}

void SpellManager::add_enemy_spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion) {
    enemy_spells.emplace_back(frame_rec, position, velocity, angularvelocity, radius, motion, main_hit_texture);
}

void SpellManager::add_enemy_spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion,
        float angle, float length) {
    Spell& spell = enemy_spells.emplace_back(frame_rec, position, velocity, angularvelocity, radius,
                                            motion, main_hit_texture, angle);
    spell.length = length;
}

Spell::Spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion,
        const Texture2D& texture)
    : frame_rec(frame_rec),
      texture(texture),
      radius(radius),
      position(position),
      velocity(velocity),
      angularvelocity(angularvelocity),
      time(0.0F),
      motion(motion) {angle = atan2(velocity.y, velocity.x) * RAD2DEG;}//由速度算出来

Spell::Spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion,
        const Texture2D& texture,
        float angle)
    : frame_rec(frame_rec),
      texture(texture),
      radius(radius),
      position(position),
      velocity(velocity),
      angularvelocity(angularvelocity),
      time(0.0F),
      motion(motion), angle(angle) {}//直接输入




Vector2 Spell::texture_position() const {
    return {position.x - frame_rec.width / 2.0F, position.y - frame_rec.height / 2.0F};
}

void Spell::update() {
    const float dt = GetFrameTime();
    time += dt;
    velocity = motion(*this); // 使用自定义的更新函数更新速度
    velocity = Vector2Add(velocity, Vector2Scale(angularvelocity, dt));
    position = Vector2Add(position, Vector2Scale(velocity, dt));
}

void Spell::draw() const {
    if (length > 0.0F) {
        const auto draw_wave = [this](float width, Color color) {
            for (size_t i = 1; i < laser_points.size(); ++i) {
                DrawLineEx(laser_points[i - 1], laser_points[i], width, color);
                DrawCircleV(laser_points[i], width / 2.0F, color); // 补齐相邻线段的接缝
            }
            DrawCircleV(position, width / 2.0F, color);
        };
        if (time < laser_warning) {
            draw_wave(2.0F, Fade(RED, 0.65F));
        } else {
            const float width = radius * 2.0F;
            draw_wave(width, RED);
            draw_wave(width * 0.4F, WHITE);
        }
        return;
    }
    // 贴图长轴本来就是横的，直接对齐朝向
    const float rotation = angle;
    const float scale = 1.5F;
    const Rectangle dest{position.x, position.y, frame_rec.width * scale, frame_rec.height * scale};
    DrawTexturePro(texture, frame_rec, dest,
                   {dest.width / 2.0F, dest.height / 2.0F}, rotation, WHITE);
}
