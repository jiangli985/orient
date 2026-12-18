#include "ui.h"
#include "audio.h"
#include <algorithm>
#include <cmath>
using std::ceil;
using std::cos;
using std::round;
using std::sin;
using std::sort;
using std::string;
using std::unique;

namespace {
const Color ivory{255, 239, 208, 255};
const Color gold{240, 194, 127, 255};
const Color muted{199, 171, 165, 255};
const Color rose{252, 108, 117, 255};
const Color ink{23, 13, 25, 245};
const Sheet sheet{"reimu", 32, 48, {8,8,8}, 1, 2, 0};

void label(Font font, const char* text, float x, float y, float size, Color color,
           float spacing = 1, bool center = true) {
    if (center) x -= MeasureTextEx(font, text, size, spacing).x / 2;
    DrawTextEx(font, text, {round(x), y}, size, spacing, color);
}

void rule(int x, int y, int width) {
    DrawRectangleGradientH(x - width, y, width, 1, Fade(gold, 0), gold);
    DrawRectangleGradientH(x, y, width, 1, gold, Fade(gold, 0));
    DrawPoly({float(x), float(y)}, 4, 4, 0, gold);
}

void border(Rectangle r, Color c) {
    DrawRectangleLinesEx(r, 1, Fade(c, 0.6F));
    for (float dx : {-1.0F, 1.0F}) {
        for (float dy : {-1.0F, 1.0F}) {
            const Vector2 p{r.x + (1 + dx) * r.width / 2, r.y + (1 + dy) * r.height / 2};
            DrawLineEx(p, {p.x - dx * 26, p.y}, 2, c);
            DrawLineEx(p, {p.x, p.y - dy * 26}, 2, c);
            DrawPoly(p, 4, 4, 0, c);
        }
    }
}

void halo(Vector2 p, float radius, float angle, Color color) {
    DrawCircleGradient(p, radius * 1.45F, Fade(color, 0.42F), Fade(color, 0));
    DrawCircleLinesV(p, radius, Fade(color, 0.75F));
    DrawCircleLinesV(p, radius - 5, Fade(color, 0.4F));
    for (int i = 0; i < 3; ++i)
        DrawPolyLinesEx(p, 4, radius - 5, angle + 30 * i, 1, Fade(color, 0.42F));
    for (int i = 0; i < 12; ++i) {
        const float a = (angle + i * 30) * DEG2RAD;
        DrawPoly({p.x + radius * cos(a), p.y + radius * sin(a)}, 4,
                 i % 3 == 0 ? 5.0F : 2.0F, angle, color);
    }
}
}

UI::UI() {
    background = LoadTexture("asset/moonlit-shrine.png");
    SetTextureFilter(background, TEXTURE_FILTER_BILINEAR);
    battle_frame = LoadTexture("asset/playground.png");
    SetTextureFilter(battle_frame, TEXTURE_FILTER_BILINEAR);
    string glyphs = "关卡「」月下异闻选择自机左右切换出发灵符集中直射追踪道中迎击首领"
        "生命复活无敌卡击破用时低速移动自动射击调试通关结算全境平定挑战失败进入返回选角"
        "剩余秒第阶段开启方向键受伤";
    auto load = [&](const Sheet& sheet) {
        if (!textures.contains(sheet.file))
            textures[sheet.file] = LoadTexture(TextFormat("asset/sprite_sheets/%s.png", sheet.file));
    };
    load(sheet);
    glyphs += Player::name;
    glyphs += "标题";
    for (const char* name : stage_names) glyphs += name;
    for (const auto* enemy : get_enemy_types()) {
        load(enemy->sheet);
        glyphs += enemy->name;
        for (const auto& phase : enemy->phases) glyphs += phase.name;
    }

    int count = 0;
    int* codes = LoadCodepoints(glyphs.c_str(), &count);
    vector<int> chars(codes, codes + count);
    UnloadCodepoints(codes);
    for (int i = 32; i < 127; ++i) chars.push_back(i);
    sort(chars.begin(), chars.end());
    chars.erase(unique(chars.begin(), chars.end()), chars.end());
    body = LoadFontEx("C:/Windows/Fonts/simhei.ttf", 36, chars.data(), int(chars.size()));
    heading = LoadFontEx("C:/Windows/Fonts/simkai.ttf", 88, chars.data(), int(chars.size()));
    roman = LoadFontEx("C:/Windows/Fonts/georgia.ttf", 40, nullptr, 0);
    for (auto font : {body, heading, roman}) SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
}

