#include "raylib.h"
#include "player.h"
#include "enemy.h"
#include "spellManager.h"
#include "collision.h"
#include "layout.h"

int main() {
    InitWindow(1024, 768, "orient");
    Texture2D background = LoadTexture("asset/moonlit-shrine.png");
    SpellManager spell_manager;
    // AI 帮助完成：出生点以战斗区中轴为准
    Player player({BATTLE_AREA.x + BATTLE_AREA.width / 2.0F, BATTLE_AREA.y + BATTLE_AREA.height - 68.0F}, spell_manager);
    Enemy enemy({BATTLE_AREA.x + BATTLE_AREA.width / 2.0F, BATTLE_AREA.y + 158.0F}, spell_manager);

    while (!WindowShouldClose()) {
        player.update();
        enemy.update();
        enemy.aim(player);
        player.aim(enemy);
        spell_manager.update();
        update(player, enemy, spell_manager);
        if (IsKeyPressed(KEY_H)) player.hit(); // 调试：模拟被击中
        if (IsKeyPressed(KEY_F)) player.debug_invincible(); // 调试：无敌

        BeginDrawing();
            ClearBackground(RAYWHITE);
            // AI 帮助完成：战斗画面裁剪,限制游戏物品在战斗区
            BeginScissorMode(static_cast<int>(BATTLE_AREA.x), static_cast<int>(BATTLE_AREA.y),
                             static_cast<int>(BATTLE_AREA.width), static_cast<int>(BATTLE_AREA.height));
                const Rectangle bg_src{0.0F, 0.0F, static_cast<float>(background.width), static_cast<float>(background.height)};
                DrawTexturePro(background, bg_src, BATTLE_AREA, {0.0F, 0.0F}, 0.0F, WHITE);
                spell_manager.draw_player_spells();
                enemy.draw();
                spell_manager.draw();
                spell_manager.draw_impacts();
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
