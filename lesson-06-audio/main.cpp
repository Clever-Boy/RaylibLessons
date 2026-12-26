// Raylib Lesson 6 — Audio
// Generated sound effects, a generated music loop, and optional
// streamed music from assets/music.ogg or assets/music.mp3.
//
// Key ideas:
// - InitAudioDevice() before loading/playing audio; unload sounds
//   and music before CloseAudioDevice().
// - Wave = sample data in CPU RAM. Sound = a short effect decoded
//   into an audio buffer, ready to play immediately.
// - Music = a long track streamed in chunks. Call
//   UpdateMusicStream(music) every frame to refill its buffers.
// - A sample is one number: how far to push the speaker at one
//   instant. At 44,100 Hz, 0.25 seconds is 11,025 mono frames.
// - Trigger one-shot effects on events (IsKeyPressed, collision),
//   not every frame while a key is held.

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace
{
constexpr int kSampleRate = 44100;
constexpr float kPi = 3.14159265358979323846f;

// Short attack + exponential decay. Without an envelope, a tone that
// starts or stops at a non-zero sample makes an audible click.
float Envelope(float t, float duration)
{
    const float attack = std::min(1.0f, t / 0.005f);
    const float decay = std::exp(-3.0f * t / duration);
    return attack * decay;
}

Sound SamplesToSound(const std::vector<std::int16_t>& samples)
{
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(samples.size());
    wave.sampleRate = kSampleRate;
    wave.sampleSize = 16;  // each sample is a signed 16-bit integer
    wave.channels = 1;     // mono: one sample per frame
    wave.data = const_cast<std::int16_t*>(samples.data());

    // LoadSoundFromWave converts/copies the samples into raylib's
    // audio buffer, so the vector may safely go out of scope after
    // this call. Do not call UnloadWave on this borrowed data.
    return LoadSoundFromWave(wave);
}

// A sequence of sine notes: {frequency in Hz, seconds}.
Sound MakeNotes(const std::vector<std::pair<float, float>>& notes, float amplitude)
{
    std::vector<std::int16_t> samples;

    for (const auto& [frequency, seconds] : notes)
    {
        const int frameCount = static_cast<int>(seconds * kSampleRate);
        for (int i = 0; i < frameCount; ++i)
        {
            const float t = static_cast<float>(i) / kSampleRate;
            const float value = std::sin(2.0f * kPi * frequency * t);
            const float sample = amplitude * Envelope(t, seconds) * value;
            samples.push_back(static_cast<std::int16_t>(sample));
        }
    }

    return SamplesToSound(samples);
}

// Frequency sweep for a jump. Phase must be accumulated: using
// sin(2*pi*f(t)*t) directly would give the wrong instantaneous pitch.
Sound MakeJump()
{
    constexpr float duration = 0.28f;
    constexpr float startFrequency = 320.0f;
    constexpr float endFrequency = 920.0f;
    const int frameCount = static_cast<int>(duration * kSampleRate);

    std::vector<std::int16_t> samples;
    samples.reserve(frameCount);
    float phase = 0.0f;

    for (int i = 0; i < frameCount; ++i)
    {
        const float t = static_cast<float>(i) / kSampleRate;
        const float progress = t / duration;
        const float frequency = startFrequency +
            (endFrequency - startFrequency) * progress;
        phase += 2.0f * kPi * frequency / kSampleRate;

        const float sample = 9000.0f * Envelope(t, duration) * std::sin(phase);
        samples.push_back(static_cast<std::int16_t>(sample));
    }

    return SamplesToSound(samples);
}

// Filtered deterministic noise for a soft bump/thud.
Sound MakeBump()
{
    constexpr float duration = 0.18f;
    const int frameCount = static_cast<int>(duration * kSampleRate);

    std::vector<std::int16_t> samples;
    samples.reserve(frameCount);
    std::uint32_t state = 0x12345678u;
    float filtered = 0.0f;

    for (int i = 0; i < frameCount; ++i)
    {
        // Small LCG: repeatable noise without needing rand().
        state = state * 1664525u + 1013904223u;
        const float noise = static_cast<float>((state >> 9) & 0x7fffffu) /
                                static_cast<float>(0x3fffffu) - 1.0f;
        filtered += 0.16f * (noise - filtered);  // one-pole low-pass

        const float t = static_cast<float>(i) / kSampleRate;
        const float sample = 14000.0f * Envelope(t, duration) * filtered;
        samples.push_back(static_cast<std::int16_t>(sample));
    }

    return SamplesToSound(samples);
}

// Fallback background loop when no music file is present. This is a
// Sound, not streamed Music: the whole 3.6-second loop is in memory.
Sound MakeMelodyLoop()
{
    return MakeNotes({
        {261.63f, 0.45f},  // C4
        {329.63f, 0.45f},  // E4
        {392.00f, 0.45f},  // G4
        {329.63f, 0.45f},  // E4
        {440.00f, 0.45f},  // A4
        {392.00f, 0.45f},  // G4
        {329.63f, 0.45f},  // E4
        {261.63f, 0.45f},  // C4
    }, 4200.0f);
}
}  // namespace

