// Raylib Lesson 5 — Collision
// Collect the coins (circle vs circle), slide along the wall
// (circle vs rectangle). WASD to move.
//
// Key ideas:
// - Circle vs circle: distance between centers <= r1 + r2
//   (compare squared values, skip the sqrt)
// - Rectangle vs rectangle (AABB): overlap on BOTH axes
// - Circle vs rectangle: clamp circle center to the rect to find
//   the closest point, then distance-to-that-point <= radius
// - Axis-separated movement: move X, undo if colliding; move Y,
//   undo if colliding -> natural wall sliding
// raylib ships these as CheckCollisionCircles / CheckCollisionRecs /
// CheckCollisionCircleRec; this program uses the helpers and the
// lesson derives what they compute.

#include "raylib.h"

int main()
{
    InitWindow(800, 450, "Raylib Lesson 5");
    SetTargetFPS(60);

    Vector2 player = { 100.0f, 225.0f };
    const float playerRadius = 20.0f;
    const float speed = 240.0f;

    Rectangle wall = { 350, 125, 100, 200 };   // x, y, width, height

    const int coinCount = 5;
    Vector2 coins[coinCount] = {
        { 200, 100 }, { 600, 100 }, { 650, 350 }, { 200, 350 }, { 400, 60 }
    };
    const float coinRadius = 12.0f;
    bool collected[coinCount] = { false, false, false, false, false };
    int score = 0;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        Vector2 move = { 0, 0 };
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    move.y -= speed * dt;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  move.y += speed * dt;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  move.x -= speed * dt;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += speed * dt;

        // Move one axis at a time; undo that axis if it hits the wall.
        // Blocked horizontally but free vertically = sliding along the wall.
        player.x += move.x;
        if (CheckCollisionCircleRec(player, playerRadius, wall)) player.x -= move.x;
        player.y += move.y;
        if (CheckCollisionCircleRec(player, playerRadius, wall)) player.y -= move.y;

        // Keep the player inside the window
        if (player.x < playerRadius) player.x = playerRadius;
        if (player.x > 800 - playerRadius) player.x = 800 - playerRadius;
        if (player.y < playerRadius) player.y = playerRadius;
        if (player.y > 450 - playerRadius) player.y = 450 - playerRadius;

        // Collect coins: circle vs circle
        for (int i = 0; i < coinCount; i++)
        {
            if (!collected[i] && CheckCollisionCircles(player, playerRadius, coins[i], coinRadius))
            {
                collected[i] = true;
                score++;
            }
        }

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawRectangleRec(wall, DARKGRAY);
            for (int i = 0; i < coinCount; i++)
                if (!collected[i]) DrawCircleV(coins[i], coinRadius, GOLD);
            DrawCircleV(player, playerRadius, MAROON);
            DrawText(TextFormat("Coins: %d / %d", score, coinCount), 10, 10, 20, DARKGRAY);
            if (score == coinCount)
                DrawText("All coins collected!", 300, 210, 30, DARKGREEN);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
