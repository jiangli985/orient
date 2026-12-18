#ifndef PLAYER_H
#define PLAYER_H
#include "enemy.h"

inline constexpr Rectangle BATTLE_AREA{32, 20, 624, 728};
inline constexpr Rectangle HUD_AREA{688, 20, 304, 728};
inline constexpr Vector2 PLAYER_START{344, 680};

class Enemy;

class Player {
private:
    static constexpr float speed = 300;
    static constexpr float cooldown = 0.083F;
    Vector2 position = PLAYER_START;
    Vector2 rear_orb_trail{};
    Vector2 revive_from{};
    float revive_time = 0; // 复活回位的剩余时间
    vector<Vector2> wingman_offsets;
    float orb_transition = 0;
    float radius = 1;
    int hp = max_hp;
    int invincible_cards = 3;
    int revive_cards = 3;
    float invincible_timer = 0;
    float shoot_timer = 0;
    float aim_timer = 0;
    int anim_row = 0;
    float anim_timer = 0;
    SpellManager& spell_manager;
    void shoot();
    void aim(const Enemy* enemy);

public:
    static constexpr int max_hp = 5;
    static constexpr const char* name = "博丽灵梦";
    explicit Player(SpellManager& sm) : spell_manager(sm) {}
    void update(const vector<Enemy>& enemies);
    void draw(Texture2D texture) const;
    void hit();
    void refill() { hp = max_hp; }
    void use_card();
    void debug_invincible() { invincible_timer = invincible_timer > 10 ? 0.0F : 9999.0F; }
    bool is_alive() const { return hp > 0; }
    bool is_invincible() const { return invincible_timer > 0; }
    Vector2 get_position() const { return position; }
    float get_radius() const { return radius; }
    int get_invincible_cards() const { return invincible_cards; }
    int get_revive_cards() const { return revive_cards; }
    int get_hp() const { return hp; }
    float get_invincible_timer() const { return invincible_timer; }
};
#endif