UI::~UI() {
    for (auto& [name, texture] : textures) UnloadTexture(texture);
    UnloadTexture(background);
    UnloadTexture(battle_frame);
    for (auto font : {body, heading, roman}) UnloadFont(font);
}

void UI::update() {
    const bool confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_Z);
    if (!game) {
        if (confirm && choice == 0) {
            game.emplace();
            audio::play(audio::Confirm);
        }
    } else if (game->get_result() != Result::Playing) {
        if (IsKeyPressed(KEY_R) || confirm) {
            game.reset();
            choice = 0;
        }
    } else {
        game->update();
    }
    audio::update();
}

void UI::draw() const {
    if (game) battle(*game);
    else select(choice);
}

void UI::select(int choice) const {
    DrawTexturePro(background, {0, 0, float(background.width), background.width * 0.75F},
                   {0, 0, 1024, 768}, {}, 0, WHITE);
    DrawRectangleGradientV(0, 0, 1024, 768, Fade(ink, 0.07F), Fade(ink, 0.78F));
    border({23, 23, 978, 722}, Fade(gold, 0.55F));
    const float t = float(GetTime());
    const Rectangle card{384, 150, 256, 317};
    DrawRectangleRec(card, Fade(ink, 0.84F));
    DrawRectangleGradientV(384, 150, 256, 317, Fade(rose, 0.28F), Fade(ink, 0));
    border(card, gold);
    halo({512, 259}, 77, t * 10, gold);
    const float scale = 3.2F;
    DrawTexturePro(textures.at(sheet.file), sheet.source(0, t),
                   {512, 258 + 4 * sin(t * 2), 32 * scale, 48 * scale},
                   {16 * scale, 24 * scale}, 0, WHITE);
    label(heading, Player::name, 512, 352, 34, ivory, 3);
    label(roman, "REIMU", 512, 395, 15, gold, 5);
    label(body, "追踪灵符", 512, 425, 19, ivory, 3);

    if (choice == 0) {
        DrawRectangleGradientH(355, 528, 157, 46, Fade(MAROON, 0), Color{153, 40, 50, 255});
        DrawRectangleGradientH(512, 528, 157, 46, Color{153, 40, 50, 255}, Fade(MAROON, 0));
    }
    label(body, "Enter / Z   出发", 512, 538, 23, choice == 0 ? ivory : muted, 2);
}

