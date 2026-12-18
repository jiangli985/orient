#include "game.h"
#include "audio.h"
#include "collision.h"
#include "raymath.h"
#include "motion.h"

Game::Game() : player(spells) {
    status();
}

void Game::spawn(const Enemy::Config& config, Vector2 start) {
    enemies.emplace_back(config, start);
    ++spawned;
}

void Game::stage_clear() {
    spells.clear();
    ++stage;
    audio::play(audio::Stage);
    stage_time = 0;
    spawned = 0;
    intro_time = 0; // 下一阶段先演出再出场
    player.refill();
}

bool Game::intro(float total, Vector2 point) {
    spawn_point = point;
    if (intro_time < 0) return false;
    intro_time += GetFrameTime();
    const float u = Clamp(intro_time / total, 0.0F, 1.0F);
    intro_current = Vector2Lerp(intro_from, spawn_point, u * u * (3 - 2 * u)); // 从上一战场的阵滑过来
    if (intro_time < total) return true;
    intro_time = -1;
    return false;
}

void Game::clear() {
    spells.clear();
    result = Result::Clear;
    audio::play(audio::Clear);
}

void Game::update() {
    if (result != Result::Playing) return;

    const float dt = GetFrameTime();
    stage_time += dt;
    total_time += dt;

    player.update(enemies);
    for (auto& enemy : enemies) enemy.update(spells, player);
    spells.update();
    condition_judge();

    if (result == Result::Playing && enemies.empty()) {
        status();
        if (spawned == 0 && !in_intro()) status(); // 切关后立即生成新关卡的敌人。
    }
}

void Game::condition_judge() {
    if (player_judge(player, spells) > 0) player.hit();
    if (!player.is_alive()) {
        result = Result::Lost;
        audio::play(audio::Lost);
        return;
    }
    for (auto& enemy : enemies) enemy.hit(static_cast<int>(enemy_judge(enemy, spells)));

    for (size_t i = enemies.size(); i > 0; --i) {
        auto& enemy = enemies[i - 1];
        if (enemy.hp > 0) continue;
        // 最后一阶段打空血后必须靠近才结束
        if (enemy.phase().approach &&
            Vector2Distance(player.get_position(), enemy.get_position()) > 70) continue;

        audio::play(audio::Break);
        if (enemy.phase_index + 1 < static_cast<int>(enemy.config->phases.size())) {
            enemy.next_phase();
            continue;
        }

        if (enemy.hp == 0) ++defeated;
        intro_from = enemy.get_position();
        enemies.erase(enemies.begin() + (i - 1));
    }
}

// 敌人配置 
// 图集名、帧宽高、每行帧数、左移、右移、施法、特殊动作、缩放。
// 每个阶段依次配置名称、血量、换招血量比例、每帧执行的状态函数。

// 第一关，每次同时生成五只莉莉白。
const Enemy::Config lily{
    "Lily", {"lily", 64, 64, {4}, 0, 0, 0},
    18,
    motion::path({{1.2F,{}}, {2.4F,{-46,28}}, {3.4F,{-16,46}}, {4.8F,{36,22}},
                  {5.8F,{}}, {6.6F,{}}, {7.4F,{}}}),
    {{"Flower Rain", 56, flower_rain}}
};

// 第二关
const Enemy::Config eternity{
    "Eternity", {"eternity", 80, 96, {6,6,6}, -1, 1, 2, -1, 1.2F},
    29,
    motion::path({{1,{}}, {2.5F,{-148,20}}, {3.7F,{-148,20}}, {6,{148,20}}, {7,{148,20}}, {8.5F,{}}}),
    {{"Spring Breeze", 260, spring_breeze},
     {"Golden Scales", 320, golden_scales}}
};

// 第三关
const Enemy::Config nemuno{
    "Nemuno", {"nemuno", 64, 96, {4,7,7}, -1, 1, 2, -1, 1.3F},
    26,
    motion::path({{0.6F,{}}, {1,{-190,0}}, {1.8F,{-190,0}}, {2.1F,{-100,140}},
          {2.7F,{-100,140}}, {3.3F,{180,0}}, {4.1F,{180,0}}, {4.4F,{80,120}}, {5.2F,{}}}),
    {{"Mountain Mist", 360, mountain_mist},
     {"Downpour", 420, downpour}}
};

