// Raylib Lesson 11 (bonus project) - Breakout with shaders
// Build on macOS:
// clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib)
//   -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
//
// Controls: mouse or A/D/arrows move paddle, SPACE/click launches/fires,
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

#if defined(PLATFORM_WEB)
const char* kVertexShader = R"GLSL(
#version 100
attribute vec3 vertexPosition;
attribute vec2 vertexTexCoord;
attribute vec4 vertexColor;
varying vec2 fragTexCoord;
varying vec4 fragColor;
uniform mat4 mvp;
void main()
{
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";
#else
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
#endif

// One fragment shader paints the whole background. It receives the time,
// the ball position, and a short-lived impact flash from C++ as uniforms.
#if defined(PLATFORM_WEB)
const char* kFragmentShader = R"GLSL(
#version 100
precision mediump float;
varying vec2 fragTexCoord;
varying vec4 fragColor;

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

    gl_FragColor = vec4(color, 1.0) * texture2D(texture0, uv) * colDiffuse * fragColor;
}
)GLSL";
#else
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
#endif

enum class PowerUpType { MultiBall, Sticky, Laser };

struct Brick {
    Rectangle rect{};
    Color color = WHITE;
    int hitPoints = 1;
    bool alive = true;
    bool hasPowerUp = false;
    PowerUpType powerUpType = PowerUpType::MultiBall;
};

struct Ball {
    Vector2 position{};
    Vector2 velocity{};
    bool stuckToPaddle = false;
    float paddleOffset = 0.0f;  // -1 at left edge, +1 at right edge.
};

struct FallingPowerUp {
    Vector2 position{};
    PowerUpType type = PowerUpType::MultiBall;
};

struct LaserBolt {
    Vector2 position{};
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
            // Deterministic drops: 12 of the 60 bricks hide a power-up.
            // Types cycle M -> S -> L so all three appear in every level.
            brick.hasPowerUp = ((col + row * 3 + level) % 5 == 0);
            brick.powerUpType = static_cast<PowerUpType>((row + col) % 3);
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
    Sound powerUpSound = MakeTone(520.0f, 1320.0f, 0.22f, 9000.0f);
    Sound laserSound = MakeTone(1500.0f, 500.0f, 0.09f, 6500.0f);

    GameState state = GameState::Ready;
    int level = 1;
    int lives = 3;
    int score = 0;
    float paddleX = (kScreenWidth - kPaddleWidth) * 0.5f;
    std::vector<Ball> balls;
    std::vector<FallingPowerUp> fallingPowerUps;
    std::vector<LaserBolt> laserBolts;
    float stickyTimer = 0.0f;
    float laserTimer = 0.0f;
    float laserCooldown = 0.0f;
    float impact = 0.0f;
    std::vector<Brick> bricks = MakeBricks(level);
    std::vector<Particle> particles;

