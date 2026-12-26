// Raylib Lesson 1 — Install, first window, first input
// Move the circle with WASD / arrow keys. Spacebar toggles its color.
//
// Key ideas:
// - Game loop: InitWindow -> while (!WindowShouldClose()) -> CloseWindow
// - Delta time: movement = speed (px/sec) * dt (sec/frame), frame-rate independent
// - IsKeyDown = held every frame (movement); IsKeyPressed = first frame only (toggle)

#include "raylib.h"

int main()
{
    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "Raylib Lesson 1");
    SetTargetFPS(60);

    Vector2 pos = { screenWidth / 2.0f, screenHeight / 2.0f };
    const float radius = 30.0f;
    const float speed = 240.0f;   // pixels per second
    bool blue = false;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();   // seconds since last frame

        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    pos.y -= speed * dt;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  pos.y += speed * dt;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  pos.x -= speed * dt;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) pos.x += speed * dt;

        if (IsKeyPressed(KEY_SPACE)) blue = !blue;

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawCircleV(pos, radius, blue ? DARKBLUE : MAROON);
            DrawText("Move with WASD or arrow keys - Space toggles color", 10, 10, 20, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