void UI::hud(const Game& game) const {
    const auto& player = game.get_player();
    constexpr int top = int(HUD_AREA.y);
    constexpr int left = int(HUD_AREA.x) + 16;
    constexpr int right = int(HUD_AREA.x + HUD_AREA.width) - 16;
    constexpr int center = (left + right) / 2;
    // 对齐底图的三组横栏，每组内按行高定位。
    constexpr int row_height = 41;
    constexpr int group_step = 104;
    constexpr int info_y = top + 81;
    constexpr int life_y = info_y + group_step;
    constexpr int card_y = life_y + group_step;
    const char* stage = game.get_stage() == 7 ? "FINAL" : TextFormat("STAGE  %d", game.get_stage());
    label(roman, stage, center + 2, top + 8, 38, BLACK, 3);
    label(roman, stage, center, top + 5, 38, gold, 3);
    label(roman, stage, center, top + 4, 38, ivory, 3);

    auto row = [&](const char* name, float y, Color color, const char* value = nullptr) {
        label(heading, name, left + 1, y - 11, 26, BLACK, 2, false);
        label(heading, name, left, y - 13, 26, color, 2, false);
        if (value) {
            const float x = right - MeasureTextEx(body, value, 24, 2).x;
            label(body, value, x + 1, y - 10, 24, BLACK, 2, false);
            label(body, value, x, y - 12, 24, ivory, 2, false);
        }
    };
    const Color pink{255, 174, 197, 255};
    row("关卡", info_y, ivory, stage_names[game.get_stage() - 1]);
    row("自机", info_y + row_height, ivory, Player::name);

    // 图标槽从右侧对齐，亮暗图案在图集中相隔 36 像素。
    constexpr int icon_size = 30;
    constexpr int icon_step = icon_size + 5;
    auto icons = [&](float y, int count, int slots, Rectangle full) {
        const Rectangle empty{full.x + 36, full.y, full.width, full.height};
        const int x = right - icon_size - (slots - 1) * icon_step;
        for (int i = 0; i < slots; ++i) {
            const Rectangle slot{float(x + i * icon_step), y - icon_size / 2, icon_size, icon_size};
            DrawTexturePro(battle_frame, i < count ? full : empty, slot, {}, 0, WHITE);
        }
    };
    row("生命", life_y, pink);
    icons(life_y, player.get_hp(), Player::max_hp, {66, 68, 32, 30});
    row("复活卡", life_y + row_height, {166, 255, 191, 255});
    icons(life_y + row_height, player.get_revive_cards(), 3, {137, 64, 34, 34});

    row("无敌卡", card_y, pink);
    const int cards = player.get_invincible_cards();
    constexpr int bar_width = (Player::max_hp - 1) * icon_step + icon_size;
    constexpr int bar_x = right - bar_width;
    DrawRectangle(bar_x, card_y - 12, bar_width, 24, ink);
    DrawRectangleLinesEx({bar_x, card_y - 12, bar_width, 24}, 1, pink);
    DrawRectangleGradientV(bar_x + 4, card_y - 8, (bar_width - 8) * cards / 3, 16,
                           {255, 241, 246, 255}, pink);
    label(roman, cards == 3 ? "MAX" : TextFormat("%d / 3", cards),
          bar_x + bar_width / 2, card_y - 11, 20, cards >= 2 ? MAROON : ivory, 2);
    row("击破", card_y + row_height, {187, 241, 216, 255}, TextFormat("%04d", game.get_defeated()));
    const int time = int(game.get_total_time());
    row("用时", card_y + 2 * row_height, {213, 188, 255, 255}, TextFormat("%02d:%02d", time / 60, time % 60));
    if (player.is_invincible()) {
        label(body, player.get_invincible_timer() > 10 ? "调试无敌" :
              TextFormat("无敌  %.1f s", player.get_invincible_timer()), center, top + 419, 19, SKYBLUE);
    }
    // 右下魔法阵中央：帧率与按键提醒
    constexpr int help_y = top + 568;
    DrawRectangleRounded({center - 114, help_y - 48, 228, 96}, 0.2F, 8, Fade(ink, 0.78F));
    label(roman, TextFormat("FPS %d", GetFPS()), center, help_y - 38, 20, gold, 2);
    rule(center, help_y - 10, 98);
    label(body, "方向键 移动  Shift 低速", center, help_y - 1, 16, ivory);
    label(body, "X 符卡  F 无敌  H 受伤", center, help_y + 22, 16, ivory);
}

