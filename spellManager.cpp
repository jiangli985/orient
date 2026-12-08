#include "spellManager.h"
#include "layout.h"
#include "raymath.h"

SpellManager::SpellManager() {
    Image blue_sheet = LoadImage("asset/yin_yang_01.png"); // 读取自机弹贴图到内存
    Image red_sheet = LoadImage("asset/yin_yang_02.png"); // 读取敌弹贴图到内存
    blue_texture = LoadTextureFromImage(blue_sheet); // 将图片载入显存
    red_texture = LoadTextureFromImage(red_sheet);
    UnloadImage(blue_sheet);
    UnloadImage(red_sheet);
}

SpellManager::~SpellManager() {
    UnloadTexture(blue_texture); // 卸载贴图
    UnloadTexture(red_texture);
}

void SpellManager::update() {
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
    for (const auto& spell : player_spells) {
        spell.draw();
    }
}

void SpellManager::add_player_spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        std::function<Vector2(Spell&)> motion) {
    player_spells.emplace_back(frame_rec, position, velocity, angularvelocity, radius, motion, blue_texture);
}

void SpellManager::add_enemy_spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        std::function<Vector2(Spell&)> motion) {
    enemy_spells.emplace_back(frame_rec, position, velocity, angularvelocity, radius, motion, red_texture);
}

Spell::Spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        std::function<Vector2(Spell&)> motion,
        const Texture2D& texture)
    : frame_rec(frame_rec),
      texture(texture),
      radius(radius),
      position(position),
      velocity(velocity),
      angularvelocity(angularvelocity),
      time(static_cast<float>(GetTime())),
      motion(motion) {}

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
    DrawTextureRec(texture, frame_rec, texture_position(), WHITE);
}
