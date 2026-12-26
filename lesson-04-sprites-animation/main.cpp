// Raylib Lesson 4 — Sprites and animation
// A squash-and-stretch slime, animated from a 4-frame sprite sheet
// generated in code. Move with WASD; it flips to face left/right.
//
// Key ideas:
// - Sprite sheet (atlas): many frames in ONE texture, side by side
// - Source rectangle slices out the current frame: x = frame * frameWidth
// - Frame timer: accumulate dt, advance frame every frameTime seconds
// - Negative source width flips the sprite horizontally

#include "raylib.h"

// raylib has no ImageDrawEllipse, so paint one pixel by pixel.
// A pixel (x,y) is inside the ellipse when:
//   ((x-cx)/radiusH)^2 + ((y-cy)/radiusV)^2 <= 1
static void DrawEllipseOnImage(Image* img, int cx, int cy, int radiusH, int radiusV, Color color)
{
    for (int y = cy - radiusV; y <= cy + radiusV; y++)
    {
        for (int x = cx - radiusH; x <= cx + radiusH; x++)
        {
            float dx = (float)(x - cx) / radiusH;
            float dy = (float)(y - cy) / radiusV;
            if (dx * dx + dy * dy <= 1.0f)
                ImageDrawPixel(img, x, y, color);
        }
    }
}

int main()
{
    InitWindow(800, 450, "Raylib Lesson 4");
    SetTargetFPS(60);

    const int frameCount = 4;
    const int frameW = 64, frameH = 64;

    // --- Generate a sprite sheet: 4 frames in a 256x64 image ---
    // Each frame is a slime squashed by a different amount.
    const int radiusH[4] = { 26, 30, 26, 20 };   // wide, wider, wide, narrow
    const int radiusV[4] = { 26, 20, 26, 30 };   // tall, squashed, tall, stretched
    Image sheetImg = GenImageColor(frameW * frameCount, frameH, BLANK);
    for (int i = 0; i < frameCount; i++)
    {
        int cx = i * frameW + frameW / 2;
        int cy = frameH / 2;
        DrawEllipseOnImage(&sheetImg, cx, cy, radiusH[i], radiusV[i], LIME);
        ImageDrawCircle(&sheetImg, cx - 8, cy - 4, 4, BLACK);   // left eye
        ImageDrawCircle(&sheetImg, cx + 8, cy - 4, 4, BLACK);   // right eye
    }
    Texture2D sheet = LoadTextureFromImage(sheetImg);
    UnloadImage(sheetImg);
    SetTextureFilter(sheet, TEXTURE_FILTER_POINT);   // crisp pixels

    Vector2 pos = { 400.0f, 225.0f };
    const float speed = 240.0f;
    int facing = 1;                 // 1 = right, -1 = left
    int frame = 0;
    float frameTimer = 0.0f;
    const float frameTime = 0.15f;  // seconds per frame (~6.7 fps animation)

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    pos.y -= speed * dt;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  pos.y += speed * dt;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  { pos.x -= speed * dt; facing = -1; }
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) { pos.x += speed * dt; facing = 1; }

        // Advance animation frame on its own clock, not the render FPS
        frameTimer += dt;
        if (frameTimer >= frameTime)
        {
            frameTimer -= frameTime;
            frame = (frame + 1) % frameCount;   // 0,1,2,3,0,1,2,3...
        }

        // Slice the current frame out of the sheet.
        // Negative width = flip horizontally.
        Rectangle source = { (float)(frame * frameW), 0, (float)(facing * frameW), (float)frameH };
        Rectangle dest = { pos.x, pos.y, frameW * 2.0f, frameH * 2.0f };  // draw at 2x
        Vector2 origin = { dest.width / 2, dest.height / 2 };

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawTexturePro(sheet, source, dest, origin, 0.0f, WHITE);
            DrawText(TextFormat("Frame %d / %d", frame + 1, frameCount), 10, 10, 20, DARKGRAY);
            DrawText("Move with WASD - watch it flip when you change direction", 10, 40, 20, DARKGRAY);
        EndDrawing();
    }

    UnloadTexture(sheet);
    CloseWindow();
    return 0;
}
