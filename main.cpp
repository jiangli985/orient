#include "raylib.h"
#include "player.h"
#include "enemy.h"
#include "spellManager.h"
#include "collision.h"
#include "layout.h"
#include <format>

// AI 帮助完成：HUD 改为画在右侧 HUD_AREA 内，操作说明和 FPS 放在底部
void draw_hud(const Player& p) {
    DrawRectangleRec(HUD_AREA, Fade(BLACK, 0.5F));
    DrawRectangleLinesEx(HUD_AREA, 2.0F, WHITE);

    const float x = HUD_AREA.x + 16.0F;
    float y = HUD_AREA.y + 16.0F;
    DrawText(std::format("HP: {}", p.get_hp()).c_str(), x, y, 20, WHITE); y += 30.0F;
    DrawText(std::format("State: {}", p.get_state_name()).c_str(), x, y, 20, WHITE); y += 30.0F;
    if (p.get_invincible_timer() > 0.0F) {
        DrawText(std::format("Invincible: {:.1f}", p.get_invincible_timer()).c_str(), x, y, 20, YELLOW);
        y += 30.0F;
    }
    DrawText(std::format("Inv Cards: {}", p.get_invincible_cards()).c_str(), x, y, 18, WHITE); y += 26.0F;
    DrawText(std::format("Revive Cards: {}", p.get_revive_cards()).c_str(), x, y, 18, WHITE);

    const float bottom = HUD_AREA.y + HUD_AREA.height;
    DrawText("WASD/Arrows: Move", x, bottom - 116.0F, 16, DARKGRAY);
    DrawText("Shift: Slow", x, bottom - 94.0F, 16, DARKGRAY);
    DrawText("Space: Shoot", x, bottom - 72.0F, 16, DARKGRAY);
    DrawText("X: Invincible  H: Hit", x, bottom - 50.0F, 16, DARKGRAY);
    DrawText(std::format("FPS: {}", GetFPS()).c_str(), x, bottom - 26.0F, 18, BLACK);
}

int main() {
    InitWindow(1024, 768, "orient");
    Texture2D background = LoadTexture("asset/moonlit-shrine.png");
    SpellManager spell_manager;
    // AI 帮助完成：出生点以战斗区中轴为准
    Player player({BATTLE_AREA.x + BATTLE_AREA.width / 2.0F, BATTLE_AREA.y + BATTLE_AREA.height - 68.0F}, spell_manager);
    Enemy enemy({BATTLE_AREA.x + (BATTLE_AREA.width - 64.0F) / 2.0F, BATTLE_AREA.y + 60.0F}, spell_manager);

    while (!WindowShouldClose()) {
        player.update();
        enemy.update();
        spell_manager.update();
        update(player, enemy, spell_manager);
        if (IsKeyPressed(KEY_H)) player.hit(); // 调试：模拟被击中

        BeginDrawing();
            ClearBackground(RAYWHITE);
            // AI 帮助完成：战斗画面裁剪,限制游戏物品在战斗区
            BeginScissorMode(static_cast<int>(BATTLE_AREA.x), static_cast<int>(BATTLE_AREA.y),
                             static_cast<int>(BATTLE_AREA.width), static_cast<int>(BATTLE_AREA.height));
                const Rectangle bg_src{0.0F, 0.0F, static_cast<float>(background.width), static_cast<float>(background.height)};
                DrawTexturePro(background, bg_src, BATTLE_AREA, {0.0F, 0.0F}, 0.0F, WHITE);
                spell_manager.draw();
                enemy.draw();
                player.draw();
            EndScissorMode();
            DrawRectangleLinesEx(BATTLE_AREA, 2.0F, DARKGRAY);
            draw_hud(player);
        EndDrawing();
    }
    UnloadTexture(background);
    CloseWindow();
    return 0;
}
