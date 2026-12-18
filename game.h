#ifndef GAME_H
#define GAME_H
#include "player.h"
#include <functional>

enum class Result { Playing, Clear, Lost }; //  状态列表

inline constexpr const char* stage_names[] = {
    "Lily", "Eternity", "Nemuno", "Narumi", "Mai / Satono", "Okina", "Okina"
};

const vector<const Enemy::Config*>& get_enemy_types();

class Game {
private:
    SpellManager spells;
    Player player;
    vector<Enemy> enemies;
    int stage = 1;
    float stage_time = 0;
    float total_time = 0;
    int defeated = 0;
    Result result = Result::Playing; // 游戏进行状态
    std::function<void()> status = [this](void) { stage1(); };
    int spawned = 0; // 本关累计生成的敌人数
    float intro_time = -1; // 阶段演出计时，-1 表示没有演出
    Vector2 spawn_point{};
    Vector2 intro_from{}; // 上一战场的魔法阵位置
    Vector2 intro_current{};
    float clear_time = -1; // 通关过渡计时，-1 表示没有过渡
    Vector2 clear_from{};  // 最后一个敌人的魔法阵位置

    void spawn(const Enemy::Config& config, Vector2 start); // 生成函数
    void stage1();
    void stage2();
    void stage3();
    void stage4();
    void stage5();
    void stage6();
    void stage7();
    void stage_clear();                                    // 清理函数
    void clear();
    void condition_judge();                                // 游戏状态判断
    bool intro(float total, Vector2 point);                // 阶段演出，返回是否仍在演出
 
public:
    // 构造函数
    Game();
    void update();

    // 接口函数
    const SpellManager& get_spells() const { return spells; }
    const Player& get_player() const { return player; }
    const vector<Enemy>& get_enemies() const { return enemies; }
    int get_stage() const { return stage; }
    float get_stage_time() const { return stage_time; }
    float get_total_time() const { return total_time; }
    int get_defeated() const { return defeated; }
    Result get_result() const { return result; }
    static constexpr float intro_total = 2.6F;
    bool in_intro() const { return intro_time >= 0; }
    float get_intro_time() const { return intro_time; }
    Vector2 get_spawn_point() const { return intro_current; }
    static constexpr float clear_total = 1.6F;
    bool in_clear() const { return clear_time >= 0; }
    float get_clear_time() const { return clear_time; }
    Vector2 get_clear_from() const { return clear_from; }
};
#endif
