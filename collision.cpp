#include "collision.h"
// 使用了raylib自带的checkcollisionCircles
float player_judge(Player& player, SpellManager& spell_manager) {
    float count = 0.0F; // 总伤害

    for (auto it = spell_manager.enemy_spells.begin(); it != spell_manager.enemy_spells.end();) {
        if (it->length > 0.0F) {
            if (it->time >= Spell::laser_warning && !it->laser_hit && !player.is_invincible()) {
                const float radius = player.get_radius() + it->radius;
                const auto& points = it->laser_points;
                for (size_t i = 1; i < points.size(); ++i) {
                    if (CheckCollisionCircleLine(player.get_position(), radius, points[i - 1], points[i])) {
                        count += 1.0F;
                        it->laser_hit = true;
                        break;
                    }
                }
            }
            ++it;
        } else if (CheckCollisionCircles(player.get_position(), player.get_radius(), it->position, it->radius)) {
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
        if (CheckCollisionCircles(enemy.get_position(), enemy.get_radius(), it->position, it->radius)) {
            count += 1.0F;
            spell_manager.add_player_impact(*it);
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
