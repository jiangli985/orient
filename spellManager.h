#ifndef SPELLMANAGER_H
#define SPELLMANAGER_H

#include "raylib.h"
#include <functional>
#include <vector>
using std::vector;
using std::function;

struct Spell {

    Rectangle frame_rec;
    Texture2D texture{};
    float radius; // 判定半径
    float length = 0.0F; // 普通弹为 0，激光为光束长度
    Vector2 position;
    Vector2 velocity;
    Vector2 angularvelocity; // 加速度
    float angle; // 朝向（度）
    bool aimed = false; // 是否已瞄准发射，默认没有
    float time;
    inline static const float laser_warning = 0.8F; // 激光预警时长
    inline static const float laser_duration = 2.0F; // 激光持续时长
    bool laser_hit = false; // 每束激光只扣一次血
    vector<Vector2> laser_points; // 激光中心线，绘制和碰撞共用

    function<Vector2(Spell&)> motion;
    Spell(Rectangle frame_rec, const Vector2& position, const Vector2& velocity,
          const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion,
          const Texture2D& texture);
    Spell(Rectangle frame_rec, const Vector2& position, const Vector2& velocity,
          const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion,
          const Texture2D& texture, float angle);
    Vector2 texture_position() const;
    void update();
    void draw() const;
};

struct SpellManager {

    Texture2D blue_texture; // 自机弹贴图
    Texture2D red_texture; // 敌弹贴图
    vector<Spell> enemy_spells; // 存储所有魔法弹的容器
    vector<Spell> player_spells;
    SpellManager();
    ~SpellManager();

    void update();
    void draw() const;
    void draw_player_spells() const;
    void draw_impacts() const;

    void add_player_spell(const Vector2& position, bool from_wingman = false);
    void add_player_spell(const Vector2& position, bool from_wingman, float angle);
    void set_last_player_velocity(const Vector2& velocity);
    void add_player_impact(const Spell& spell);
    void add_enemy_spell(Rectangle frame_rec, const Vector2& position, const Vector2& velocity,
                         const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion);
    void add_enemy_spell(Rectangle frame_rec, const Vector2& position, const Vector2& velocity,
                         const Vector2& angularvelocity, float radius, function<Vector2(Spell&)> motion,
                         float angle, float length = 0.0F);

private:
    Texture2D main_shot_texture;
    Texture2D main_hit_texture;
    Texture2D wingman_shot_texture;
    vector<Spell> hit_spells;
};

#endif
