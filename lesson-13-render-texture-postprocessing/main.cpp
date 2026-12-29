// Raylib Lesson 13 - Render textures and post-processing
// Build on macOS:
// clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib)
//   -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
// Controls: WASD/arrows move, SPACE toggles the CRT post shader,
// 1/2/3 switch effect strength, mouse moves the glow.

#include "raylib.h"

#include <cmath>

namespace {
constexpr int kW = 800;
constexpr int kH = 450;

const char* kVertexShader = R"GLSL(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
out vec2 fragTexCoord;
out vec4 fragColor;
uniform mat4 mvp;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

// Post shader: runs once per screen pixel AFTER the whole scene is drawn
// into a render texture. Chromatic aberration + scanlines + vignette.
const char* kPostShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
uniform float strength;   // 0 = off, 1 = full CRT
void main() {
    vec2 uv = fragTexCoord;
    vec2 centered = uv - 0.5;
    float dist = length(centered);
    // Barrel distortion: bend the image like a curved CRT screen.
    vec2 bent = uv + centered * dist * dist * 0.22 * strength;
    if (bent.x < 0.0 || bent.x > 1.0 || bent.y < 0.0 || bent.y > 1.0) {
        finalColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    // Chromatic aberration: sample R/G/B at slightly offset positions.
    float shift = 0.004 * strength * (0.5 + dist);
    vec3 color;
    color.r = texture(texture0, bent + vec2(shift, 0.0)).r;
    color.g = texture(texture0, bent).g;
    color.b = texture(texture0, bent - vec2(shift, 0.0)).b;
    // Scanlines + vignette + a faint rolling brightness band.
    float scan = 0.92 + 0.08 * sin(bent.y * 450.0 * 3.14159);
    float vignette = 1.0 - 0.55 * dist * dist * strength;
    float band = 0.97 + 0.03 * sin(bent.y * 6.0 - time * 2.0);
    color *= mix(1.0, scan * band, strength) * vignette;
    finalColor = vec4(color, 1.0) * colDiffuse * fragColor;
}
)GLSL";
}  // namespace

int main() {
    InitWindow(kW, kH, "Lesson 13 - Render Texture Post-Processing");
    SetTargetFPS(60);

    // The render texture is an off-screen canvas (a framebuffer): we draw
    // the scene into it first, then draw IT to the window through a shader.
    RenderTexture2D target = LoadRenderTexture(kW, kH);
    Shader post = LoadShaderFromMemory(kVertexShader, kPostShader);
    const int locTime = GetShaderLocation(post, "time");
    const int locStrength = GetShaderLocation(post, "strength");

    Vector2 player{400, 225};
    float strength = 1.0f;
    bool effectOn = true;

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        const float t = static_cast<float>(GetTime());
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) player.x -= 260.0f * dt;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) player.x += 260.0f * dt;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) player.y -= 260.0f * dt;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) player.y += 260.0f * dt;
        if (IsKeyPressed(KEY_SPACE)) effectOn = !effectOn;
        if (IsKeyPressed(KEY_ONE)) strength = 0.35f;
        if (IsKeyPressed(KEY_TWO)) strength = 0.7f;
        if (IsKeyPressed(KEY_THREE)) strength = 1.0f;

        // PASS 1: draw the normal scene into the render texture.
        BeginTextureMode(target);
        ClearBackground(Color{10, 18, 38, 255});
        for (int i = 0; i < 9; ++i) {  // parallax star/grid backdrop
            const float x = std::fmod(i * 113.0f - t * (14.0f + i * 7.0f), 880.0f) - 40.0f;
            DrawCircleV({x, 52.0f + i * 46.0f}, 3.0f + (i % 3), Fade(WHITE, 0.65f));
            DrawLineEx({0, 50.0f + i * 48.0f}, {kW, 50.0f + i * 48.0f}, 1,
                       Fade(SKYBLUE, 0.16f));
        }
        DrawCircleV(GetMousePosition(), 52, Fade(Color{80, 190, 255, 255}, 0.20f));
        DrawCircleV(player, 30, GOLD);
        DrawCircleV(player, 19, ORANGE);
        DrawText("RENDER TEXTURE", 248, 34, 34, WHITE);
        DrawText("The whole scene is one texture now", 226, 76, 20, SKYBLUE);
        DrawText("WASD move - SPACE effect on/off - 1/2/3 strength", 166, 404, 20, WHITE);
        EndTextureMode();

        // PASS 2: draw that texture to the window through the post shader.
        // NOTE: render textures are stored upside down in OpenGL, so the
        // source rectangle height is NEGATIVE to flip it back upright.
        BeginDrawing();
        ClearBackground(BLACK);
        const float active = effectOn ? strength : 0.0f;
        SetShaderValue(post, locTime, &t, SHADER_UNIFORM_FLOAT);
        SetShaderValue(post, locStrength, &active, SHADER_UNIFORM_FLOAT);
        BeginShaderMode(post);
        DrawTexturePro(target.texture, {0, 0, kW, -kH}, {0, 0, kW, kH}, {0, 0}, 0, WHITE);
        EndShaderMode();
        EndDrawing();
    }

    UnloadShader(post);
    UnloadRenderTexture(target);
    CloseWindow();
    return 0;
}
