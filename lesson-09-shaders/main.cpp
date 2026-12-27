// Raylib Lesson 9 — Shaders
// Two small GLSL 330 programs:
//   1: diffuse + specular lighting on a 3D scene
//   2: animated plasma in a fragment shader
//
// Key ideas:
// - The vertex shader runs per vertex and must write gl_Position.
// - The fragment shader runs per covered pixel/fragment and writes
//   the final color.
// - Attributes are per-vertex inputs. Varyings (out -> in) are
//   interpolated across a triangle. Uniforms are constant for a draw.
// - raylib supplies vertexPosition, vertexTexCoord, vertexNormal,
//   vertexColor, mvp, matModel, matNormal, texture0, and colDiffuse
//   when the shader declares those standard names.

#include "raylib.h"

#include <algorithm>
#include <cmath>

namespace
{
const char* kLightingVertexShader = R"GLSL(
#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;

out vec3 fragPosition;
out vec2 fragTexCoord;
out vec4 fragColor;
out vec3 fragNormal;

void main()
{
    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kLightingFragmentShader = R"GLSL(
#version 330

in vec3 fragPosition;
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragNormal;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 lightPosition;
uniform vec3 lightColor;
uniform vec3 viewPosition;
uniform float ambientStrength;

out vec4 finalColor;

void main()
{
    vec4 base = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 normal = normalize(fragNormal);
    vec3 toLight = lightPosition - fragPosition;
    float distanceToLight = length(toLight);
    vec3 lightDirection = toLight / distanceToLight;
    vec3 viewDirection = normalize(viewPosition - fragPosition);

    // Lambert diffuse: brightest when the normal points at the light.
    float diffuseAmount = max(dot(normal, lightDirection), 0.0);

    // Blinn-Phong specular highlight.
    vec3 halfway = normalize(lightDirection + viewDirection);
    float specularAmount = pow(max(dot(normal, halfway), 0.0), 64.0) * 0.35;

    float attenuation = 1.0 / (1.0 + 0.08 * distanceToLight +
                               0.015 * distanceToLight * distanceToLight);
    vec3 lighting = vec3(ambientStrength) +
                    lightColor * diffuseAmount * attenuation;
    vec3 color = base.rgb * lighting +
                 lightColor * specularAmount * attenuation;
    finalColor = vec4(color, base.a);
}
)GLSL";

const char* kPlasmaVertexShader = R"GLSL(
#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;

uniform mat4 mvp;

out vec2 fragTexCoord;
out vec4 fragColor;

void main()
{
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kPlasmaFragmentShader = R"GLSL(
#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
uniform vec2 resolution;
uniform vec2 mouse;  // normalized: (0,0) top-left, (1,1) bottom-right

out vec4 finalColor;

void main()
{
    vec2 uv = fragTexCoord;
    float aspect = resolution.x / resolution.y;
    vec2 p = (uv - 0.5) * vec2(aspect, 1.0);
    vec2 m = (mouse - 0.5) * vec2(aspect, 1.0);

    float wave = sin(p.x * 8.0 + time * 1.7);
    wave += sin(p.y * 10.0 - time * 1.3);
    wave += sin((p.x + p.y) * 6.0 + time);
    wave += sin(length(p - m) * 14.0 - time * 3.0);
    wave *= 0.25;  // roughly -1..1

    vec3 color = 0.5 + 0.5 * cos(6.2831853 * (wave + vec3(0.0, 0.33, 0.67)));
    float glow = 0.18 / (0.08 + length(p - m));
    color += glow * vec3(0.25, 0.18, 0.05);

    vec4 texel = texture(texture0, uv);
    finalColor = vec4(color, 1.0) * texel * colDiffuse * fragColor;
}
)GLSL";
}  // namespace

