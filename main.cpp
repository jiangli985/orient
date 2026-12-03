#include "raylib.h"
#include "player.h"
#include "enemy.h"
#include "spellManager.h"
#include <format>

void draw_hud(const Player& p) {
    DrawRectangle(10, 10, 240, 120, Fade(BLACK, 0.5F));
    DrawRectangleLines(10, 10, 240, 120, WHITE);

    DrawText(std::format("HP: {}", p.get_hp()).c_str(), 20, 18, 20, WHITE);
    DrawText(std::format("State: {}", p.get_state_name()).c_str(), 20, 42, 20, WHITE);
    if (p.get_invincible_timer() > 0.0F) {
        DrawText(std::format("Invincible: {:.1f}", p.get_invincible_timer()).c_str(), 20, 66, 20, YELLOW);
    }
    DrawText(std::format("Inv Cards: {}", p.get_invincible_cards()).c_str(), 20, 92, 18, WHITE);
    DrawText(std::format("Revive Cards: {}", p.get_revive_cards()).c_str(), 130, 92, 18, WHITE);
}

int main() {
    InitWindow(1024, 768, "orient");
    Player player({512.0F, 700.0F});

    while (!WindowShouldClose()) {
        player.update();
        if (IsKeyPressed(KEY_H)) player.hit(); // 调试：模拟被击中

        BeginDrawing();
            ClearBackground(RAYWHITE);
            player.draw();
            draw_hud(player);
            DrawText("WASD/Arrows: Move  Shift: Slow  Space: Shoot  X: Invincible Card  H: Hit", 10, 700, 18, DARKGRAY);
            DrawText(std::format("FPS: {}", GetFPS()).c_str(), 5, 730, 20, BLACK);// 绘制FPS信息
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
