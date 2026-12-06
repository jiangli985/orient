#ifndef LAYOUT_H
#define LAYOUT_H

#include "raylib.h"

// AI 帮助完成：战斗区与 HUD 的布局矩形，供绘制裁剪、出生点、限位、出界清理共用
inline constexpr Rectangle BATTLE_AREA{32.0F, 20.0F, 624.0F, 728.0F};
inline constexpr Rectangle HUD_AREA{688.0F, 20.0F, 304.0F, 728.0F};

#endif