    auto resetBallAndPaddle = [&]() {
        paddleX = (kScreenWidth - kPaddleWidth) * 0.5f;
        balls.clear();
        balls.push_back({{kScreenWidth * 0.5f, kPaddleY - kBallRadius - 2.0f},
                         {0.0f, 0.0f}, true, 0.0f});
        fallingPowerUps.clear();
        laserBolts.clear();
        stickyTimer = 0.0f;
        laserTimer = 0.0f;
        laserCooldown = 0.0f;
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

    auto damageBrick = [&](Brick& brick) {
        --brick.hitPoints;
        impact = 1.0f;
        PlaySound(brickSound);
        if (brick.hitPoints > 0)
        {
            score += 25;
            return;
        }
        brick.alive = false;
        score += 100;
        const Vector2 center = {brick.rect.x + brick.rect.width * 0.5f,
                                brick.rect.y + brick.rect.height * 0.5f};
        SpawnParticles(particles, center, brick.color);
        if (brick.hasPowerUp)
            fallingPowerUps.push_back({center, brick.powerUpType});
    };

    auto applyPowerUp = [&](PowerUpType type) {
        PlaySound(powerUpSound);
        score += 50;
        if (type == PowerUpType::Sticky)
        {
            stickyTimer = 20.0f;
        }
        else if (type == PowerUpType::Laser)
        {
            laserTimer = 15.0f;
        }
        else
        {
            // Split every flying ball into three, capped at nine balls.
            const std::vector<Ball> originals = balls;
            for (const Ball& original : originals)
            {
                if (original.stuckToPaddle) continue;
                for (float degrees : {-28.0f, 28.0f})
                {
                    if (balls.size() >= 9) break;
                    const float angle = degrees * DEG2RAD;
                    const float c = std::cos(angle);
                    const float sn = std::sin(angle);
                    Ball copy = original;
                    copy.velocity = {original.velocity.x * c - original.velocity.y * sn,
                                     original.velocity.x * sn + original.velocity.y * c};
                    balls.push_back(copy);
                }
            }
        }
    };

    resetBallAndPaddle();  // Create the first ball before the game loop.
    bool touchWasDown = false;

    while (!WindowShouldClose())
    {
        const float dt = std::min(GetFrameTime(), 1.0f / 30.0f);
        impact = std::max(0.0f, impact - dt * 2.8f);

        if (IsKeyPressed(KEY_P))
        {
            if (state == GameState::Playing) state = GameState::Paused;
            else if (state == GameState::Paused) state = GameState::Playing;
        }
        const bool touchDown = GetTouchPointCount() > 0;
        const bool touchPressed = touchDown && !touchWasDown;
        touchWasDown = touchDown;

        if (state == GameState::GameOver &&
            (IsKeyPressed(KEY_R) || touchPressed)) resetGame();
        if (state == GameState::LevelClear &&
            (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || touchPressed))
        {
            startLevel(level + 1);
        }

        if (state == GameState::Ready || state == GameState::Playing)
        {
            // Touch drag / mouse gives direct control; keys give 520 px/sec.
            if (touchDown)
                paddleX = GetTouchPosition(0).x - kPaddleWidth * 0.5f;
            else if (std::abs(GetMouseDelta().x) > 0.5f)
                paddleX = static_cast<float>(GetMouseX()) - kPaddleWidth * 0.5f;
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) paddleX -= 520.0f * dt;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) paddleX += 520.0f * dt;
            paddleX = std::clamp(paddleX, 0.0f, kScreenWidth - kPaddleWidth);
        }

        const bool launchPressed = IsKeyPressed(KEY_SPACE) ||
                                   IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
                                   touchPressed;
        const bool anyBallStuck = std::any_of(
            balls.begin(), balls.end(),
            [](const Ball& ball) { return ball.stuckToPaddle; });

        // Stuck balls ride the paddle until launched. Their stored offset
        // decides the launch angle, just like a normal paddle bounce.
        for (Ball& ball : balls)
        {
            if (!ball.stuckToPaddle) continue;
            ball.position = {paddleX + kPaddleWidth * 0.5f +
                                 ball.paddleOffset * kPaddleWidth * 0.5f,
                             kPaddleY - kBallRadius - 2.0f};
        }

