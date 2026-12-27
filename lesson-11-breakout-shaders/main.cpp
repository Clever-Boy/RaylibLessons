// Raylib Lesson 11 (bonus project) - Breakout with shaders
// Build on macOS:
// clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib)
//   -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
//
// Controls: mouse or A/D/arrows move paddle, SPACE/click launches,
// P pauses, R restarts after game over, ESC quits.

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

constexpr int kScreenWidth = 800;
constexpr int kScreenHeight = 600;
constexpr float kPaddleWidth = 112.0f;
constexpr float kPaddleHeight = 16.0f;
constexpr float kPaddleY = 548.0f;
constexpr float kBallRadius = 9.0f;
constexpr int kBrickColumns = 10;
constexpr int kBrickRows = 6;

const char* kVertexShader = R"GLSL(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
out vec2 fragTexCoord;
out vec4 fragColor;
uniform mat4 mvp;
void main()
{
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

// One fragment shader paints the whole background. It receives the time,
// the ball position, and a short-lived impact flash from C++ as uniforms.
const char* kFragmentShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
uniform vec2 resolution;
uniform vec2 ballPosition;  // In pixels, same coordinates as the game.
uniform float impact;       // 1.0 on a brick hit, fades to 0.0.

void main()
{
    vec2 uv = fragTexCoord;
    vec2 centered = uv * 2.0 - 1.0;
    centered.x *= resolution.x / resolution.y;

    // Slow-moving plasma waves.
    float wave = sin(centered.x * 3.1 + time * 0.55)
               + sin(centered.y * 4.3 - time * 0.42)
               + sin((centered.x + centered.y) * 2.4 + time * 0.31);
    wave = wave / 3.0 * 0.5 + 0.5;

    vec3 deep = vec3(0.015, 0.025, 0.075);
    vec3 purple = vec3(0.16, 0.05, 0.34);
    vec3 teal = vec3(0.02, 0.28, 0.34);
    vec3 color = mix(deep, purple, wave);
    color = mix(color, teal, pow(wave, 3.0) * 0.65);

    // A soft glow follows the ball. fragTexCoord.y is flipped compared
    // with raylib's top-left pixel coordinates, so flip it back here.
    vec2 pixel = vec2(uv.x * resolution.x, (1.0 - uv.y) * resolution.y);
    float ballDistance = length(pixel - ballPosition);
    float glow = exp(-ballDistance / 105.0);
    color += vec3(0.10, 0.38, 0.55) * glow;

    // Brick impacts briefly brighten the whole arena.
    color += vec3(0.30, 0.16, 0.42) * impact;

    // Subtle scanlines and vignette.
    float scanline = 0.96 + 0.04 * sin(pixel.y * 3.14159);
    float vignette = 1.0 - 0.38 * dot(centered, centered);
    color *= scanline * vignette;

    finalColor = vec4(color, 1.0) * texture(texture0, uv) * colDiffuse * fragColor;
}
)GLSL";

struct Brick {
    Rectangle rect{};
    Color color = WHITE;
    int hitPoints = 1;
    bool alive = true;
};

struct Particle {
    Vector2 position{};
    Vector2 velocity{};
    float life = 0.0f;
    Color color = WHITE;
};

enum class GameState { Ready, Playing, Paused, LevelClear, GameOver };

float Length(Vector2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }

Vector2 Normalize(Vector2 v)
{
    const float length = Length(v);
    if (length <= 0.0001f) return {0.0f, -1.0f};
    return {v.x / length, v.y / length};
}

// Generate a short tone so the project needs no audio files (Lesson 6).
Sound MakeTone(float startHz, float endHz, float seconds, float amplitude)
{
    constexpr int sampleRate = 44100;
    const int frameCount = static_cast<int>(seconds * sampleRate);
    std::vector<int16_t> samples(static_cast<size_t>(frameCount));
    float phase = 0.0f;
    for (int i = 0; i < frameCount; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(frameCount);
        const float frequency = startHz + (endHz - startHz) * t;
        phase += 2.0f * PI * frequency / static_cast<float>(sampleRate);
        const float envelope = std::sin(PI * t);
        samples[static_cast<size_t>(i)] =
            static_cast<int16_t>(std::sin(phase) * amplitude * envelope);
    }

    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(frameCount);
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples.data();
    return LoadSoundFromWave(wave);
}

