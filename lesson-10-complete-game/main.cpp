// Raylib Lesson 10 — A small complete game: Coin Arena
//
// Ties together the series:
// - game loop, input, delta time, shapes/text (Lessons 1-2)
// - generated textures and sprite drawing (Lessons 3-4)
// - collision and wall sliding (Lesson 5)
// - generated sound effects (Lesson 6)
// - Camera2D follow + screen-to-world mouse aim (Lesson 7)
// - a fragment-shader background (Lesson 9)
// Lesson 8's 3D scene is the one topic intentionally left out.
//
// Goal: collect 15 coins before your health reaches zero.
// WASD/arrows move, mouse aims, left mouse or SPACE shoots.

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace
{
constexpr float kWorldWidth = 1600.0f;
constexpr float kWorldHeight = 900.0f;
constexpr int kCoinsToWin = 15;

enum class GameState { Title, Playing, Won, Lost };

struct Bullet { Vector2 position; Vector2 velocity; float life; };
struct Enemy { Vector2 position; float speed; int health; };
struct Coin { Vector2 position; bool collected; };
struct Particle { Vector2 position; Vector2 velocity; float life; Color color; };

Vector2 Add(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
Vector2 Subtract(Vector2 a, Vector2 b) { return {a.x - b.x, a.y - b.y}; }
Vector2 Scale(Vector2 v, float s) { return {v.x * s, v.y * s}; }
float Length(Vector2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
Vector2 Normalize(Vector2 v)
{
    const float length = Length(v);
    return length > 0.0001f ? Scale(v, 1.0f / length) : Vector2{1.0f, 0.0f};
}

// Deterministic random numbers: same game layout every run, which
// makes bugs reproducible while learning.
struct Rng
{
    std::uint32_t state = 0x12345678u;
    float Next01()
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>((state >> 9) & 0x7fffffu) /
               static_cast<float>(0x800000u);
    }
    float Range(float low, float high) { return low + (high - low) * Next01(); }
};

Texture2D MakePlayerTexture()
{
    Image image = GenImageColor(64, 64, BLANK);
    ImageDrawTriangle(&image, {58, 32}, {12, 10}, {12, 54}, MAROON);
    ImageDrawTriangle(&image, {48, 32}, {20, 20}, {20, 44}, ORANGE);
    ImageDrawCircle(&image, 34, 32, 7, SKYBLUE);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    return texture;
}

Texture2D MakeEnemyTexture()
{
    Image image = GenImageColor(64, 64, BLANK);
    ImageDrawCircle(&image, 32, 32, 27, DARKPURPLE);
    ImageDrawCircle(&image, 32, 32, 20, PURPLE);
    ImageDrawCircle(&image, 23, 27, 5, WHITE);
    ImageDrawCircle(&image, 41, 27, 5, WHITE);
    ImageDrawCircle(&image, 23, 27, 2, BLACK);
    ImageDrawCircle(&image, 41, 27, 2, BLACK);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    return texture;
}

Texture2D MakeCoinTexture()
{
    Image image = GenImageColor(48, 48, BLANK);
    ImageDrawCircle(&image, 24, 24, 21, GOLD);
    ImageDrawCircle(&image, 24, 24, 15, YELLOW);
    ImageDrawCircle(&image, 24, 24, 7, ORANGE);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    return texture;
}

Sound MakeTone(float startFrequency, float endFrequency, float seconds, float amplitude)
{
    constexpr int sampleRate = 44100;
    const int frameCount = static_cast<int>(seconds * sampleRate);
    std::vector<std::int16_t> samples;
    samples.reserve(frameCount);
    float phase = 0.0f;
    for (int i = 0; i < frameCount; ++i)
    {
        const float t = static_cast<float>(i) / sampleRate;
        const float progress = t / seconds;
        const float frequency = startFrequency + (endFrequency - startFrequency) * progress;
        phase += 2.0f * PI * frequency / sampleRate;
        const float envelope = std::min(1.0f, t / 0.005f) * std::exp(-3.0f * progress);
        samples.push_back(static_cast<std::int16_t>(
            amplitude * envelope * std::sin(phase)));
    }

    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(samples.size());
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples.data();
    return LoadSoundFromWave(wave);  // copies/converts the samples
}

const char* kBackgroundVertexShader = R"GLSL(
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

const char* kBackgroundFragmentShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
out vec4 finalColor;
void main()
{
    vec2 uv = fragTexCoord;
    float wave = sin(uv.x * 10.0 + time * 0.7) +
                 sin(uv.y * 8.0 - time * 0.5) +
                 sin((uv.x + uv.y) * 7.0 + time * 0.3);
    wave = wave / 3.0 * 0.5 + 0.5;
    vec3 deep = vec3(0.04, 0.10, 0.16);
    vec3 glow = vec3(0.08, 0.28, 0.34);
    vec3 color = mix(deep, glow, wave);
    finalColor = vec4(color, 1.0) * texture(texture0, uv) * colDiffuse * fragColor;
}
)GLSL";
}  // namespace

