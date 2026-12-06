#ifndef SPELLMANAGER_H
#define SPELLMANAGER_H

#include "raylib.h"
#include <functional>
#include <vector>

struct Spell {

    Rectangle frame_rec;
    Vector2 position;
    Vector2 velocity;
    std::function<Vector2(Spell&)> motion;
    float time;
    float angle;
    Texture2D texture{};

    void update();
    void draw() const;
};

struct SpellManager {

    Texture2D blue_texture; // 自机弹贴图
    Texture2D red_texture; // 敌弹贴图
    std::vector<Spell> spells; // 存储所有魔法弹的容器

    SpellManager();
    ~SpellManager();

    void update();
    void draw() const;

    void add_spell(Rectangle, const Vector2&, const Vector2&, std::function<Vector2(Spell&)>, float, const Texture2D&);
};

#endif