std::vector<Brick> MakeBricks(int level)
{
    const Color rowColors[kBrickRows] = {
        {255, 82, 82, 255},   // Red
        {255, 145, 64, 255},  // Orange
        {255, 214, 64, 255},  // Yellow
        {92, 220, 120, 255},  // Green
        {64, 190, 255, 255},  // Blue
        {190, 110, 255, 255}, // Purple
    };

    std::vector<Brick> bricks;
    constexpr float margin = 32.0f;
    constexpr float gap = 6.0f;
    constexpr float brickWidth =
        (kScreenWidth - margin * 2.0f - gap * (kBrickColumns - 1)) / kBrickColumns;
    constexpr float brickHeight = 24.0f;

    for (int row = 0; row < kBrickRows; ++row)
    {
        for (int col = 0; col < kBrickColumns; ++col)
        {
            Brick brick;
            brick.rect = {margin + col * (brickWidth + gap),
                          86.0f + row * (brickHeight + gap),
                          brickWidth, brickHeight};
            brick.color = rowColors[row];
            // The top two rows need two hits from level 2 onward.
            brick.hitPoints = (level >= 2 && row < 2) ? 2 : 1;
            bricks.push_back(brick);
        }
    }
    return bricks;
}

void SpawnParticles(std::vector<Particle>& particles, Vector2 position, Color color)
{
    for (int i = 0; i < 16; ++i)
    {
        const float angle = static_cast<float>(i) / 16.0f * 2.0f * PI;
        const float speed = 70.0f + static_cast<float>((i * 37) % 90);
        particles.push_back({{position.x, position.y},
                             {std::cos(angle) * speed, std::sin(angle) * speed},
                             0.45f, color});
    }
}

}  // namespace

