#ifndef SPELLMANAGER_H
#define SPELLMANAGER_H

#include "raylib.h"
#include <array>
#include <functional>
#include <vector>
using std::array;
using std::function;
using std::vector;

// 同种弹共享的贴图信息，全局只存一份
enum SpellTypeId {
    EnemyBullet,
    PlayerShot,
    WingmanShot,
    HitMain0, HitMain1, HitMain2,
    HitWing0, HitWing1, HitWing2,
    SpellTypeCount
};

struct SpellType {
    Rectangle frame_rec;
    Texture2D texture{};
};

struct Spell {

    SpellTypeId type;
    Color tint = Color{255, 82, 121, 255};
    float radius; // 判定半径
    float length = 0.0F; // 普通弹为 0，激光为光束长度
    Vector2 position;
    Vector2 velocity;
    Vector2 angularvelocity; // 加速度
    float angle; // 朝向（度）
    bool aimed = false; // 是否已瞄准发射，默认没有
    float time;
    inline static const float laser_warning = 0.8F; // 激光预警时长
    float laser_duration = 0.0F; // 每束激光各自的持续时长
    bool laser_hit = false; // 每束激光只扣一次血
    vector<Vector2> laser_points; // 激光中心线，绘制和碰撞共用

    function<Vector2(Spell&)> motion; // 空表示匀速直线，有捕获的轨迹才填
    Spell(SpellTypeId type, const Vector2& position, const Vector2& velocity,
          const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion);
    Spell(SpellTypeId type, const Vector2& position, const Vector2& velocity,
          const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion,
          float angle);
    void update();
    void draw() const;
};

struct SpellManager {

    Texture2D blue_texture; // 自机弹贴图
    vector<Spell> enemy_spells; // 存储所有魔法弹的容器
    vector<Spell> player_spells;
    SpellManager();
    ~SpellManager();

    void clear();
    void guide_wingmen(Vector2 target);
    void update();
    void draw() const;
    void draw_player_spells() const;
    void draw_impacts() const;

    void add_player_spell(const Vector2& position, bool from_wingman = false);
    void add_player_spell(const Vector2& position, bool from_wingman, float angle);
    void set_last_player_velocity(const Vector2& velocity);
    void add_player_impact(const Spell& spell);
    Spell& add_enemy_spell(const Vector2& position, const Vector2& velocity,
                           const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion);
    Spell& add_enemy_spell(const Vector2& position, const Vector2& velocity,
                           const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion,
                           float angle, float length = 0.0F, float duration = 0.0F);

    const SpellType& type_of(const Spell& spell) const { return types[spell.type]; }

private:
    array<SpellType, SpellTypeCount> types; // 每种弹一份

    // 贴图矩形按类型换算到子弹位置，出界判断用
    Rectangle type_rect(const Spell& spell) const {
        const SpellType& type = types[spell.type];
        return {spell.position.x - type.frame_rec.width / 2.0F,
                spell.position.y - type.frame_rec.height / 2.0F,
                type.frame_rec.width, type.frame_rec.height};
    }

    Texture2D main_shot_texture;
    Texture2D main_hit_texture;
    Texture2D wingman_shot_texture;
    vector<Spell> hit_spells;
};

#endif
