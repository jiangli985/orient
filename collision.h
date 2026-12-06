#ifndef COLLISION_H
#define COLLISION_H

#include "enemy.h"
#include "player.h"
#include "spellManager.h"

float player_judge(Player&, SpellManager&); // 返回玩家本帧受到的伤害，并移除命中的敌弹
float enemy_judge(Enemy&, SpellManager&);   // 返回敌人本帧受到的伤害，并移除命中的自机弹
void update(Player&, Enemy&, SpellManager&); // 判定并结算伤害

#endif