int main()
{
    InitWindow(800, 450, "Coin Arena — Raylib Lesson 10");
    InitAudioDevice();
    SetTargetFPS(60);

    Texture2D playerTexture = MakePlayerTexture();
    Texture2D enemyTexture = MakeEnemyTexture();
    Texture2D coinTexture = MakeCoinTexture();
    Image whiteImage = GenImageColor(1, 1, WHITE);
    Texture2D whiteTexture = LoadTextureFromImage(whiteImage);
    UnloadImage(whiteImage);

    Sound shootSound = MakeTone(880.0f, 220.0f, 0.12f, 7000.0f);
    Sound coinSound = MakeTone(1318.0f, 1760.0f, 0.18f, 9000.0f);
    Sound hitSound = MakeTone(180.0f, 70.0f, 0.25f, 12000.0f);
    Sound enemyDownSound = MakeTone(520.0f, 90.0f, 0.28f, 9000.0f);

    Shader backgroundShader = LoadShaderFromMemory(kBackgroundVertexShader,
                                                   kBackgroundFragmentShader);
    const int timeLoc = GetShaderLocation(backgroundShader, "time");

    const std::vector<Rectangle> walls = {
        {360, 180, 240, 36}, {1000, 180, 240, 36},
        {360, 680, 240, 36}, {1000, 680, 240, 36},
        {782, 330, 36, 240}
    };

    GameState state = GameState::Title;
    Vector2 player = {650.0f, 450.0f};  // Clear of the central wall (x 782..818).
    float playerAngle = 0.0f;           // Radians; 0 faces right.
    float playerRadius = 24.0f;
    int health = 100;
    int score = 0;
    int coinsCollected = 0;
    float elapsed = 0.0f;
    float shootCooldown = 0.0f;
    float hurtCooldown = 0.0f;
    float spawnTimer = 0.0f;
    float animationTimer = 0.0f;
    std::vector<Bullet> bullets;
    std::vector<Enemy> enemies;
    std::vector<Coin> coins;
    std::vector<Particle> particles;
    Rng rng;

    auto resetGame = [&]() {
        player = {650.0f, 450.0f};  // Clear of the central wall (x 782..818).
        playerAngle = 0.0f;
        health = 100;
        score = 0;
        coinsCollected = 0;
        elapsed = 0.0f;
        shootCooldown = 0.0f;
        hurtCooldown = 0.0f;
        spawnTimer = 0.0f;
        bullets.clear();
        enemies.clear();
        particles.clear();
        coins.clear();
        rng.state = 0x12345678u;
        for (int i = 0; i < kCoinsToWin; ++i)
        {
            Vector2 position{};
            bool insideWall = true;
            while (insideWall)
            {
                position = {rng.Range(90.0f, kWorldWidth - 90.0f),
                            rng.Range(90.0f, kWorldHeight - 90.0f)};
                insideWall = false;
                for (const Rectangle& wall : walls)
                {
                    const Rectangle expanded = {wall.x - 55.0f, wall.y - 55.0f,
                                                wall.width + 110.0f, wall.height + 110.0f};
                    if (CheckCollisionCircleRec(position, 18.0f, expanded))
                        insideWall = true;
                }
            }
            coins.push_back({position, false});
        }
        state = GameState::Playing;
    };

    Camera2D camera{};
    camera.offset = {400.0f, 225.0f};
    camera.target = player;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();
        animationTimer += dt;

        if (state == GameState::Title && IsKeyPressed(KEY_ENTER)) resetGame();
        if ((state == GameState::Won || state == GameState::Lost) &&
            (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER))) resetGame();

        Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);
        Vector2 aimDirection = {std::cos(playerAngle), std::sin(playerAngle)};

        if (state == GameState::Playing)
        {
            elapsed += dt;
            shootCooldown = std::max(0.0f, shootCooldown - dt);
            hurtCooldown = std::max(0.0f, hurtCooldown - dt);

            Vector2 move = {0.0f, 0.0f};
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move.y -= 1.0f;
            if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move.y += 1.0f;
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move.x -= 1.0f;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1.0f;
            if (Length(move) > 0.0f) move = Normalize(move);
            const float speed = 290.0f;

            // Axis-separated movement: slide along walls (Lesson 5).
            player.x += move.x * speed * dt;
            for (const Rectangle& wall : walls)
                if (CheckCollisionCircleRec(player, playerRadius, wall))
                    player.x -= move.x * speed * dt;
            player.y += move.y * speed * dt;
            for (const Rectangle& wall : walls)
                if (CheckCollisionCircleRec(player, playerRadius, wall))
                    player.y -= move.y * speed * dt;
            player.x = std::clamp(player.x, playerRadius, kWorldWidth - playerRadius);
            player.y = std::clamp(player.y, playerRadius, kWorldHeight - playerRadius);

            mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);

            // Rotation: Q/E turn with the keyboard. The mouse also aims,
            // but only while it is actually moving and not too close to the
            // player; otherwise the ship keeps its heading while you move.
            if (IsKeyDown(KEY_Q) || IsKeyDown(KEY_E))
            {
                const float turnSpeed = 4.2f;  // Radians/sec, about 240 deg/sec.
                if (IsKeyDown(KEY_Q)) playerAngle -= turnSpeed * dt;
                if (IsKeyDown(KEY_E)) playerAngle += turnSpeed * dt;
            }
            else if (Length(GetMouseDelta()) > 0.5f &&
                     Length(Subtract(mouseWorld, player)) > 70.0f)
            {
                const float desired = std::atan2(mouseWorld.y - player.y,
                                                 mouseWorld.x - player.x);
                float difference = desired - playerAngle;
                difference = std::atan2(std::sin(difference), std::cos(difference));
                const float maxStep = 12.0f * dt;  // Fast, but not instant.
                playerAngle += std::clamp(difference, -maxStep, maxStep);
            }
            aimDirection = {std::cos(playerAngle), std::sin(playerAngle)};

            if ((IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_SPACE)) &&
                shootCooldown <= 0.0f)
            {
                bullets.push_back({Add(player, Scale(aimDirection, 30.0f)),
                                   Scale(aimDirection, 620.0f), 1.1f});
                shootCooldown = 0.18f;
                PlaySound(shootSound);
            }

            spawnTimer -= dt;
            if (spawnTimer <= 0.0f && enemies.size() < 14)
            {
                const int side = static_cast<int>(rng.Next01() * 4.0f) % 4;
                Vector2 spawn = {0.0f, 0.0f};
                if (side == 0) spawn = {rng.Range(0.0f, kWorldWidth), 30.0f};
                if (side == 1) spawn = {rng.Range(0.0f, kWorldWidth), kWorldHeight - 30.0f};
                if (side == 2) spawn = {30.0f, rng.Range(0.0f, kWorldHeight)};
                if (side == 3) spawn = {kWorldWidth - 30.0f, rng.Range(0.0f, kWorldHeight)};
                enemies.push_back({spawn, rng.Range(82.0f, 128.0f), 2});
                spawnTimer = std::max(0.55f, 1.6f - elapsed * 0.018f);
            }

            for (Bullet& bullet : bullets)
            {
                bullet.position = Add(bullet.position, Scale(bullet.velocity, dt));
                bullet.life -= dt;
            }

            for (Enemy& enemy : enemies)
            {
                const Vector2 direction = Normalize(Subtract(player, enemy.position));
                enemy.position = Add(enemy.position, Scale(direction, enemy.speed * dt));

                if (hurtCooldown <= 0.0f &&
                    CheckCollisionCircles(player, playerRadius, enemy.position, 24.0f))
                {
                    health -= 12;
                    hurtCooldown = 0.7f;
                    PlaySound(hitSound);
                    if (health <= 0) state = GameState::Lost;
                }
            }

            for (Bullet& bullet : bullets)
            {
                for (Enemy& enemy : enemies)
                {
                    if (bullet.life > 0.0f && enemy.health > 0 &&
                        CheckCollisionCircles(bullet.position, 6.0f, enemy.position, 24.0f))
                    {
                        bullet.life = 0.0f;
                        enemy.health -= 1;
                        if (enemy.health <= 0)
                        {
                            score += 100;
                            PlaySound(enemyDownSound);
                            for (int i = 0; i < 16; ++i)
                            {
                                const float angle = rng.Range(0.0f, 2.0f * PI);
                                particles.push_back({enemy.position,
                                    {std::cos(angle) * rng.Range(50.0f, 220.0f),
                                     std::sin(angle) * rng.Range(50.0f, 220.0f)},
                                    rng.Range(0.3f, 0.7f), PURPLE});
                            }
                        }
                    }
                }
            }

            for (Coin& coin : coins)
            {
                if (!coin.collected &&
                    CheckCollisionCircles(player, playerRadius, coin.position, 18.0f))
                {
                    coin.collected = true;
                    coinsCollected += 1;
                    score += 250;
                    PlaySound(coinSound);
                    if (coinsCollected >= kCoinsToWin) state = GameState::Won;
                }
            }

            bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                [](const Bullet& b) { return b.life <= 0.0f; }), bullets.end());
            enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                [](const Enemy& e) { return e.health <= 0; }), enemies.end());
        }

        for (Particle& particle : particles)
        {
            particle.position = Add(particle.position, Scale(particle.velocity, dt));
            particle.velocity = Scale(particle.velocity, 1.0f - 2.2f * dt);
            particle.life -= dt;
        }
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return p.life <= 0.0f; }), particles.end());

        // Smooth camera follow (Lesson 7).
        const float alpha = 1.0f - std::exp(-6.0f * dt);
        camera.target.x += (player.x - camera.target.x) * alpha;
        camera.target.y += (player.y - camera.target.y) * alpha;
        camera.target.x = std::clamp(camera.target.x, 400.0f, kWorldWidth - 400.0f);
        camera.target.y = std::clamp(camera.target.y, 225.0f, kWorldHeight - 225.0f);

        const float shaderTime = animationTimer;
        SetShaderValue(backgroundShader, timeLoc, &shaderTime, SHADER_UNIFORM_FLOAT);

        BeginDrawing();
            ClearBackground(BLACK);
            BeginShaderMode(backgroundShader);
                DrawTexturePro(whiteTexture, {0, 0, 1, 1}, {0, 0, 800, 450},
                               {0, 0}, 0.0f, WHITE);
            EndShaderMode();

            BeginMode2D(camera);
                DrawRectangleLinesEx({0, 0, kWorldWidth, kWorldHeight}, 8.0f, SKYBLUE);
                for (int x = 0; x <= static_cast<int>(kWorldWidth); x += 100)
                    DrawLine(x, 0, x, static_cast<int>(kWorldHeight), Fade(WHITE, 0.08f));
                for (int y = 0; y <= static_cast<int>(kWorldHeight); y += 100)
                    DrawLine(0, y, static_cast<int>(kWorldWidth), y, Fade(WHITE, 0.08f));
                for (const Rectangle& wall : walls)
                {
                    DrawRectangleRec(wall, DARKGRAY);
                    DrawRectangleLinesEx(wall, 3.0f, LIGHTGRAY);
                }

                const float coinPulse = 1.0f + std::sin(animationTimer * 5.0f) * 0.12f;
                for (const Coin& coin : coins)
                {
                    if (coin.collected) continue;
                    const float size = 40.0f * coinPulse;
                    DrawTexturePro(coinTexture, {0, 0, 48, 48},
                                   {coin.position.x, coin.position.y, size, size},
                                   {size / 2.0f, size / 2.0f}, 0.0f, WHITE);
                }

                for (const Particle& particle : particles)
                    DrawCircleV(particle.position, 4.0f, Fade(particle.color, particle.life));

                for (const Enemy& enemy : enemies)
                {
                    DrawTexturePro(enemyTexture, {0, 0, 64, 64},
                                   {enemy.position.x, enemy.position.y, 54, 54},
                                   {27, 27}, 0.0f, WHITE);
                    DrawRectangle(static_cast<int>(enemy.position.x - 24.0f),
                                  static_cast<int>(enemy.position.y - 36.0f),
                                  24 * enemy.health, 5, RED);
                }

                for (const Bullet& bullet : bullets)
                    DrawCircleV(bullet.position, 6.0f, YELLOW);

                const float aimDegrees = std::atan2(aimDirection.y, aimDirection.x) * RAD2DEG;
                const Color playerTint = hurtCooldown > 0.0f ? RED : WHITE;
                DrawTexturePro(playerTexture, {0, 0, 64, 64},
                               {player.x, player.y, 58, 58}, {29, 29},
                               aimDegrees, playerTint);
                DrawCircleLinesV(mouseWorld, 12.0f, ORANGE);
            EndMode2D();

            // HUD in screen coordinates.
            DrawRectangle(0, 0, 800, 64, Fade(BLACK, 0.72f));
            DrawText(TextFormat("Coins %d/%d   Score %d   Time %.1fs",
                                coinsCollected, kCoinsToWin, score, elapsed),
                     12, 10, 24, WHITE);
            DrawRectangle(12, 42, 220, 14, DARKGRAY);
            DrawRectangle(12, 42, static_cast<int>(220.0f * std::max(health, 0) / 100.0f),
                          14, health > 30 ? GREEN : RED);
            DrawText("WASD move  Q/E or mouse aim  click/SPACE shoot", 400, 38, 18, WHITE);

            if (state == GameState::Title)
            {
                DrawRectangle(0, 0, 800, 450, Fade(BLACK, 0.62f));
                DrawText("COIN ARENA", 250, 130, 54, GOLD);
                DrawText("Collect 15 coins. Shoot the purple chasers.", 190, 205, 24, WHITE);
                DrawText("Press ENTER to start", 285, 260, 28, YELLOW);
            }
            else if (state == GameState::Won || state == GameState::Lost)
            {
                DrawRectangle(0, 0, 800, 450, Fade(BLACK, 0.62f));
                DrawText(state == GameState::Won ? "YOU WIN" : "GAME OVER",
                         285, 140, 54, state == GameState::Won ? GOLD : RED);
                DrawText(TextFormat("Score %d   Coins %d/%d   Time %.1fs",
                                    score, coinsCollected, kCoinsToWin, elapsed),
                         235, 220, 26, WHITE);
                DrawText("Press R to play again", 270, 275, 28, YELLOW);
            }
        EndDrawing();
    }

    UnloadShader(backgroundShader);
    UnloadSound(shootSound);
    UnloadSound(coinSound);
    UnloadSound(hitSound);
    UnloadSound(enemyDownSound);
    UnloadTexture(playerTexture);
    UnloadTexture(enemyTexture);
    UnloadTexture(coinTexture);
    UnloadTexture(whiteTexture);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
