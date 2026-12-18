#include "spellManager.h"
#include "player.h"
#include "motion.h"
#include "raymath.h"
#include <cmath>
#include <utility>
using std::erase_if;
using std::function;
using std::atan2;

SpellManager::SpellManager() {
    enemy_spells.reserve(8000); // 弹幕峰值很高，避免频繁扩容搬运
    Image blue_sheet = LoadImage("asset/yin_yang_01.png"); // 读取自机弹贴图到内存
    blue_texture = LoadTextureFromImage(blue_sheet); // 将图片载入显存
    UnloadImage(blue_sheet);

    Image main_shot = LoadImage("asset/reimu_blocks/red_streak.png");
    ImageRotateCCW(&main_shot); // 将弹头从朝右转为朝上
    main_shot_texture = LoadTextureFromImage(main_shot);
    UnloadImage(main_shot);
    main_hit_texture = LoadTexture("asset/reimu_blocks/red_talismans.png");
    wingman_shot_texture = LoadTexture("asset/reimu_blocks/blue_squares.png");

    const Rectangle bullet{0.0F, 0.0F, 16.0F, 16.0F};
    types[EnemyBullet] = {bullet, main_hit_texture};
    types[PlayerShot] = {{0.0F, 0.0F, 16.0F, 64.0F}, main_shot_texture};
    types[WingmanShot] = {bullet, wingman_shot_texture};
    for (int i = 0; i < 3; ++i) { // 命中特效后三格
        types[HitMain0 + i] = {{16.0F * (i + 1), 0.0F, 16.0F, 16.0F}, main_hit_texture};
        types[HitWing0 + i] = types[HitMain0 + i];
        types[HitWing0 + i].texture = wingman_shot_texture;
    }
}

SpellManager::~SpellManager() {
    UnloadTexture(blue_texture); // 卸载贴图
    UnloadTexture(main_shot_texture);
    UnloadTexture(main_hit_texture);
    UnloadTexture(wingman_shot_texture);
}

void SpellManager::clear() {
    enemy_spells.clear();
    player_spells.clear();
    hit_spells.clear();
}

void SpellManager::guide_wingmen(Vector2 target) {
    for (auto& spell : player_spells) {
        if (spell.type != WingmanShot) continue;
        const Vector2 direction = Vector2Normalize(Vector2Subtract(target, spell.position));
        spell.velocity = Vector2Scale(direction, 975.0F);
        spell.angle = atan2(direction.y, direction.x) * RAD2DEG;
    }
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
        const Rectangle rec = type_rect(*it);
        if (CheckCollisionRecs(rec, BATTLE_AREA)) {
            ++it;
        } else {
            it = player_spells.erase(it); // 离开战斗区即清理
        }
    }
    for (auto it = enemy_spells.begin(); it != enemy_spells.end();) {
        it->update();
        if (it->length > 0.0F) {
            if (it->time >= Spell::laser_warning + it->laser_duration) it = enemy_spells.erase(it);
            else ++it;
            continue;
        }
        // 还在环上蓄力、没有速度的子弹先不判出界，否则外圈贴着上边界的一截会被立刻删掉
        if (Vector2LengthSqr(it->velocity) == 0.0F) {
            ++it;
            continue;
        }

        // 用贴图左上角和宽高判断子弹是否还在战斗区
        const Rectangle rec = type_rect(*it);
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
        const SpellType& type = types[spell.type];
        const float scale = spell.type == WingmanShot ? 1.25F : 1.0F;
        const Rectangle dest{spell.position.x, spell.position.y,
                             type.frame_rec.width * scale, type.frame_rec.height * scale};
        DrawTexturePro(type.texture, type.frame_rec, dest,
                       {dest.width / 2.0F, dest.height / 2.0F}, 0.0F, faded);
    }
}

void SpellManager::draw_impacts() const {
    for (const auto& spell : hit_spells) {
        const SpellType& type = types[spell.type];
        // 随机朝向，避免排得太方正
        const Rectangle dest{spell.position.x, spell.position.y,
                             type.frame_rec.width * 1.25F, type.frame_rec.height * 1.25F};
        DrawTexturePro(type.texture, type.frame_rec, dest,
                       {dest.width / 2.0F, dest.height / 2.0F}, spell.angularvelocity.x, WHITE);
    }
}