int main()
{
    InitWindow(800, 450, "Raylib Lesson 6");
    InitAudioDevice();
    SetTargetFPS(60);

    Sound coinSound = MakeNotes({
        {1318.51f, 0.09f},  // E6
        {1760.00f, 0.16f},  // A6
    }, 10000.0f);
    Sound jumpSound = MakeJump();
    Sound bumpSound = MakeBump();
    SetSoundVolume(bumpSound, 0.7f);

    // Optional streamed music. Paths are relative to the folder from
    // which ./game is launched. Without a file, use the generated loop.
    const char* musicPath = nullptr;
    if (FileExists("assets/music.ogg")) musicPath = "assets/music.ogg";
    else if (FileExists("assets/music.mp3")) musicPath = "assets/music.mp3";

    Music music{};
    bool useMusicFile = false;
    if (musicPath != nullptr)
    {
        music = LoadMusicStream(musicPath);
        useMusicFile = IsMusicValid(music);
        if (useMusicFile)
        {
            music.looping = true;
            SetMusicVolume(music, 0.55f);
            PlayMusicStream(music);
        }
    }

    Sound melodyLoop{};
    if (!useMusicFile)
    {
        melodyLoop = MakeMelodyLoop();
        PlaySound(melodyLoop);
    }

    float masterVolume = 0.8f;
    SetMasterVolume(masterVolume);
    bool musicOn = true;

    Vector2 player = {120.0f, 300.0f};
    const float playerRadius = 22.0f;
    const Vector2 coinPositions[] = {
        {260, 150}, {520, 120}, {660, 320}, {420, 340}, {170, 120}
    };
    int coinIndex = 0;
    int score = 0;
    float jumpTimer = 0.0f;
    float bumpCooldown = 0.0f;

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();

        // Streaming music needs this every frame. It is safe to call
        // while paused; raylib returns without refilling buffers.
        if (useMusicFile) UpdateMusicStream(music);
        else if (musicOn && !IsSoundPlaying(melodyLoop)) PlaySound(melodyLoop);

        if (IsKeyPressed(KEY_M))
        {
            musicOn = !musicOn;
            if (useMusicFile)
            {
                if (musicOn) ResumeMusicStream(music);
                else PauseMusicStream(music);
            }
            else if (musicOn) PlaySound(melodyLoop);
            else StopSound(melodyLoop);
        }

        if (IsKeyPressed(KEY_EQUAL))
        {
            masterVolume = std::min(1.0f, masterVolume + 0.1f);
            SetMasterVolume(masterVolume);
        }
        if (IsKeyPressed(KEY_MINUS))
        {
            masterVolume = std::max(0.0f, masterVolume - 0.1f);
            SetMasterVolume(masterVolume);
        }

        Vector2 move = {0.0f, 0.0f};
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move.y -= 240.0f * dt;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move.y += 240.0f * dt;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move.x -= 240.0f * dt;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 240.0f * dt;
        player.x += move.x;
        player.y += move.y;

        bumpCooldown = std::max(0.0f, bumpCooldown - dt);
        const bool hitEdge =
            player.x < playerRadius || player.x > 800.0f - playerRadius ||
            player.y < playerRadius || player.y > 450.0f - playerRadius;
        if (hitEdge && bumpCooldown <= 0.0f)
        {
            PlaySound(bumpSound);
            bumpCooldown = 0.25f;
        }
        player.x = std::clamp(player.x, playerRadius, 800.0f - playerRadius);
        player.y = std::clamp(player.y, playerRadius, 450.0f - playerRadius);

        if (IsKeyPressed(KEY_SPACE) && jumpTimer <= 0.0f)
        {
            jumpTimer = 0.45f;
            PlaySound(jumpSound);
        }
        jumpTimer = std::max(0.0f, jumpTimer - dt);

        const Vector2 coin = coinPositions[coinIndex];
        if (CheckCollisionCircles(player, playerRadius, coin, 14.0f))
        {
            // Pitch rises with each coin, then wraps. Pan follows the
            // coin's screen position: -1 left, 0 center, +1 right.
            SetSoundPitch(coinSound, 1.0f + 0.06f * static_cast<float>(score % 8));
            SetSoundPan(coinSound, (coin.x / 800.0f) * 2.0f - 1.0f);
            PlaySound(coinSound);

            ++score;
            coinIndex = (coinIndex + 1) % 5;
        }

        float jumpHeight = 0.0f;
        if (jumpTimer > 0.0f)
        {
            const float progress = 1.0f - jumpTimer / 0.45f;
            jumpHeight = 90.0f * 4.0f * progress * (1.0f - progress);
        }

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawRectangle(0, 380, 800, 70, DARKGREEN);
            DrawCircleV(coinPositions[coinIndex], 14.0f, GOLD);
            DrawEllipse(static_cast<int>(player.x), static_cast<int>(player.y + 24.0f),
                        24.0f, 7.0f, Fade(BLACK, 0.18f));
            DrawCircleV({player.x, player.y - jumpHeight}, playerRadius, MAROON);

            DrawText("WASD move   SPACE jump   M music on/off   +/- volume",
                     10, 10, 20, DARKGRAY);
            DrawText(TextFormat("Coins: %d    Volume: %.0f%%", score, masterVolume * 100.0f),
                     10, 40, 20, DARKGRAY);
            DrawText(useMusicFile ? "Music: streamed file" : "Music: generated Sound loop",
                     10, 70, 20, DARKGRAY);
            if (!IsAudioDeviceReady())
                DrawText("Audio device not ready", 10, 100, 20, RED);
        EndDrawing();
    }

    if (useMusicFile) UnloadMusicStream(music);
    if (IsSoundValid(melodyLoop)) UnloadSound(melodyLoop);
    UnloadSound(coinSound);
    UnloadSound(jumpSound);
    UnloadSound(bumpSound);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
