#ifndef PLAYER_H
#define PLAYER_H
#include "raylib.h"
#include <functional>
#include <vector>

struct Bullet {
    Vector2 position;
    Vector2 velocity;
};

class Player{
private:
    Texture2D texture;   // 贴图，左上角第一帧
    Vector2 position;
    float speed = 300.0f;
    float slow = 0.4f;   // 按住 Shift 时速度的倍率
    float radius = 4.0f; // 判定半径
    int hp = 3;          // 生命值
    int invincible_cards = 3; // 无敌卡数量，按 X 使用
    int revive_cards = 3;     // 复活卡数量，血耗尽时自动消耗
    float invincible_time = 2.0f; // 受击后的无敌时长，秒
    float invincible_timer = 0.0f; // 剩余无敌时间
    float shoot_cool_down = 0.08f; // 两次射击的最短间隔
    float shoot_timer = 0.0f;      // 射击冷却计时
    int anim_frame = 0;            // 动画当前帧
    int anim_row = 0;              // 动画行：0 前后，1 左，2 右
    float anim_timer = 0.0f;       // 动画计时
    bool moving = false;           // 本帧是否在移动
    std::vector<Bullet> bullets;   // 自机弹
// 状态
    void update_bullets(); // 移动并清理出屏子弹
    void normal();     // 普通状态：无额外逻辑
    void invincible(); // 无敌状态：计时结束切回普通
    void dead();       // 死亡状态：无逻辑

public:
    // 构造和析构
    Player(Vector2 position);
    ~Player();

    // 行为函数
    void update();
    std::function<void()> status {[this](){normal();}}; // 当前状态的更新函数，切换时重新赋值
    void draw() const;
    void shoot();
    void hit(); // 被敌弹命中，供碰撞检测调用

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
