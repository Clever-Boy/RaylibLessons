// Raylib Lesson 3 — Textures
// A coin texture you move with WASD; it spins around its center.
// The texture is generated in code so the program runs anywhere;
// the lesson shows how to load a PNG file instead.
//
// Key ideas:
// - Image = pixels in CPU RAM; Texture2D = pixels uploaded to GPU VRAM
// - Load once before the loop, draw every frame, Unload at the end
// - DrawTexturePro: source rect (which part) + dest rect (where/how big)
//   + origin (the pivot point rotation/scale happen around)
// - Tint multiplies the texture colors; WHITE = unchanged

#include "raylib.h"
#include <cmath>

int main()
{
    InitWindow(800, 450, "Raylib Lesson 3");
    SetTargetFPS(60);

    // --- Make an Image in CPU RAM, then upload it to the GPU ---
    Image coinImg = GenImageColor(64, 64, BLANK);          // transparent 64x64
    ImageDrawCircle(&coinImg, 32, 32, 30, GOLD);           // outer coin
    ImageDrawCircle(&coinImg, 32, 32, 22, ORANGE);         // inner ring
    ImageDrawCircle(&coinImg, 32, 32, 10, GOLD);           // center
    Texture2D coin = LoadTextureFromImage(coinImg);        // upload to VRAM
    UnloadImage(coinImg);                                  // CPU copy no longer needed
    SetTextureFilter(coin, TEXTURE_FILTER_BILINEAR);       // smooth when scaled

    // To load a real file instead:
    // Texture2D coin = LoadTexture("assets/coin.png");
    // if (coin.id == 0) { /* file not found - check the path! */ }

    Vector2 pos = { 400.0f, 225.0f };
    const float speed = 240.0f;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    pos.y -= speed * dt;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  pos.y += speed * dt;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  pos.x -= speed * dt;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) pos.x += speed * dt;

        float rotation = GetTime() * 90.0f;                 // degrees
        float scale = 1.5f + 0.5f * sinf(GetTime() * 3.0f); // gentle pulse 1.0..2.0

        Rectangle source = { 0, 0, (float)coin.width, (float)coin.height };
        Rectangle dest = { pos.x, pos.y, coin.width * scale, coin.height * scale };
        Vector2 origin = { dest.width / 2, dest.height / 2 };  // pivot = center

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawTexturePro(coin, source, dest, origin, rotation, WHITE);
            DrawText("Move with WASD - the coin spins around its center", 10, 10, 20, DARKGRAY);
        EndDrawing();
    }

    UnloadTexture(coin);   // free GPU memory
    CloseWindow();
    return 0;
}
