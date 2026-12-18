#include "ui.h"
#include "audio.h"

int main() {
    InitWindow(1024, 768, "orient");
    ChangeDirectory(GetApplicationDirectory());
    audio::init();
    SetTargetFPS(120);
    {
        UI ui;
        while (!WindowShouldClose()) {
            ui.update();
            BeginDrawing();
            ClearBackground(Color{18, 10, 20, 255});
            ui.draw();
            EndDrawing();
        }
    }
    audio::close();
    CloseWindow();
}
