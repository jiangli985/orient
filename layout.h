#ifndef LAYOUT_H
#define LAYOUT_H

#include "raylib.h"
#include "player.h"
#include <format>

// AI 帮助完成：战斗区与 HUD 的布局矩形，供绘制裁剪、出生点、限位、出界清理共用
inline constexpr Rectangle BATTLE_AREA{32.0F, 20.0F, 624.0F, 728.0F};
inline constexpr Rectangle HUD_AREA{688.0F, 20.0F, 304.0F, 728.0F};

// AI 帮助完成：HUD 改为画在右侧 HUD_AREA 内，操作说明和 FPS 放在底部
inline void draw_hud(const Player& p) {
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
    DrawText("Auto-fire", x, bottom - 72.0F, 16, DARKGRAY);
    DrawText("X: Invincible  H: Hit", x, bottom - 50.0F, 16, DARKGRAY);
    DrawText(std::format("FPS: {}", GetFPS()).c_str(), x, bottom - 26.0F, 18, BLACK);
}

#endif