int main()
{
    InitWindow(800, 450, "Raylib Lesson 9");
    SetTargetFPS(60);

    Shader lightingShader = LoadShaderFromMemory(kLightingVertexShader,
                                                 kLightingFragmentShader);
    Shader plasmaShader = LoadShaderFromMemory(kPlasmaVertexShader,
                                               kPlasmaFragmentShader);

    const int lightPositionLoc = GetShaderLocation(lightingShader, "lightPosition");
    const int lightColorLoc = GetShaderLocation(lightingShader, "lightColor");
    const int viewPositionLoc = GetShaderLocation(lightingShader, "viewPosition");
    const int ambientLoc = GetShaderLocation(lightingShader, "ambientStrength");

    const int timeLoc = GetShaderLocation(plasmaShader, "time");
    const int resolutionLoc = GetShaderLocation(plasmaShader, "resolution");
    const int mouseLoc = GetShaderLocation(plasmaShader, "mouse");

    // A 1x1 white texture gives the plasma shader a full-screen quad
    // to run on through DrawTexturePro.
    Image whiteImage = GenImageColor(1, 1, WHITE);
    Texture2D whiteTexture = LoadTextureFromImage(whiteImage);
    UnloadImage(whiteImage);

    Camera3D camera{};
    camera.target = {0.0f, 1.0f, 0.0f};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 55.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    int mode = 1;
    bool useLightingShader = true;
    float yawDegrees = 25.0f;
    float pitchDegrees = 28.0f;
    float time = 0.0f;

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();
        time += dt;

        if (IsKeyPressed(KEY_ONE)) mode = 1;
        if (IsKeyPressed(KEY_TWO)) mode = 2;
        if (IsKeyPressed(KEY_TAB)) mode = (mode == 1) ? 2 : 1;
        if (IsKeyPressed(KEY_L)) useLightingShader = !useLightingShader;

        if (mode == 1 && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            const Vector2 delta = GetMouseDelta();
            yawDegrees -= delta.x * 0.25f;
            pitchDegrees = std::clamp(pitchDegrees + delta.y * 0.25f, 5.0f, 75.0f);
        }

        const float yaw = yawDegrees * DEG2RAD;
        const float pitch = pitchDegrees * DEG2RAD;
        const float radius = 13.0f;
        camera.position = {
            radius * std::sin(yaw) * std::cos(pitch),
            1.0f + radius * std::sin(pitch),
            radius * std::cos(yaw) * std::cos(pitch)
        };

        const Vector3 lightPosition = {
            std::cos(time * 0.7f) * 6.0f,
            5.0f + std::sin(time * 1.3f) * 1.2f,
            std::sin(time * 0.7f) * 6.0f
        };
        const float lightColor[3] = {1.0f, 0.82f, 0.55f};
        const float viewPosition[3] = {camera.position.x, camera.position.y, camera.position.z};
        const float lightPos[3] = {lightPosition.x, lightPosition.y, lightPosition.z};
        const float ambient = 0.16f;
        SetShaderValue(lightingShader, lightPositionLoc, lightPos, SHADER_UNIFORM_VEC3);
        SetShaderValue(lightingShader, lightColorLoc, lightColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(lightingShader, viewPositionLoc, viewPosition, SHADER_UNIFORM_VEC3);
        SetShaderValue(lightingShader, ambientLoc, &ambient, SHADER_UNIFORM_FLOAT);

        const Vector2 mouse = GetMousePosition();
        const float resolution[2] = {800.0f, 450.0f};
        const float mouseNormalized[2] = {
            std::clamp(mouse.x / 800.0f, 0.0f, 1.0f),
            std::clamp(mouse.y / 450.0f, 0.0f, 1.0f)
        };
        SetShaderValue(plasmaShader, timeLoc, &time, SHADER_UNIFORM_FLOAT);
        SetShaderValue(plasmaShader, resolutionLoc, resolution, SHADER_UNIFORM_VEC2);
        SetShaderValue(plasmaShader, mouseLoc, mouseNormalized, SHADER_UNIFORM_VEC2);

        BeginDrawing();
            ClearBackground(RAYWHITE);

            if (mode == 1)
            {
                BeginMode3D(camera);
                    if (useLightingShader) BeginShaderMode(lightingShader);
                        DrawPlane({0.0f, 0.0f, 0.0f}, {24.0f, 24.0f}, Color{112, 176, 96, 255});
                        DrawCube({-3.5f, 1.5f, -1.0f}, 3.0f, 3.0f, 3.0f, BEIGE);
                        DrawCube({2.8f, 2.5f, -3.0f}, 3.0f, 5.0f, 3.0f, SKYBLUE);
                        DrawSphere({2.5f, 1.4f, 2.5f}, 1.4f, PURPLE);
                        DrawCylinder({-2.5f, 0.0f, 3.0f}, 0.0f, 1.4f, 3.2f, 32, GOLD);
                    if (useLightingShader) EndShaderMode();

                    DrawGrid(24, 1.0f);
                    DrawSphere(lightPosition, 0.28f, YELLOW);
                    DrawSphereWires(lightPosition, 0.42f, 8, 12, ORANGE);
                EndMode3D();
            }
            else
            {
                BeginShaderMode(plasmaShader);
                    DrawTexturePro(whiteTexture, {0.0f, 0.0f, 1.0f, 1.0f},
                                   {0.0f, 0.0f, 800.0f, 450.0f},
                                   {0.0f, 0.0f}, 0.0f, WHITE);
                EndShaderMode();
            }

            DrawRectangle(0, 0, 800, 82, Fade(BLACK, 0.72f));
            DrawText("1 lighting shader   2 plasma shader   TAB switch   L lighting on/off",
                     10, 10, 20, WHITE);
            DrawText(mode == 1 ? "Drag to orbit. The yellow sphere is the moving point light."
                               : "Move the mouse: its position is a shader uniform.",
                     10, 38, 20, YELLOW);
            DrawText(TextFormat("Shaders valid: lighting %s, plasma %s",
                                IsShaderValid(lightingShader) ? "yes" : "NO",
                                IsShaderValid(plasmaShader) ? "yes" : "NO"),
                     10, 62, 16, WHITE);
        EndDrawing();
    }

    UnloadTexture(whiteTexture);
    UnloadShader(lightingShader);
    UnloadShader(plasmaShader);
    CloseWindow();
    return 0;
}
