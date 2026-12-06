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

        const Rectangle rec{it->position.x, it->position.y, it->frame_rec.width, it->frame_rec.height};
        if (CheckCollisionRecs(rec, BATTLE_AREA)) {
            ++it;
        } else {
            it = player_spells.erase(it); // 离开战斗区即清理
        }
    }
    for (auto it = enemy_spells.begin(); it != enemy_spells.end();) {
        it->update();

        const Rectangle rec{it->position.x, it->position.y, it->frame_rec.width, it->frame_rec.height};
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
        std::function<Vector2(Spell&)> motion,
        float angle) {
    player_spells.push_back(Spell(frame_rec, position, velocity, motion, angle, blue_texture));
}

void SpellManager::add_enemy_spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        std::function<Vector2(Spell&)> motion,
        float angle) {
    enemy_spells.push_back(Spell(frame_rec, position, velocity, motion, angle, red_texture));
}

Spell::Spell(
        const Rectangle frame_rec,
        const Vector2& position,
        const Vector2& velocity,
        std::function<Vector2(Spell&)> motion,
        float angle,
        const Texture2D& texture)
    : frame_rec(frame_rec),
      position(position),
      velocity(velocity),
      motion(motion),
      time(static_cast<float>(GetTime())),
      angle(angle),
      texture(texture) {}

void Spell::update() {
    velocity = motion(*this); // 使用自定义的更新函数更新速度
    auto scaled_velocity = Vector2Scale(velocity, GetFrameTime()); // 根据帧时间缩放速度
    position = Vector2Add(position, scaled_velocity); // 根据当前位置和速度更新下一帧位置

}

void Spell::draw() const {
    DrawTextureRec(texture, frame_rec, position, WHITE);
}