void SpellManager::add_player_spell(const Vector2& position, bool from_wingman) {
    const SpellTypeId type = from_wingman ? WingmanShot : PlayerShot;
    const float speed = from_wingman ? 975.0F : 1170.0F;
    player_spells.emplace_back(type, position, Vector2{0.0F, -speed}, Vector2{},
                               8.0F, motion_constant);
}

void SpellManager::add_player_spell(const Vector2& position, bool from_wingman, float angle) {
    const SpellTypeId type = from_wingman ? WingmanShot : PlayerShot;
    const float speed = from_wingman ? 975.0F : 1170.0F;
    player_spells.emplace_back(type, position, Vector2{0.0F, -speed}, Vector2{},
                               8.0F, motion_constant, angle);
}

void SpellManager::set_last_player_velocity(const Vector2& velocity) {
    if (!player_spells.empty()) player_spells.back().velocity = velocity;
}

void SpellManager::add_player_impact(const Spell& spell) {
    const bool main_shot = spell.type == PlayerShot;
    // 后三格特效随机方向散开
    for (int i = 0; i < 3; ++i) {
        const SpellTypeId type = main_shot ? SpellTypeId(HitMain0 + i) : SpellTypeId(HitWing0 + i);
        Spell& impact = hit_spells.emplace_back(type, spell.position, Vector2{}, Vector2{}, 8.0F,
                                                motion_constant);
        impact.time = 0.0F;
        // 以弹道方向为基准呈扇形散开
        const Vector2 forward = Vector2Normalize(spell.velocity);
        const float jitter = static_cast<float>(GetRandomValue(-8, 8)) * DEG2RAD;
        const float spread = (static_cast<float>(i) - 1.0F) * 40.0F * DEG2RAD + jitter;
        impact.velocity = Vector2Scale(Vector2Rotate(forward, spread), 60.0F);
        impact.angularvelocity.x = static_cast<float>(GetRandomValue(0, 359));
    }
}

Spell& SpellManager::add_enemy_spell(
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion) {
    return enemy_spells.emplace_back(EnemyBullet, position, velocity, angularvelocity, radius, motion);
}

Spell& SpellManager::add_enemy_spell(
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion,
        float angle, float length, float duration) {
    Spell& spell = enemy_spells.emplace_back(EnemyBullet, position, velocity, angularvelocity, radius,
                                            motion, angle);
    spell.length = length;
    spell.laser_duration = duration;
    return spell;
}

Spell::Spell(
        const SpellTypeId type,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion)
    : type(type),
      radius(radius),
      position(position),
      velocity(velocity),
      angularvelocity(angularvelocity),
      time(0.0F),
      motion(motion) {angle = atan2(velocity.y, velocity.x) * RAD2DEG;}//由速度算出来

Spell::Spell(
        const SpellTypeId type,
        const Vector2& position,
        const Vector2& velocity,
        const Vector2& angularvelocity,
        float radius,
        function<Vector2(Spell&)> motion,
        float angle)
    : type(type),
      radius(radius),
      position(position),
      velocity(velocity),
      angularvelocity(angularvelocity),
      time(0.0F),
      motion(motion), angle(angle) {}//直接输入


void Spell::update() {
    const float dt = GetFrameTime();
    time += dt;
    if (motion) velocity = motion(*this); // 有自定义轨迹才更新速度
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
            draw_wave(3.0F, Fade(RED, 0.65F));
        } else {
            const float width = radius * 2.0F;
            draw_wave(width * 1.8F, Fade(RED, 0.22F)); // 外发光
            draw_wave(width * 1.25F, Fade(RED, 0.55F));
            draw_wave(width, RED);
            draw_wave(width * 0.45F, Fade(WHITE, 0.92F));
        }
        return;
    }
    // 半径只有 8，段数压到 14 看不出差别，但每帧少生成一半顶点
    const auto disc = [](Vector2 p, float r, Color color) { DrawCircleSector(p, r, 0, 360, 14, color); };
    DrawCircleGradient(position, radius * 2.1F, Fade(tint, 0.65F), Fade(tint, 0));
    disc(position, radius + 1, Color{43, 15, 44, 235});
    disc(position, radius, tint);
    disc(position, radius * 0.57F, WHITE);
}
