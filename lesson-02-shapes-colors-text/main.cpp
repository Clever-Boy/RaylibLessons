// Raylib Lesson 2 — Shapes, colors, and text
// A little scene, a spinning hexagon, a ring that follows the mouse,
// and a spacebar score counter (one per press).
//
// Key ideas:
// - Rectangles anchor at top-left; circles/polygons at center
// - Draw order is depth: later draws paint over earlier ones (painter's algorithm)
// - Color = R, G, B, A (0-255); Fade() makes a translucent copy
// - MeasureText + (screenWidth - w) / 2 centers text; TextFormat prints values

#include "raylib.h"

int main()
{
    InitWindow(800, 450, "Raylib Lesson 2");
    SetTargetFPS(60);

    int score = 0;

    while (!WindowShouldClose())
    {
        Vector2 mouse = GetMousePosition();
        float rotation = GetTime() * 45.0f;   // 45 degrees per second

        if (IsKeyPressed(KEY_SPACE)) score++;

        BeginDrawing();
            ClearBackground(SKYBLUE);

            DrawCircle(680, 80, 45, GOLD);                            // sun
            DrawRectangle(0, 350, 800, 100, DARKGREEN);               // ground
            DrawRectangle(200, 260, 200, 90, BEIGE);                  // house walls
            DrawTriangle({180, 260}, {300, 170}, {420, 260}, MAROON); // roof
            DrawRectangle(275, 300, 50, 50, BROWN);                   // door
            DrawPoly({600, 280}, 6, 45, rotation, PURPLE);            // spinning hexagon
            DrawCircleLines((int)mouse.x, (int)mouse.y, 18, RED);     // mouse ring

            const char* title = "Raylib Lesson 2";
            DrawText(title, (800 - MeasureText(title, 40)) / 2, 20, 40, BLACK);
            DrawText(TextFormat("Score: %d", score), 10, 10, 20, BLACK);
            DrawFPS(730, 10);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