void UI::battle(const Game& game) const {
    // 1. 界面
    const Rectangle src{0, 0, float(background.width), float(background.height)};
    DrawTexture(battle_frame, 0, 0, WHITE);
    BeginScissorMode(int(BATTLE_AREA.x), int(BATTLE_AREA.y), int(BATTLE_AREA.width), int(BATTLE_AREA.height));
    DrawTexturePro(background, src, BATTLE_AREA, {}, 0, {197, 166, 184, 255});

    // 2. 物品绘制：己方弹、敌人、自机
    game.get_spells().draw_player_spells();
    for (const auto& enemy : game.get_enemies()) {
        const Sheet& sheet = enemy.config->sheet;
        const Vector2 pos = enemy.get_position();
        const float w = sheet.width * sheet.scale, h = sheet.height * sheet.scale;
        DrawTexturePro(textures.at(sheet.file), sheet.source(enemy.row, enemy.frame_time),
                       {pos.x, pos.y, w, h}, {w / 2, h / 2}, 0, WHITE);
        if (enemy.intro > 0) { // 阶段衔接的魔法阵与招式名
            const float fade = std::min(1.0F, (1.6F - enemy.intro) / 0.25F);
            DrawTexturePro(battle_frame, {64, 128, 256, 256}, {pos.x, pos.y, 228, 228},
                           {114, 114}, game.get_stage_time() * 18, Fade(WHITE, fade));
            label(body, enemy.phase().name, pos.x, pos.y + 130, 34, Fade(ivory, fade), 2);
        }
    }
    // 自机靠近顶部时优先显示敌弹，避免血条遮住判定区附近的弹幕。
    const bool near_top = game.get_player().get_position().y < BATTLE_AREA.y + 135;
    if (!near_top) game.get_spells().draw();
    game.get_player().draw(textures.at(sheet.file));

    // 阶段演出：魔法阵转动后角色登场
    if (game.in_intro()) {
        const float t = game.get_intro_time();
        const float fade = std::min(1.0F, t / 0.35F); // 只在开头淡入，结束不留空档
        const Vector2 p = game.get_spawn_point();
        const float scale = 0.55F + 0.45F * std::min(1.0F, t / 1.2F);
        const float size = 228.0F * scale;
        DrawTexturePro(battle_frame, {64, 128, 256, 256}, {p.x, p.y, size, size},
                       {size / 2, size / 2}, game.get_stage_time() * 18, Fade(WHITE, fade));
        label(roman, TextFormat("Stage %d", game.get_stage()), 344, p.y + 150, 26, Fade(gold, fade));
        label(body, stage_names[game.get_stage() - 1], 344, p.y + 182, 42, Fade(ivory, fade), 2);
    }

    // 通关演出：魔法阵平移到场外
    if (game.in_clear()) {
        const float u = game.get_clear_time() / Game::clear_total;
        const Vector2 from = game.get_clear_from();
        const Vector2 p{from.x, from.y + 660 * u};
        DrawTexturePro(battle_frame, {64, 128, 256, 256}, {p.x, p.y, 228, 228},
                       {114, 114}, game.get_stage_time() * 18, Fade(WHITE, 1 - u));
        label(roman, "Stage 7", 344, p.y + 150, 26, Fade(gold, 1 - u));
        label(body, stage_names[6], 344, p.y + 182, 42, Fade(ivory, 1 - u), 2);
    }

    // 3. 边界、碰撞、血条
    if (near_top) game.get_spells().draw();
    if (game.get_stage() != 1) {
        // 添加了个敌人魔法阵特效
        for (const auto& enemy : game.get_enemies()) {
            if (enemy.intro > 0) continue; // 衔接期间由演出阵负责
            const Vector2 pos = enemy.get_position();
            DrawTexturePro(battle_frame, {64, 128, 256, 256}, {pos.x, pos.y, 228, 228},
                           {114, 114}, game.get_stage_time() * 18, WHITE);
        }
        int y = int(BATTLE_AREA.y);
        for (const auto& enemy : game.get_enemies()) {
            const auto& phase = enemy.phase();
            DrawRectangleGradientV(32, y, 624, 51, Fade(BLACK, 0.87F), Fade(BLACK, 0));
            const int left = int(enemy.config->phases.size()) - enemy.phase_index;
            label(roman, TextFormat("Enemy %d", left), 44, float(y + 2), 22, {255, 235, 148, 255}, 0, false);
            DrawRectangle(146, y + 11, 448, 6, {87, 40, 57, 255});
            DrawRectangleGradientV(146, y + 11, 448 * enemy.hp / phase.hp, 6, WHITE, {255, 182, 204, 255});
            const char* spell = TextFormat("%s  「%s」", enemy.config->name, phase.name);
            const int width = int(ceil(MeasureTextEx(body, spell, 18, 0).x));
            DrawRectangleGradientH(560 - width, y + 24, width + 34, 21, {8, 14, 40, 184}, {22, 42, 104, 220});
            label(body, spell, float(593 - width), float(y + 25), 18, {207, 225, 255, 255}, 0, false);
            label(body, TextFormat("%d", enemy.hp), 625, float(y), 32, {255, 182, 204, 255});
            y += 47;
        }
    }
    game.get_spells().draw_impacts();
    EndScissorMode();
    hud(game);

    // 4. 结算场面
    if (game.get_result() == Result::Playing) return;
    DrawRectangle(0, 0, 1024, 768, Fade(BLACK, 0.62F));
    const Rectangle panel{244, 218, 536, 332};
    DrawRectangleRec(panel, ink);
    border(panel, gold);
    label(roman, game.get_result() == Result::Lost ? "GAME OVER" : "STAGE CLEAR", 512, 253, 18, gold, 5);
    label(heading, game.get_result() == Result::Lost ? "挑战失败" : "全境平定", 512, 294, 51, ivory, 5);
    rule(512, 367, 190);
    label(body, TextFormat("击破  %02d      用时  %02d:%02d", game.get_defeated(),
          int(game.get_total_time()) / 60, int(game.get_total_time()) % 60), 512, 395, 22, ivory);
    label(body, "Enter / Z   返回标题", 512, 477, 20, gold);
}
