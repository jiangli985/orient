#ifndef MOTION_H
#define MOTION_H
#include <functional>
#include "raymath.h"
#include "spellManager.h"

// 弹道速度更新公式集合
/*
inline 的作用：
允许在头文件里定义函数，多个 cpp 包含也不会重复定义错误；顺带建议编译器内联，省函数调用开销。
不用的效果：
会链接错误，头文件被 main.cpp、enemy.cpp 等同时包含，各翻译单元都生成一份定义，链接器报重复定义。
*/

// 匀速：速度不变
inline Vector2 motion_constant(Spell& spell) {
    return spell.velocity;
}
#endif
