// Raylib Lesson 8 — 3D basics
// A small 3D scene with a manually controlled orbit camera.
//
// Key ideas:
// - raylib 3D coordinates: X right, Y up, Z toward the viewer.
//   A camera at +Z looking at the origin looks along -Z.
// - Camera3D has position, target, up, fovy, and projection.
// - Draw 3D objects between BeginMode3D(camera) and EndMode3D().
//   Draw HUD text after EndMode3D() in normal screen coordinates.
// - The depth buffer decides which surfaces are in front per pixel,
//   so 3D objects do not need painter's-algorithm sorting.
// - Perspective makes distant objects smaller. Orthographic keeps
//   parallel lines parallel and object size independent of distance.

#include "raylib.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
}

int main()
{
    InitWindow(800, 450, "Raylib Lesson 8");
    SetTargetFPS(60);

    // The player is a cube on the ground. The camera target follows it.
    Vector3 player = {0.0f, 1.0f, 0.0f};

    // Orbit-camera controls. Position is derived from these each frame:
    // offset = radius * (sin(yaw)*cos(pitch), sin(pitch),
    //                    cos(yaw)*cos(pitch))
    float yawDegrees = 0.0f;
    float pitchDegrees = 30.0f;
    float radius = 14.0f;
    bool perspective = true;
    float time = 0.0f;

    Camera3D camera{};
    camera.up = {0.0f, 1.0f, 0.0f};  // world Y is up
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();
        time += dt;

        // Drag with the left mouse button to orbit around the player.
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            const Vector2 delta = GetMouseDelta();
            yawDegrees -= delta.x * 0.25f;
            pitchDegrees = std::clamp(pitchDegrees + delta.y * 0.25f, 5.0f, 80.0f);
        }

        // Wheel dollies the camera closer/farther. In orthographic
        // mode, distance does not change apparent size, so wheel
        // changes fovy (visible height) instead.
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f)
        {
            if (perspective)
                radius = std::clamp(radius * std::pow(0.9f, wheel), 5.0f, 30.0f);
            else
                camera.fovy = std::clamp(camera.fovy * std::pow(0.9f, wheel), 5.0f, 40.0f);
        }

        if (IsKeyPressed(KEY_P))
        {
            perspective = !perspective;
            camera.projection = perspective ? CAMERA_PERSPECTIVE : CAMERA_ORTHOGRAPHIC;
            // fovy means vertical field of view in perspective, but
            // visible height in world units in orthographic mode.
            camera.fovy = perspective ? 60.0f : 14.0f;
        }
        if (IsKeyPressed(KEY_R))
        {
            player = {0.0f, 1.0f, 0.0f};
            yawDegrees = 0.0f;
            pitchDegrees = 30.0f;
            radius = 14.0f;
        }

        // Move on the ground plane relative to camera yaw, so W always
        // moves away from the camera and D moves to camera-right.
        const float yaw = yawDegrees * kDegToRad;
        const Vector3 forward = {-std::sin(yaw), 0.0f, -std::cos(yaw)};
        const Vector3 right = {std::cos(yaw), 0.0f, -std::sin(yaw)};
        Vector3 move = {0.0f, 0.0f, 0.0f};
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move = {move.x + forward.x, 0.0f, move.z + forward.z};
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move = {move.x - forward.x, 0.0f, move.z - forward.z};
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move = {move.x + right.x, 0.0f, move.z + right.z};
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move = {move.x - right.x, 0.0f, move.z - right.z};
        const float moveLength = std::sqrt(move.x * move.x + move.z * move.z);
        if (moveLength > 0.0f)
        {
            player.x += move.x / moveLength * 6.0f * dt;
            player.z += move.z / moveLength * 6.0f * dt;
            player.x = std::clamp(player.x, -14.0f, 14.0f);
            player.z = std::clamp(player.z, -14.0f, 14.0f);
        }

        const float pitch = pitchDegrees * kDegToRad;
        camera.target = player;
        camera.position = {
            player.x + radius * std::sin(yaw) * std::cos(pitch),
            player.y + radius * std::sin(pitch),
            player.z + radius * std::cos(yaw) * std::cos(pitch)
        };

        const float sphereY = 1.2f + std::fabs(std::sin(time * 2.2f)) * 2.2f;

        BeginDrawing();
            ClearBackground(Color{135, 206, 235, 255});

            BeginMode3D(camera);
                DrawPlane({0.0f, 0.0f, 0.0f}, {32.0f, 32.0f}, Color{104, 168, 92, 255});
                DrawGrid(32, 1.0f);

                // Axes: X red, Y green, Z blue.
                DrawLine3D({0.0f, 0.05f, 0.0f}, {6.0f, 0.05f, 0.0f}, RED);
                DrawLine3D({0.0f, 0.0f, 0.0f}, {0.0f, 6.0f, 0.0f}, GREEN);
                DrawLine3D({0.0f, 0.05f, 0.0f}, {0.0f, 0.05f, 6.0f}, BLUE);

                // A few buildings/blocks. DrawCube position is the
                // cube center, so a height-4 cube centered at y=2
                // sits exactly on the ground plane y=0.
                DrawCube({-6.0f, 2.0f, -5.0f}, 3.0f, 4.0f, 3.0f, BEIGE);
                DrawCubeWires({-6.0f, 2.0f, -5.0f}, 3.0f, 4.0f, 3.0f, BROWN);
                DrawCube({5.0f, 3.0f, -7.0f}, 3.0f, 6.0f, 3.0f, LIGHTGRAY);
                DrawCubeWires({5.0f, 3.0f, -7.0f}, 3.0f, 6.0f, 3.0f, DARKGRAY);
                DrawCube({-4.0f, 1.0f, 5.0f}, 4.0f, 2.0f, 2.0f, ORANGE);
                DrawCubeWires({-4.0f, 1.0f, 5.0f}, 4.0f, 2.0f, 2.0f, MAROON);

                DrawSphere({4.0f, sphereY, 3.0f}, 1.2f, PURPLE);
                DrawSphereWires({4.0f, sphereY, 3.0f}, 1.2f, 12, 18, DARKPURPLE);
                DrawCylinder({-8.0f, 0.0f, 2.0f}, 0.0f, 1.5f, 3.5f, 24, GOLD);  // cone
                DrawCylinder({8.0f, 0.0f, 1.0f}, 1.0f, 1.0f, 3.0f, 24, SKYBLUE);

                // Player cube last is fine, but not required for
                // correctness: the depth buffer resolves overlap.
                DrawCubeV(player, {2.0f, 2.0f, 2.0f}, MAROON);
                DrawCubeWires(player, 2.0f, 2.0f, 2.0f, BLACK);
            EndMode3D();

            DrawRectangle(0, 0, 800, 104, Fade(BLACK, 0.72f));
            DrawText("Drag orbit  wheel zoom/dolly  WASD move  P projection  R reset",
                     10, 10, 20, WHITE);
            DrawText(TextFormat("Projection: %s   fovy: %.0f   radius: %.1f   yaw: %.0f   pitch: %.0f",
                                perspective ? "PERSPECTIVE" : "ORTHOGRAPHIC",
                                camera.fovy, radius, yawDegrees, pitchDegrees),
                     10, 38, 20, YELLOW);
            DrawText(TextFormat("Player (%.1f, %.1f, %.1f)   Camera (%.1f, %.1f, %.1f)",
                                player.x, player.y, player.z,
                                camera.position.x, camera.position.y, camera.position.z),
                     10, 66, 20, WHITE);
            DrawText("Axes: X red, Y green (up), Z blue", 10, 88, 16, WHITE);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