int main()
{
    InitWindow(kScreenWidth, kScreenHeight, "Breakout - Raylib Lesson 11");
    InitAudioDevice();
    SetTargetFPS(60);

    Shader backgroundShader = LoadShaderFromMemory(kVertexShader, kFragmentShader);
    const int timeLoc = GetShaderLocation(backgroundShader, "time");
    const int resolutionLoc = GetShaderLocation(backgroundShader, "resolution");
    const int ballPositionLoc = GetShaderLocation(backgroundShader, "ballPosition");
    const int impactLoc = GetShaderLocation(backgroundShader, "impact");
    const float resolution[2] = {static_cast<float>(kScreenWidth),
                                 static_cast<float>(kScreenHeight)};
    SetShaderValue(backgroundShader, resolutionLoc, resolution, SHADER_UNIFORM_VEC2);

    Image whiteImage = GenImageColor(1, 1, WHITE);
    Texture2D whiteTexture = LoadTextureFromImage(whiteImage);
    UnloadImage(whiteImage);

    Sound paddleSound = MakeTone(320.0f, 520.0f, 0.08f, 8000.0f);
    Sound brickSound = MakeTone(760.0f, 1180.0f, 0.10f, 9000.0f);
    Sound loseSound = MakeTone(420.0f, 90.0f, 0.35f, 11000.0f);

    GameState state = GameState::Ready;
    int level = 1;
    int lives = 3;
    int score = 0;
    float paddleX = (kScreenWidth - kPaddleWidth) * 0.5f;
    Vector2 ball = {kScreenWidth * 0.5f, kPaddleY - kBallRadius - 2.0f};
    Vector2 ballVelocity = {0.0f, 0.0f};
    float impact = 0.0f;
    std::vector<Brick> bricks = MakeBricks(level);
    std::vector<Particle> particles;

    auto resetBallAndPaddle = [&]() {
        paddleX = (kScreenWidth - kPaddleWidth) * 0.5f;
        ball = {kScreenWidth * 0.5f, kPaddleY - kBallRadius - 2.0f};
        ballVelocity = {0.0f, 0.0f};
        state = GameState::Ready;
    };

    auto startLevel = [&](int newLevel) {
        level = newLevel;
        bricks = MakeBricks(level);
        particles.clear();
        resetBallAndPaddle();
    };

    auto resetGame = [&]() {
        lives = 3;
        score = 0;
        startLevel(1);
    };

    while (!WindowShouldClose())
    {
        const float dt = std::min(GetFrameTime(), 1.0f / 30.0f);
        impact = std::max(0.0f, impact - dt * 2.8f);

        if (IsKeyPressed(KEY_P))
        {
            if (state == GameState::Playing) state = GameState::Paused;
            else if (state == GameState::Paused) state = GameState::Playing;
        }
        if (state == GameState::GameOver && IsKeyPressed(KEY_R)) resetGame();
        if (state == GameState::LevelClear &&
            (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))
        {
            startLevel(level + 1);
        }

        if (state == GameState::Ready || state == GameState::Playing)
        {
            // Mouse gives direct control; keys give a steady 520 px/sec.
            if (std::abs(GetMouseDelta().x) > 0.5f)
                paddleX = static_cast<float>(GetMouseX()) - kPaddleWidth * 0.5f;
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) paddleX -= 520.0f * dt;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) paddleX += 520.0f * dt;
            paddleX = std::clamp(paddleX, 0.0f, kScreenWidth - kPaddleWidth);
        }

        if (state == GameState::Ready)
        {
            ball = {paddleX + kPaddleWidth * 0.5f,
                    kPaddleY - kBallRadius - 2.0f};
            if (IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                const float speed = 360.0f + static_cast<float>(level - 1) * 35.0f;
                ballVelocity = Normalize({0.38f, -1.0f});
                ballVelocity.x *= speed;
                ballVelocity.y *= speed;
                state = GameState::Playing;
            }
        }
        else if (state == GameState::Playing)
        {
            // Four substeps keep a fast ball from tunnelling through the
            // paddle or a brick between frames.
            constexpr int substeps = 4;
            const float stepDt = dt / static_cast<float>(substeps);
            for (int step = 0; step < substeps && state == GameState::Playing; ++step)
            {
                const Vector2 previousBall = ball;
                ball.x += ballVelocity.x * stepDt;
                ball.y += ballVelocity.y * stepDt;

                if (ball.x < kBallRadius)
                {
                    ball.x = kBallRadius;
                    ballVelocity.x = std::abs(ballVelocity.x);
                }
                else if (ball.x > kScreenWidth - kBallRadius)
                {
                    ball.x = kScreenWidth - kBallRadius;
                    ballVelocity.x = -std::abs(ballVelocity.x);
                }
                if (ball.y < kBallRadius)
                {
                    ball.y = kBallRadius;
                    ballVelocity.y = std::abs(ballVelocity.y);
                }

                const Rectangle paddle = {paddleX, kPaddleY,
                                          kPaddleWidth, kPaddleHeight};
                if (ballVelocity.y > 0.0f &&
                    CheckCollisionCircleRec(ball, kBallRadius, paddle))
                {
                    // Where the ball lands on the paddle chooses the angle:
                    // center goes straight up, edges go up to 65 degrees.
                    const float paddleCenter = paddleX + kPaddleWidth * 0.5f;
                    const float offset = std::clamp(
                        (ball.x - paddleCenter) / (kPaddleWidth * 0.5f),
                        -1.0f, 1.0f);
                    const float angle = offset * 65.0f * DEG2RAD;
                    const float speed = std::min(Length(ballVelocity) * 1.015f, 680.0f);
                    ballVelocity = {std::sin(angle) * speed,
                                    -std::cos(angle) * speed};
                    ball.y = kPaddleY - kBallRadius - 1.0f;
                    PlaySound(paddleSound);
                }

                for (Brick& brick : bricks)
                {
                    if (!brick.alive ||
                        !CheckCollisionCircleRec(ball, kBallRadius, brick.rect))
                    {
                        continue;
                    }

                    // Compare the previous position with the brick to decide
                    // whether this was mainly a top/bottom or side hit.
                    const bool wasAbove = previousBall.y + kBallRadius <= brick.rect.y;
                    const bool wasBelow = previousBall.y - kBallRadius >=
                                          brick.rect.y + brick.rect.height;
                    const bool wasLeft = previousBall.x + kBallRadius <= brick.rect.x;
                    const bool wasRight = previousBall.x - kBallRadius >=
                                          brick.rect.x + brick.rect.width;
                    if (wasAbove || wasBelow) ballVelocity.y = -ballVelocity.y;
                    else if (wasLeft || wasRight) ballVelocity.x = -ballVelocity.x;
                    else ballVelocity.y = -ballVelocity.y;

                    --brick.hitPoints;
                    impact = 1.0f;
                    PlaySound(brickSound);
                    if (brick.hitPoints <= 0)
                    {
                        brick.alive = false;
                        score += 100;
                        SpawnParticles(particles,
                                       {brick.rect.x + brick.rect.width * 0.5f,
                                        brick.rect.y + brick.rect.height * 0.5f},
                                       brick.color);
                    }
                    else
                    {
                        score += 25;
                    }
                    break;  // One brick per substep keeps bounces predictable.
                }

                if (ball.y - kBallRadius > kScreenHeight)
                {
                    --lives;
                    PlaySound(loseSound);
                    if (lives <= 0) state = GameState::GameOver;
                    else resetBallAndPaddle();
                }
            }

            const bool anyBrickAlive = std::any_of(
                bricks.begin(), bricks.end(),
                [](const Brick& brick) { return brick.alive; });
            if (!anyBrickAlive && state == GameState::Playing)
                state = GameState::LevelClear;
        }

        for (Particle& particle : particles)
        {
            particle.life -= dt;
            particle.position.x += particle.velocity.x * dt;
            particle.position.y += particle.velocity.y * dt;
            particle.velocity.y += 260.0f * dt;
        }
        particles.erase(std::remove_if(particles.begin(), particles.end(),
                                       [](const Particle& particle) {
                                           return particle.life <= 0.0f;
                                       }),
                        particles.end());

        const float time = static_cast<float>(GetTime());
        const float ballPosition[2] = {ball.x, ball.y};
        SetShaderValue(backgroundShader, timeLoc, &time, SHADER_UNIFORM_FLOAT);
        SetShaderValue(backgroundShader, ballPositionLoc, ballPosition,
                       SHADER_UNIFORM_VEC2);
        SetShaderValue(backgroundShader, impactLoc, &impact, SHADER_UNIFORM_FLOAT);

        BeginDrawing();
            ClearBackground(BLACK);

            BeginShaderMode(backgroundShader);
                DrawTexturePro(whiteTexture, {0, 0, 1, 1},
                               {0, 0, kScreenWidth, kScreenHeight},
                               {0, 0}, 0.0f, WHITE);
            EndShaderMode();

            for (const Brick& brick : bricks)
            {
                if (!brick.alive) continue;
                Color color = brick.color;
                if (brick.hitPoints > 1) color = Fade(color, 0.62f);
                DrawRectangleRounded(brick.rect, 0.18f, 4, color);
                DrawRectangleRoundedLinesEx(brick.rect, 0.18f, 4, 1.5f,
                                            Fade(WHITE, 0.45f));
                if (brick.hitPoints > 1)
                {
                    DrawText("2", static_cast<int>(brick.rect.x + brick.rect.width * 0.5f - 4),
                             static_cast<int>(brick.rect.y + 4), 16, WHITE);
                }
            }

            for (const Particle& particle : particles)
                DrawCircleV(particle.position, 3.0f,
                            Fade(particle.color, std::clamp(particle.life / 0.45f,
                                                            0.0f, 1.0f)));

            // Paddle and ball get simple layered glow without another shader.
            DrawRectangleRounded({paddleX - 4, kPaddleY - 4,
                                  kPaddleWidth + 8, kPaddleHeight + 8},
                                 0.45f, 6, Fade(SKYBLUE, 0.20f));
            DrawRectangleRounded({paddleX, kPaddleY, kPaddleWidth, kPaddleHeight},
                                 0.45f, 6, RAYWHITE);
            DrawCircleV(ball, kBallRadius + 7.0f, Fade(SKYBLUE, 0.20f));
            DrawCircleV(ball, kBallRadius, WHITE);

            DrawText(TextFormat("Score %d", score), 24, 18, 24, WHITE);
            DrawText(TextFormat("Level %d", level), 350, 18, 24, WHITE);
            DrawText(TextFormat("Lives %d", lives), 690, 18, 24, WHITE);
            DrawText("Mouse/A/D move   SPACE launch   P pause", 238, 572, 18,
                     Fade(WHITE, 0.78f));

            if (state == GameState::Ready)
            {
                DrawText("BREAKOUT", 292, 330, 42, GOLD);
                DrawText("Press SPACE or click to launch", 252, 386, 22, WHITE);
            }
            else if (state == GameState::Paused)
            {
                DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.55f));
                DrawText("PAUSED", 338, 270, 42, WHITE);
                DrawText("Press P to continue", 310, 326, 22, WHITE);
            }
            else if (state == GameState::LevelClear)
            {
                DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.45f));
                DrawText("LEVEL CLEAR", 272, 255, 42, GREEN);
                DrawText("Press ENTER for the next level", 248, 314, 22, WHITE);
            }
            else if (state == GameState::GameOver)
            {
                DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.62f));
                DrawText("GAME OVER", 288, 248, 42, RED);
                DrawText(TextFormat("Final score %d", score), 322, 306, 24, WHITE);
                DrawText("Press R to play again", 292, 346, 22, WHITE);
            }
        EndDrawing();
    }

    UnloadShader(backgroundShader);
    UnloadTexture(whiteTexture);
    UnloadSound(paddleSound);
    UnloadSound(brickSound);
    UnloadSound(loseSound);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
