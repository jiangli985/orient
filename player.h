#ifndef PLAYER_H
#define PLAYER_H
#include "raylib.h"
#include "spellManager.h"
#include <functional>
#include <vector>
using std::vector;
using std::function;

class Enemy;

class Player{
private:
    Texture2D texture;   // 贴图，左上角第一帧
    Vector2 position;
    const Vector2 revive_point{344.0F, 680.0F}; // 复活点，战斗区底部中轴
    Vector2 rear_orb_trail{}; // 后排僚机的拖尾偏移
    vector<Vector2> wingman_offsets;
    float speed = 300.0f;
    float slow = 0.4f;   // 按住 Shift 时速度的倍率
    float orb_transition = 0.0F; // 阴阳玉由高速形态切到低速形态的进度
    float radius = 1.0f; // 判定半径
    int hp = 3;          // 生命值
    int invincible_cards = 3; // 无敌卡数量，按 X 使用
    int revive_cards = 3;     // 复活卡数量，血耗尽时自动消耗
    float invincible_time = 2.0f; // 受击后的无敌时长，秒
    float invincible_timer = 0.0f; // 剩余无敌时间
    float shoot_cool_down = 0.08333f; // 两次射击的最短间隔
    float shoot_timer = 0.0f;      // 射击冷却计时
    float aim_timer = 0.0f;        // 自机狙冷却计时
    int anim_frame = 0;            // 动画当前帧
    int anim_row = 0;              // 动画行：0 前后，1 左，2 右
    float anim_timer = 0.0f;       // 动画计时
    bool moving = false;           // 本帧是否在移动
    SpellManager& spell_manager;   // 子弹管理器
// 状态
    void normal();     // 普通状态：无额外逻辑
    void invincible(); // 无敌状态：计时结束切回普通
    void dead();       // 死亡状态：无逻辑

public:
    // 构造和析构
    Player(Vector2 position, SpellManager& sm);
    ~Player();

    // 行为函数
    void update();
    function<void()> status {[this](){normal();}}; // 当前状态的更新函数，切换时重新赋值
    void draw() const;
    void shoot();
    void aim(const Enemy& enemy); // 自机狙
    void hit(); // 被敌弹命中，供碰撞检测调用
    void debug_invincible(); // 调试：按 F 开启无敌

    // 接口函数
    bool is_alive() const;
    bool is_invincible() const;
    Vector2 get_position() const;
    float get_radius() const;
    int get_invincible_cards() const;
    int get_revive_cards() const;
    int get_hp() const;
    float get_invincible_timer() const;
    const char* get_state_name() const;
};

#endif;
