#ifndef UI_H
#define UI_H
#include "game.h"
#include <map>
#include <optional>
#include <string>
using std::map;
using std::string;

class UI {
public:
    UI();
    ~UI();
    void update();
    void draw() const;
    void select(int choice) const;
    void battle(const Game& game) const;

private:
    std::optional<Game> game;
    int choice = 0;
    Texture2D background, battle_frame;
    map<string, Texture2D> textures;
    Font body, heading, roman;
    void hud(const Game& game) const;
};
#endif
