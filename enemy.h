#ifndef ENEMY_H
#define ENEMY_H
#include "attack.h"
#include "player.h"
#include <functional>

struct Sheet {        // 贴图
    const char* file;
    int width, height;
    vector<int> frames; // 每行有效帧数
    int left, right, cast, special = -1; // 待机为第 0 行，负的移动行号表示水平镜像
    float scale = 1.0F;
    Rectangle source(int row, float seconds) const;
};

class Enemy {
public:
    struct Phase {
        const char* name;
        int hp;
        std::function<void(Enemy&, SpellManager&)> update;
        bool approach = false; // 打空血后还需玩家靠近才算结束，期间敌人不动
    };

    struct Config {
        const char* name;
        Sheet sheet;
        float radius;
        std::function<Vector2(float)> movement;
        vector<Phase> phases;
    };

    Enemy(const Config& config, Vector2 start);
    void next_phase();
    void update(SpellManager& spells, const Player& player);
    void fire(SpellManager& spells, int slot, const Attack& attack);
    void hit(int damage);
    Vector2 get_position() const { return position; }
    float get_radius() const { return config->radius; }
    const Phase& phase() const { return config->phases[phase_index]; }

    const Config* config;
    int phase_index = 0;
    int hp;
    float phase_time = 0;
    int row = 0;
    float frame_time = 0;
    float intro = 0; // 阶段衔接演出剩余时间

private:
    Vector2 start; 
    Vector2 position;   // 偏移量
    float alive_time = 0;
    float action_time = 0;
    float action_cooldown = 0;
    vector<AttackState> states;  // 攻击函数状态
    const Player* target = nullptr; // 攻击目标
};

#endif
