// Raylib Lesson 7 — 2D camera
// A 2400x1350 world viewed through an 800x450 window.
//
// Key ideas:
// - World coordinates describe where things are in the game world.
//   Screen coordinates describe pixels in the window.
// - Camera2D maps world -> screen:
//       screen = offset + rotation * zoom * (world - target)
// - Draw the world between BeginMode2D(camera) and EndMode2D().
//   Draw HUD text after EndMode2D() so it stays fixed to the window.
// - GetScreenToWorld2D converts the mouse position back into world
//   coordinates for clicking, aiming, and placing objects.

#include "raylib.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kWorldWidth = 2400.0f;
constexpr float kWorldHeight = 1350.0f;

Vector2 Add(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
Vector2 Subtract(Vector2 a, Vector2 b) { return {a.x - b.x, a.y - b.y}; }
}  // namespace

int main()
{
    InitWindow(800, 450, "Raylib Lesson 7");
    SetTargetFPS(60);

    Vector2 player = {1200.0f, 675.0f};
    Vector2 beacon = {1500.0f, 500.0f};

    Camera2D camera{};
    camera.offset = {400.0f, 225.0f};  // target appears at window center
    camera.target = player;            // world point placed at offset
    camera.rotation = 0.0f;            // degrees
    camera.zoom = 1.0f;                // 1 = one world unit per pixel

    bool followPlayer = true;

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();
        const Vector2 mouseScreen = GetMousePosition();
        const Vector2 mouseWorldBeforeInput = GetScreenToWorld2D(mouseScreen, camera);

        // Move the player in world coordinates. The camera does not
        // change the player's position; it only changes the view.
        Vector2 move = {0.0f, 0.0f};
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move.y -= 300.0f * dt;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move.y += 300.0f * dt;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move.x -= 300.0f * dt;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 300.0f * dt;
        player = Add(player, move);
        player.x = std::clamp(player.x, 24.0f, kWorldWidth - 24.0f);
        player.y = std::clamp(player.y, 24.0f, kWorldHeight - 24.0f);

        if (IsKeyPressed(KEY_F)) followPlayer = !followPlayer;
        if (IsKeyPressed(KEY_R))
        {
            camera.offset = {400.0f, 225.0f};
            camera.target = player;
            camera.rotation = 0.0f;
            camera.zoom = 1.0f;
            followPlayer = true;
        }

        if (IsKeyDown(KEY_Q)) camera.rotation -= 45.0f * dt;
        if (IsKeyDown(KEY_E)) camera.rotation += 45.0f * dt;

        // Mouse wheel zoom. Multiplicative zoom feels even: each notch
        // scales by the same percentage instead of adding a fixed amount.
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f)
        {
            const float newZoom = std::clamp(
                camera.zoom * std::pow(1.15f, wheel), 0.35f, 3.0f);

            if (followPlayer)
            {
                // Zoom around the centered player.
                camera.offset = {400.0f, 225.0f};
                camera.zoom = newZoom;
            }
            else
            {
                // Zoom to cursor: remember the world point under the
                // mouse, change zoom, then shift offset by however far
                // that same world point moved on screen.
                const Vector2 anchoredWorld = mouseWorldBeforeInput;
                camera.zoom = newZoom;
                const Vector2 anchoredScreen = GetWorldToScreen2D(anchoredWorld, camera);
                camera.offset = Add(camera.offset, Subtract(mouseScreen, anchoredScreen));
            }
        }

        // In free-camera mode, right-drag pans. Moving offset by the
        // mouse delta makes the world appear glued to the cursor.
        if (!followPlayer && IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
        {
            camera.offset = Add(camera.offset, GetMouseDelta());
        }

        // Left-click places a beacon. This is the inverse transform:
        // mouse pixels -> world coordinates.
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            beacon = GetScreenToWorld2D(mouseScreen, camera);
            beacon.x = std::clamp(beacon.x, 0.0f, kWorldWidth);
            beacon.y = std::clamp(beacon.y, 0.0f, kWorldHeight);
        }

        if (followPlayer)
        {
            camera.offset = {400.0f, 225.0f};

            // Frame-rate-independent smoothing. At 60 FPS and k=5,
            // alpha = 1 - exp(-5/60) ~= 0.08, so the camera closes
            // about 8% of the remaining gap each frame.
            const float alpha = 1.0f - std::exp(-5.0f * dt);
            camera.target.x += (player.x - camera.target.x) * alpha;
            camera.target.y += (player.y - camera.target.y) * alpha;
        }

        const Vector2 mouseWorld = GetScreenToWorld2D(mouseScreen, camera);
        const float beaconDistance = std::sqrt(
            (beacon.x - player.x) * (beacon.x - player.x) +
            (beacon.y - player.y) * (beacon.y - player.y));

        BeginDrawing();
            ClearBackground(RAYWHITE);

            BeginMode2D(camera);
                // Everything in here uses world coordinates.
                DrawRectangle(0, 0, static_cast<int>(kWorldWidth),
                              static_cast<int>(kWorldHeight), Color{226, 242, 220, 255});
                DrawRectangleLinesEx({0.0f, 0.0f, kWorldWidth, kWorldHeight},
                                     6.0f, DARKGREEN);

                for (int x = 0; x <= static_cast<int>(kWorldWidth); x += 100)
                    DrawLine(x, 0, x, static_cast<int>(kWorldHeight), Fade(DARKGREEN, 0.18f));
                for (int y = 0; y <= static_cast<int>(kWorldHeight); y += 100)
                    DrawLine(0, y, static_cast<int>(kWorldWidth), y, Fade(DARKGREEN, 0.18f));

                // Deterministic landmarks spread through the world.
                for (int i = 0; i < 36; ++i)
                {
                    const float x = 120.0f + static_cast<float>((i * 397) % 2160);
                    const float y = 110.0f + static_cast<float>((i * 271) % 1130);
                    if (i % 3 == 0)
                    {
                        DrawRectangle(static_cast<int>(x), static_cast<int>(y), 70, 52, BEIGE);
                        DrawTriangle({x - 6.0f, y}, {x + 76.0f, y}, {x + 35.0f, y - 38.0f}, BROWN);
                    }
                    else
                    {
                        DrawRectangle(static_cast<int>(x - 5.0f), static_cast<int>(y), 10, 34, BROWN);
                        DrawCircleV({x, y - 18.0f}, 28.0f, DARKGREEN);
                    }
                }

                DrawLineV(player, beacon, Fade(PURPLE, 0.55f));
                DrawCircleV(beacon, 16.0f, PURPLE);
                DrawCircleLinesV(beacon, 26.0f, PURPLE);
                DrawCircleV(player, 24.0f, MAROON);
                DrawCircleLinesV(mouseWorld, 12.0f, ORANGE);
                DrawText("WORLD ORIGIN (0,0)", 16, 16, 28, DARKGREEN);
                DrawText("FAR CORNER (2400,1350)", 1960, 1290, 28, DARKGREEN);
            EndMode2D();

            // HUD: screen coordinates, unaffected by the camera.
            DrawRectangle(0, 0, 800, 112, Fade(BLACK, 0.72f));
            DrawText("WASD move  wheel zoom  Q/E rotate  F follow/free  R reset",
                     10, 10, 20, WHITE);
            DrawText("Left-click beacon; in free mode right-drag pans and wheel zooms to cursor",
                     10, 38, 20, WHITE);
            DrawText(TextFormat("Mode: %s   Zoom: %.2f   Rotation: %.0f deg",
                                followPlayer ? "FOLLOW" : "FREE",
                                camera.zoom, camera.rotation),
                     10, 66, 20, YELLOW);
            DrawText(TextFormat("Player world (%.0f, %.0f)  Mouse world (%.0f, %.0f)  Beacon distance %.0f",
                                player.x, player.y, mouseWorld.x, mouseWorld.y, beaconDistance),
                     10, 90, 18, WHITE);
            DrawLine(392, 225, 408, 225, Fade(RED, 0.7f));
            DrawLine(400, 217, 400, 233, Fade(RED, 0.7f));
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
