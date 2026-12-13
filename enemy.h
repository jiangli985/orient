#ifndef ENEMY_H
#define ENEMY_H
#include "raylib.h"
#include "motion.h"
#include "player.h"
#include "spellManager.h"
using std::function;

class Enemy{
private:
    Texture2D texture;
    Vector2 position;
    int hp = 800;
    int max_hp = hp;
    int stage = 0;                 // 阶段：0 普通，1 螺旋，2 黄金角，3 追踪，4 激光
    const Player* target = nullptr; // 玩家，供追踪弹瞄准
    float invincible_timer = 0.0f; // 剩余无敌时间
    float radius = 12.0f;          // 判定半径
    int frame = 0;                 // 当前帧
    float frame_timer = 0.0f;      // 动画计时
    float shoot_timer = 0.0f;      // 开火冷却计时
    float aim_timer = 0.0f;        // 自机狙冷却计时
    float spell_angle = 0.0f;      // 弹幕发射角
    SpellManager& spell_manager;   // 子弹管理器
    
    // status
    void normal();
    void spiral();
    void gold();
    void aimed();
    void laser();

public:
    // 构造函数
    Enemy(Vector2 position, SpellManager& sm);
    ~Enemy();
    // 行为函数
    void update();
    void draw() const;
    void hit(int damage);
    void aim(const Player& player);
    function<void()> status {[this](){normal();}}; // 当前行为的更新函数
    // 接口函数
    bool is_alive() const;
    Vector2 get_position() const;
    float get_radius() const;
};

#endif