        if ((state == GameState::Ready || state == GameState::Playing) &&
            anyBallStuck && launchPressed)
        {
            const float baseSpeed = 360.0f + static_cast<float>(level - 1) * 35.0f;
            for (Ball& ball : balls)
            {
                if (!ball.stuckToPaddle) continue;
                const float speed = Length(ball.velocity) > 1.0f
                                        ? Length(ball.velocity)
                                        : baseSpeed;
                const float angle = ball.paddleOffset * 65.0f * DEG2RAD;
                ball.velocity = {std::sin(angle) * speed,
                                 -std::cos(angle) * speed};
                ball.stuckToPaddle = false;
            }
            state = GameState::Playing;
        }
        else if (state == GameState::Playing)
        {
            stickyTimer = std::max(0.0f, stickyTimer - dt);
            laserTimer = std::max(0.0f, laserTimer - dt);
            laserCooldown = std::max(0.0f, laserCooldown - dt);

            // SPACE/click fires twin lasers while the laser power-up lasts.
            if (laserTimer > 0.0f && laserCooldown <= 0.0f &&
                (IsKeyDown(KEY_SPACE) || IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
                 touchDown))
            {
                laserBolts.push_back({{paddleX + 10.0f, kPaddleY - 12.0f}});
                laserBolts.push_back({{paddleX + kPaddleWidth - 10.0f,
                                       kPaddleY - 12.0f}});
                laserCooldown = 0.28f;
                PlaySound(laserSound);
            }

            // Falling power-up capsules: catch with the paddle.
            const Rectangle paddle = {paddleX, kPaddleY,
                                      kPaddleWidth, kPaddleHeight};
            for (size_t i = 0; i < fallingPowerUps.size();)
            {
                FallingPowerUp& powerUp = fallingPowerUps[i];
                powerUp.position.y += 155.0f * dt;
                const Rectangle capsule = {powerUp.position.x - 17.0f,
                                           powerUp.position.y - 11.0f,
                                           34.0f, 22.0f};
                if (CheckCollisionRecs(capsule, paddle))
                {
                    applyPowerUp(powerUp.type);
                    fallingPowerUps.erase(fallingPowerUps.begin() +
                                          static_cast<long>(i));
                }
                else if (powerUp.position.y > kScreenHeight + 20.0f)
                {
                    fallingPowerUps.erase(fallingPowerUps.begin() +
                                          static_cast<long>(i));
                }
                else
                {
                    ++i;
                }
            }

            // Laser bolts travel up and damage the first brick they touch.
            for (size_t i = 0; i < laserBolts.size();)
            {
                LaserBolt& bolt = laserBolts[i];
                bolt.position.y -= 760.0f * dt;
                bool removeBolt = bolt.position.y < -20.0f;
                if (!removeBolt)
                {
                    const Rectangle boltRect = {bolt.position.x - 2.0f,
                                                bolt.position.y - 9.0f,
                                                4.0f, 18.0f};
                    for (Brick& brick : bricks)
                    {
                        if (brick.alive && CheckCollisionRecs(boltRect, brick.rect))
                        {
                            damageBrick(brick);
                            removeBolt = true;
                            break;
                        }
                    }
                }
                if (removeBolt)
                    laserBolts.erase(laserBolts.begin() + static_cast<long>(i));
                else
                    ++i;
            }

            // Four substeps keep fast balls from tunnelling through the
            // paddle or bricks between frames.
            constexpr int substeps = 4;
            const float stepDt = dt / static_cast<float>(substeps);
            for (int step = 0; step < substeps && state == GameState::Playing; ++step)
            {
                for (size_t ballIndex = 0; ballIndex < balls.size();)
                {
                    Ball& ball = balls[ballIndex];
                    if (ball.stuckToPaddle)
                    {
                        ++ballIndex;
                        continue;
                    }

                    const Vector2 previousPosition = ball.position;
                    ball.position.x += ball.velocity.x * stepDt;
                    ball.position.y += ball.velocity.y * stepDt;

                    if (ball.position.x < kBallRadius)
                    {
                        ball.position.x = kBallRadius;
                        ball.velocity.x = std::abs(ball.velocity.x);
                    }
                    else if (ball.position.x > kScreenWidth - kBallRadius)
                    {
                        ball.position.x = kScreenWidth - kBallRadius;
                        ball.velocity.x = -std::abs(ball.velocity.x);
                    }
                    if (ball.position.y < kBallRadius)
                    {
                        ball.position.y = kBallRadius;
                        ball.velocity.y = std::abs(ball.velocity.y);
                    }

                    if (ball.velocity.y > 0.0f &&
                        CheckCollisionCircleRec(ball.position, kBallRadius, paddle))
                    {
                        const float paddleCenter = paddleX + kPaddleWidth * 0.5f;
                        const float offset = std::clamp(
                            (ball.position.x - paddleCenter) /
                                (kPaddleWidth * 0.5f),
                            -1.0f, 1.0f);
                        const float angle = offset * 65.0f * DEG2RAD;
                        const float speed =
                            std::min(Length(ball.velocity) * 1.015f, 680.0f);
                        ball.velocity = {std::sin(angle) * speed,
                                         -std::cos(angle) * speed};
                        ball.position.y = kPaddleY - kBallRadius - 1.0f;
                        PlaySound(paddleSound);

                        if (stickyTimer > 0.0f)
                        {
                            ball.stuckToPaddle = true;
                            ball.paddleOffset = offset;
                        }
                    }

                    if (!ball.stuckToPaddle)
                    {
                        for (Brick& brick : bricks)
                        {
                            if (!brick.alive ||
                                !CheckCollisionCircleRec(ball.position,
                                                         kBallRadius, brick.rect))
                            {
                                continue;
                            }

                            const bool wasAbove =
                                previousPosition.y + kBallRadius <= brick.rect.y;
                            const bool wasBelow =
                                previousPosition.y - kBallRadius >=
                                brick.rect.y + brick.rect.height;
                            const bool wasLeft =
                                previousPosition.x + kBallRadius <= brick.rect.x;
                            const bool wasRight =
                                previousPosition.x - kBallRadius >=
                                brick.rect.x + brick.rect.width;
                            if (wasAbove || wasBelow)
                                ball.velocity.y = -ball.velocity.y;
                            else if (wasLeft || wasRight)
                                ball.velocity.x = -ball.velocity.x;
                            else
                                ball.velocity.y = -ball.velocity.y;

                            damageBrick(brick);
                            break;  // One brick per ball per substep.
                        }
                    }

                    if (ball.position.y - kBallRadius > kScreenHeight)
                    {
                        balls.erase(balls.begin() + static_cast<long>(ballIndex));
                    }
                    else
                    {
                        ++ballIndex;
                    }
                }

                // A life is lost only when the last ball is gone.
                if (balls.empty())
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
        const Vector2 glowBall = balls.empty()
                                     ? Vector2{paddleX + kPaddleWidth * 0.5f, kPaddleY}
                                     : balls.front().position;
        const float ballPosition[2] = {glowBall.x, glowBall.y};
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

            // Falling power-up capsules: M = multi-ball, S = sticky, L = laser.
            for (const FallingPowerUp& powerUp : fallingPowerUps)
            {
                Color color = GOLD;
                const char* label = "M";
                if (powerUp.type == PowerUpType::Sticky) { color = GREEN; label = "S"; }
                if (powerUp.type == PowerUpType::Laser) { color = RED; label = "L"; }
                const Rectangle capsule = {powerUp.position.x - 17.0f,
                                           powerUp.position.y - 11.0f,
                                           34.0f, 22.0f};
                DrawRectangleRounded(capsule, 0.55f, 6, color);
                DrawRectangleRoundedLinesEx(capsule, 0.55f, 6, 2.0f, WHITE);
                DrawText(label, static_cast<int>(powerUp.position.x - 6),
                         static_cast<int>(powerUp.position.y - 9), 18, BLACK);
            }

            for (const LaserBolt& bolt : laserBolts)
            {
                DrawRectangle(static_cast<int>(bolt.position.x - 3),
                              static_cast<int>(bolt.position.y - 11), 6, 22,
                              Fade(RED, 0.35f));
                DrawRectangle(static_cast<int>(bolt.position.x - 1),
                              static_cast<int>(bolt.position.y - 9), 3, 18,
                              YELLOW);
            }

            // Paddle and balls get simple layered glow without another shader.
            DrawRectangleRounded({paddleX - 4, kPaddleY - 4,
                                  kPaddleWidth + 8, kPaddleHeight + 8},
                                 0.45f, 6, Fade(SKYBLUE, 0.20f));
            DrawRectangleRounded({paddleX, kPaddleY, kPaddleWidth, kPaddleHeight},
                                 0.45f, 6, RAYWHITE);
            if (laserTimer > 0.0f)
            {
                DrawRectangle(static_cast<int>(paddleX + 5), static_cast<int>(kPaddleY - 12),
                              10, 14, RED);
                DrawRectangle(static_cast<int>(paddleX + kPaddleWidth - 15),
                              static_cast<int>(kPaddleY - 12), 10, 14, RED);
            }
            for (const Ball& ball : balls)
            {
                DrawCircleV(ball.position, kBallRadius + 7.0f,
                            Fade(ball.stuckToPaddle ? GREEN : SKYBLUE, 0.20f));
                DrawCircleV(ball.position, kBallRadius, WHITE);
            }

            // Team banner, always visible during play.
            {
                const char* banner = "SADASHIVGAD WARRIORS";
                const int bannerFontSize = 24;
                const int bannerTextWidth = MeasureText(banner, bannerFontSize);
                const int bannerWidth = bannerTextWidth + 44;
                const int bannerX = (kScreenWidth - bannerWidth) / 2;
                DrawRectangleRounded({static_cast<float>(bannerX), 44.0f,
                                      static_cast<float>(bannerWidth), 32.0f},
                                     0.35f, 6, Fade(BLACK, 0.58f));
                DrawRectangleRoundedLinesEx({static_cast<float>(bannerX), 44.0f,
                                             static_cast<float>(bannerWidth), 32.0f},
                                            0.35f, 6, 2.0f, GOLD);
                DrawText(banner, (kScreenWidth - bannerTextWidth) / 2, 48,
                         bannerFontSize, GOLD);
            }

            DrawText(TextFormat("Score %d", score), 24, 18, 24, WHITE);
            DrawText(TextFormat("Level %d", level), 350, 18, 24, WHITE);
            DrawText(TextFormat("Lives %d", lives), 690, 18, 24, WHITE);
            DrawText("Drag/mouse/A/D move   tap/SPACE launch/fire", 190, 572, 18,
                     Fade(WHITE, 0.78f));
            if (stickyTimer > 0.0f)
                DrawText(TextFormat("STICKY %.0fs", stickyTimer), 24, 48, 18, GREEN);
            if (laserTimer > 0.0f)
                DrawText(TextFormat("LASER %.0fs", laserTimer), 690, 48, 18, RED);
            if (balls.size() > 1)
                DrawText(TextFormat("BALLS %d", static_cast<int>(balls.size())),
                         24, 572, 18, GOLD);

            if (state == GameState::Ready)
            {
                DrawText("SADASHIVGAD WARRIORS", (kScreenWidth - MeasureText("SADASHIVGAD WARRIORS", 42)) / 2, 282, 42, GOLD);
                DrawText("BREAKOUT", 292, 330, 42, WHITE);
                DrawText("Tap or press SPACE to launch", 252, 386, 22, WHITE);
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
                DrawText("Tap or press ENTER for next level", 238, 314, 22, WHITE);
            }
            else if (state == GameState::GameOver)
            {
                DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.62f));
                DrawText("GAME OVER", 288, 248, 42, RED);
                DrawText(TextFormat("Final score %d", score), 322, 306, 24, WHITE);
                DrawText("Tap or press R to play again", 262, 346, 22, WHITE);
            }
        EndDrawing();
    }

    UnloadShader(backgroundShader);
    UnloadTexture(whiteTexture);
    UnloadSound(paddleSound);
    UnloadSound(brickSound);
    UnloadSound(loseSound);
    UnloadSound(powerUpSound);
    UnloadSound(laserSound);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
