#include "collision.h"

float player_judge(Player& player, SpellManager& spell_manager) {
    float count = 0.0F; // 总伤害

    for (auto it = spell_manager.enemy_spells.begin(); it != spell_manager.enemy_spells.end();) {
        const Rectangle rec{it->position.x, it->position.y, it->frame_rec.width, it->frame_rec.height};
        if (CheckCollisionCircleRec(player.get_position(), player.get_radius(), rec)) {
            count += 1.0F;
            it = spell_manager.enemy_spells.erase(it);
        } else {
            ++it;
        }
    }
    return count;
}

float enemy_judge(Enemy& enemy, SpellManager& spell_manager) {
    float count = 0.0F; // 总伤害

    for (auto it = spell_manager.player_spells.begin(); it != spell_manager.player_spells.end();) {
        const Rectangle rec{it->position.x, it->position.y, it->frame_rec.width, it->frame_rec.height};
        if (CheckCollisionCircleRec(enemy.get_position(), enemy.get_radius(), rec)) {
            count += 10.0F;
            it = spell_manager.player_spells.erase(it);
        } else {
            ++it;
        }
    }
    return count;
}

void update(Player& player, Enemy& enemy, SpellManager& spell_manager) {
    if (!player.is_alive() || !enemy.is_alive()) return; // getstatus

    // 玩家：每颗命中扣 1 血（hit 内部处理无敌/死亡）
    const float player_damage = player_judge(player, spell_manager);
    for (int i = 0; i < static_cast<int>(player_damage); ++i) {
        player.hit();
    }

    // 敌人：累加伤害后一次结算
    const float enemy_damage = enemy_judge(enemy, spell_manager);
    if (enemy_damage > 0.0F) enemy.hit(static_cast<int>(enemy_damage));
}