// 第四关
const Enemy::Config narumi{
    "Narumi", {"narumi", 64, 96, {7,5,5,7}, 2, 1, 3, -1, 1.25F},
    26, motion::hover,
    {{"Star Sand", 315, star_sand},
     {"Stone Vortex", 350, stone_vortex}}
};

// 第五关
const Enemy::Config mai{
    "Mai", {"mai", 68, 114, {6,5,6,8}, -1, 1, 3, 2},
    25, motion::orbit(-80, 80),
    {{"Bamboo Dance", 205, twin_dance},
     {"Twin Spiral", 225, mai_spiral}}
};

const Enemy::Config satono{
    "Satono", {"satono", 64, 97, {6,5,6,8}, -1, 1, 3, 2, 1.12F},
    25, motion::orbit(80, 80),
    {{"Leaf Dance", 205, twin_dance},
     {"Twin Spiral", 225, satono_spiral}}
};

// 第六关
const Enemy::Config okina{
    "Okina", {"okina", 104, 112, {5,2,5,5}, 1, 1, 3, 2, 1.18F},
    32, motion::hover,
    {{"Four Seasons Corridor", 325, four_seasons},
     {"Chasing the Moon", 360, chase_moon},
     {"Secret Gate", 410, secret_gate}}
};

// 第七关
const Enemy::Config okina_ex{
    "Okina EX", {"okina_ex", 80, 95, {4,5,4}, 1, 1, 2, 1, 1.35F},
    30, motion::hover,
    {{"Reversed Seasons", 400, reverse_seasons},
     {"Lunar Eclipse", 450, lunar_eclipse},
     {"Endless Night", 500, endless_night},
     {"Secret Ring", 550, gap_ring, true}}
};

const vector<const Enemy::Config*>& get_enemy_types() {
    static const vector<const Enemy::Config*> enemy_types{
        &lily, &eternity, &nemuno, &narumi, &mai, &satono, &okina, &okina_ex
    };
    return enemy_types;
}

void Game::stage1() {
    if (spawned < 15) {
        spawn(lily, {120, 120});
        spawn(lily, {232, 170});
        spawn(lily, {344, 220});
        spawn(lily, {456, 170});
        spawn(lily, {568, 120});
    } else {
        stage_clear();
        status = [this] { stage2(); };
    }
}

void Game::stage2() {
    if (spawned == 0) {
        if (intro(intro_total, {344, 158})) return;
        spawn(eternity, {344, 158});
    }
    else {
        stage_clear();
        status = [this] { stage3(); };
    }
}

void Game::stage3() {
    if (spawned == 0) {
        if (intro(intro_total, {344, 135})) return;
        spawn(nemuno, {344, 135});
    }
    else {
        stage_clear();
        status = [this] { stage4(); };
    }
}

void Game::stage4() {
    if (spawned == 0) {
        if (intro(intro_total, {344, 150})) return;
        spawn(narumi, {344, 150});
    }
    else {
        stage_clear();
        status = [this] { stage5(); };
    }
}

void Game::stage5() {
    if (spawned == 0) {
        if (intro(intro_total, {344, 135})) return;
        spawn(mai, {195, 116});
        spawn(satono, {493, 116});
    } else {
        stage_clear();
        status = [this] { stage6(); };
    }
}

void Game::stage6() {
    if (spawned == 0) {
        if (intro(intro_total, {344, 155})) return;
        spawn(okina, {344, 155});
    }
    else {
        stage_clear();
        status = [this] { stage7(); };
    }
}

void Game::stage7() {
    if (spawned == 0) {
        if (intro(intro_total, {344, 160})) return;
        spawn(okina_ex, {344, 160});
    }
    else {
        // 通关演出：魔法阵平移出场后再结算
        if (clear_time < 0) {
            clear_from = intro_from;
            clear_time = 0;
            spells.clear();
        }
        clear_time += GetFrameTime();
        if (clear_time >= clear_total) clear();
    }
}
