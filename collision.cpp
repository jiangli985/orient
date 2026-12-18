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
        } else {
            // 内联的平方距离比较，省掉每帧几千次碰撞函数调用
            const float dx = player.get_position().x - it->position.x;
            const float dy = player.get_position().y - it->position.y;
            const float reach = player.get_radius() + it->radius;
            if (dx * dx + dy * dy > reach * reach) {
                ++it;
                continue;
            }
            count += 1.0F;
            it = spell_manager.enemy_spells.erase(it);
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
