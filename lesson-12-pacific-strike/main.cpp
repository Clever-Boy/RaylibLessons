// Bonus Lesson 12 - Pacific Strike 1943
// Original vertical shoot-'em-up inspired by classic 1940s arcade shmups.
// No Capcom/1943 assets are used: every sprite is drawn in code and every
// sound is generated, so the game is a single self-contained source file.
// Build on macOS:
// clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib)
//   -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
// Controls: WASD/arrows or drag to move, hold SPACE/Z to fire (touch auto-fires),
// X or double-tap for a bomb, P pause, ENTER/tap to start/restart.

#include "raylib.h"
#include "kenney_sprites.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Title variants: same game, different name per build.
// GAME_VARIANT 0 = Pacific Strike 1943, 1 = The Battle of Satewada,
// 2 = The Battle at DYPATIL.
#ifndef GAME_VARIANT
#define GAME_VARIANT 0
#endif
#if GAME_VARIANT == 1
#define GAME_TITLE_LINE1 "THE BATTLE OF"
#define GAME_TITLE_LINE2 "SATEWADA"
#define GAME_WINDOW_TITLE "Cleverboy Games - The Battle of Satewada"
#elif GAME_VARIANT == 2
#define GAME_TITLE_LINE1 "THE BATTLE AT"
#define GAME_TITLE_LINE2 "DYPATIL"
#define GAME_WINDOW_TITLE "Cleverboy Games - The Battle at DYPATIL"
#else
#define GAME_TITLE_LINE1 "PACIFIC STRIKE"
#define GAME_TITLE_LINE2 "1943"
#define GAME_WINDOW_TITLE "Cleverboy Games - Pacific Strike 1943"
#endif

namespace {
constexpr int kW = 480;
constexpr int kH = 640;

struct Bullet { Vector2 pos{}; Vector2 vel{}; bool enemy = false; bool alive = true; bool rocket = false; };
struct FireHit { Vector2 pos{}; float age = 0.0f; float size = 46.0f; };
enum class EnemyKind { Fighter, Bomber, Kamikaze, Carrier };
struct Enemy {
    Vector2 pos{}; Vector2 vel{}; EnemyKind kind = EnemyKind::Fighter;
    int hp = 1; float t = 0.0f; float fireTimer = 1.0f; bool alive = true;
};
enum class PowerKind { Weapon, Shield, Bomb };
struct Power { Vector2 pos{}; PowerKind kind = PowerKind::Weapon; bool alive = true; };
struct Particle { Vector2 pos{}; Vector2 vel{}; float life = 0.0f; Color color = ORANGE; };
enum class State { Title, Playing, Paused, GameOver, Victory };

uint32_t rngState = 19430604u;
float Rand01() {
    rngState = rngState * 1664525u + 1013904223u;
    return static_cast<float>((rngState >> 8) & 0xFFFFFF) / 16777216.0f;
}
float RandRange(float lo, float hi) { return lo + (hi - lo) * Rand01(); }

Sound MakeTone(float f0, float f1, float seconds, float volume, bool noise = false) {
    const int rate = 44100;
    const int frames = static_cast<int>(rate * seconds);
    std::vector<int16_t> samples(static_cast<size_t>(frames));
    float phase = 0.0f;
    uint32_t n = 12345u;
    for (int i = 0; i < frames; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(frames);
        const float freq = f0 + (f1 - f0) * t;
        phase += 2.0f * PI * freq / static_cast<float>(rate);
        n = n * 1664525u + 1013904223u;
        const float noiseVal = static_cast<float>((n >> 16) & 0xFFFF) / 32768.0f - 1.0f;
        const float v = noise ? noiseVal : std::sin(phase);
        const float env = (1.0f - t) * std::min(1.0f, t * 40.0f);
        samples[static_cast<size_t>(i)] =
            static_cast<int16_t>(v * env * volume * 32767.0f);
    }
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(frames);
    wave.sampleRate = rate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples.data();
    return LoadSoundFromWave(wave);
}


// Ocean fragment shader: animated waves, foam sparkle, sun glint and a
// bomb/explosion flash uniform. Web uses GLSL ES 1.00, desktop GLSL 330.
#if defined(PLATFORM_WEB)
const char* kVertexShader = R"GLSL(
#version 100
attribute vec3 vertexPosition;
attribute vec2 vertexTexCoord;
attribute vec4 vertexColor;
varying vec2 fragTexCoord;
varying vec4 fragColor;
uniform mat4 mvp;
void main(){ fragTexCoord=vertexTexCoord; fragColor=vertexColor;
             gl_Position=mvp*vec4(vertexPosition,1.0); }
)GLSL";
const char* kOceanShader = R"GLSL(
#version 100
precision mediump float;
varying vec2 fragTexCoord;
varying vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
uniform float scroll;
uniform float flash;
void main(){
  vec2 uv=fragTexCoord;
  vec2 p=vec2(uv.x*7.0, uv.y*9.0 + scroll*0.012);
  float wave=sin(p.x*2.1+time*0.7)+sin(p.y*3.0-time*0.9)
            +sin((p.x+p.y)*1.7+time*0.45);
  wave=wave/3.0*0.5+0.5;
  vec3 deep=vec3(0.012,0.16,0.32);
  vec3 shallow=vec3(0.03,0.42,0.58);
  vec3 color=mix(deep,shallow,wave);
  float foam=smoothstep(0.86,0.98,wave);
  color+=vec3(0.55,0.75,0.80)*foam*0.55;
  float glint=exp(-abs(uv.x-0.72)*7.0)*pow(wave,4.0);
  color+=vec3(0.45,0.36,0.16)*glint;
  color+=vec3(0.55,0.38,0.18)*flash;
  gl_FragColor=vec4(color,1.0)*texture2D(texture0,uv)*colDiffuse*fragColor;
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
void main(){ fragTexCoord=vertexTexCoord; fragColor=vertexColor;
             gl_Position=mvp*vec4(vertexPosition,1.0); }
)GLSL";
const char* kOceanShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
uniform float scroll;
uniform float flash;
void main(){
  vec2 uv=fragTexCoord;
  vec2 p=vec2(uv.x*7.0, uv.y*9.0 + scroll*0.012);
  float wave=sin(p.x*2.1+time*0.7)+sin(p.y*3.0-time*0.9)
            +sin((p.x+p.y)*1.7+time*0.45);
  wave=wave/3.0*0.5+0.5;
  vec3 deep=vec3(0.012,0.16,0.32);
  vec3 shallow=vec3(0.03,0.42,0.58);
  vec3 color=mix(deep,shallow,wave);
  float foam=smoothstep(0.86,0.98,wave);
  color+=vec3(0.55,0.75,0.80)*foam*0.55;
  float glint=exp(-abs(uv.x-0.72)*7.0)*pow(wave,4.0);
  color+=vec3(0.45,0.36,0.16)*glint;
  color+=vec3(0.55,0.38,0.18)*flash;
  finalColor=vec4(color,1.0)*texture(texture0,uv)*colDiffuse*fragColor;
}
)GLSL";
#endif


// Fire shader for bullet impacts (and boss damage): procedural flames with
// radial falloff, driven by an age uniform. Drawn additively.
#if defined(PLATFORM_WEB)
const char* kFireShader = R"GLSL(
#version 100
precision mediump float;
varying vec2 fragTexCoord;
varying vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
uniform float age;
void main(){
  vec2 uv=fragTexCoord*2.0-1.0;
  float r=length(uv);
  float n=sin(uv.x*9.0+time*22.0)*sin(uv.y*11.0-time*27.0)
         +sin((uv.x-uv.y)*14.0+time*31.0);
  float flame=smoothstep(1.0,0.05,r+n*0.14)*(1.0-age);
  vec3 color=mix(vec3(0.65,0.08,0.0),vec3(1.0,0.45,0.05),flame);
  color=mix(color,vec3(1.0,0.9,0.45),pow(flame,3.0));
  gl_FragColor=vec4(color*flame*1.6,flame)*texture2D(texture0,fragTexCoord)*colDiffuse*fragColor;
}
)GLSL";
#else
const char* kFireShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;
uniform float age;
void main(){
  vec2 uv=fragTexCoord*2.0-1.0;
  float r=length(uv);
  float n=sin(uv.x*9.0+time*22.0)*sin(uv.y*11.0-time*27.0)
         +sin((uv.x-uv.y)*14.0+time*31.0);
  float flame=smoothstep(1.0,0.05,r+n*0.14)*(1.0-age);
  vec3 color=mix(vec3(0.65,0.08,0.0),vec3(1.0,0.45,0.05),flame);
  color=mix(color,vec3(1.0,0.9,0.45),pow(flame,3.0));
  finalColor=vec4(color*flame*1.6,flame)*texture(texture0,fragTexCoord)*colDiffuse*fragColor;
}
)GLSL";
#endif

Texture2D LoadKenneySprite(const unsigned char* data, std::size_t size) {
    Image img = LoadImageFromMemory(".png", data, static_cast<int>(size));
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    return tex;
}

// Original pixel-art sprites, painted into an Image then uploaded once as a
// Texture2D (Lesson 3/4 pattern). Palette letters: B body, W wing, D dark,
// C canopy, A accent, P propeller.
Texture2D MakePlaneTexture(Color body, Color wing, Color accent) {
    static const char* rows[] = {
        "...........PP...........",
        "..........BBBB..........",
        "..........BBBB..........",
        ".........BBBBBB.........",
        ".........BCCCCB.........",
        ".........BCCCCB.........",
        "........BBBBBBBB........",
        "..WWWWWWBBBBBBBBWWWWWW..",
        ".WWWWWWWBBBBBBBBWWWWWWW.",
        ".WWAAWW.BBBBBBBB.WWAAWW.",
        "..WWWW..BBBBBBBB..WWWW..",
        "........BBBBBBBB........",
        ".........BBBBBB.........",
        ".........BBBBBB.........",
        "......WW.BBBBBB.WW......",
        ".....WWWWBBBBBBWWWW.....",
        "....WWWW.BBBBBB.WWWW....",
        ".........BBBBBB.........",
        "..........DDDD..........",
    };
    const int cell = 3, w = 24 * cell, h = 19 * cell;
    Image img = GenImageColor(w, h, BLANK);
    for (int y = 0; y < 19; ++y)
        for (int x = 0; x < 24; ++x) {
            Color c = BLANK;
            switch (rows[y][x]) {
                case 'B': c = body; break;
                case 'W': c = wing; break;
                case 'A': c = accent; break;
                case 'C': c = Color{120, 205, 245, 255}; break;
                case 'D': c = Color{35, 40, 48, 255}; break;
                case 'P': c = Color{220, 220, 220, 255}; break;
                default: break;
            }
            if (c.a > 0) ImageDrawRectangle(&img, x*cell, y*cell, cell, cell, c);
        }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    return tex;
}

Texture2D MakeCarrierTexture() {
    // Detailed top-down carrier, painted at 2x and drawn large so the boss
    // reads clearly: hull, angled flight deck, island tower, turrets.
    Image img = GenImageColor(360, 190, BLANK);
    const Color hull{44, 54, 66, 255}, hullEdge{24, 30, 40, 255};
    const Color deck{104, 112, 118, 255}, deckDark{82, 90, 98, 255};
    const Color stripe{240, 238, 220, 255}, yellow{250, 205, 70, 255};
    const Color red{178, 52, 44, 255}, steel{58, 66, 76, 255};
    // Hull with pointed bow (right) and square stern (left), dark outline.
    ImageDrawTriangle(&img, {300, 28}, {356, 95}, {300, 162}, hullEdge);
    ImageDrawRectangle(&img, 14, 28, 292, 134, hullEdge);
    ImageDrawTriangle(&img, {298, 36}, {346, 95}, {298, 154}, hull);
    ImageDrawRectangle(&img, 22, 36, 282, 118, hull);
    // Flight deck.
    ImageDrawTriangle(&img, {292, 46}, {334, 95}, {292, 144}, deckDark);
    ImageDrawRectangle(&img, 34, 46, 264, 98, deck);
    for (int x = 48; x < 292; x += 26)  // deck panel seams
        ImageDrawLineEx(&img, {static_cast<float>(x), 48}, {static_cast<float>(x), 142}, 2,
                        Fade(deckDark, 0.7f));
    // Runway centerline + edge stripes + landing threshold.
    for (int x = 44; x < 300; x += 34)
        ImageDrawRectangle(&img, x, 91, 20, 7, stripe);
    ImageDrawRectangle(&img, 38, 52, 262, 5, yellow);
    ImageDrawRectangle(&img, 38, 133, 262, 5, yellow);
    for (int i = 0; i < 5; ++i)
        ImageDrawRectangle(&img, 44 + i * 12, 66, 7, 58, stripe);
    // Red/white bow warning chevrons.
    for (int i = 0; i < 4; ++i) {
        ImageDrawLineEx(&img, {300.0f + i * 9, 62.0f + i * 7},
                        {318.0f + i * 6, 95}, 5, i % 2 ? stripe : red);
        ImageDrawLineEx(&img, {300.0f + i * 9, 128.0f - i * 7},
                        {318.0f + i * 6, 95}, 5, i % 2 ? stripe : red);
    }
    // Island tower (starboard side) with bridge windows and mast.
    ImageDrawRectangle(&img, 196, 52, 58, 34, steel);
    ImageDrawRectangle(&img, 204, 58, 42, 12, Color{120, 205, 245, 255});
    ImageDrawRectangle(&img, 204, 74, 42, 6, hullEdge);
    ImageDrawLineEx(&img, {225, 52}, {225, 24}, 4, hullEdge);
    ImageDrawCircle(&img, 225, 22, 6, red);
    ImageDrawLineEx(&img, {206, 34}, {244, 34}, 3, hullEdge);
    // Two gun turrets with barrels, AA mounts, deck crates and life rings.
    for (int cx : {78, 168}) {
        ImageDrawCircle(&img, cx, 118, 20, steel);
        ImageDrawCircle(&img, cx, 118, 13, Color{76, 86, 98, 255});
        ImageDrawLineEx(&img, {static_cast<float>(cx - 6), 124},
                        {static_cast<float>(cx - 22), 152}, 6, hullEdge);
        ImageDrawLineEx(&img, {static_cast<float>(cx + 6), 124},
                        {static_cast<float>(cx + 14), 154}, 6, hullEdge);
        ImageDrawCircle(&img, cx, 118, 5, red);
    }
    for (int i = 0; i < 6; ++i) {
        ImageDrawCircle(&img, 52 + i * 44, 40, 7, steel);
        ImageDrawCircle(&img, 52 + i * 44, 150, 7, steel);
    }
    for (int i = 0; i < 4; ++i)
        ImageDrawRectangle(&img, 118 + i * 22, 56, 16, 14,
                           i % 2 ? Color{150, 118, 72, 255} : Color{120, 96, 58, 255});
    ImageDrawCircleLines(&img, 282, 66, 9, stripe);
    ImageDrawCircleLines(&img, 282, 124, 9, stripe);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}

void DrawSprite(Texture2D tex, Vector2 center, float width, bool flip, float rotation) {
    const float height = width * static_cast<float>(tex.height) / static_cast<float>(tex.width);
    Rectangle source{0, 0, static_cast<float>(tex.width),
                     flip ? -static_cast<float>(tex.height) : static_cast<float>(tex.height)};
    Rectangle dest{center.x, center.y, width, height};
    DrawTexturePro(tex, source, dest, {width/2, height/2}, rotation, WHITE);
}

void DrawPlane(Vector2 p, float scale, Color body, Color wing, bool flip, float bank) {
    const float d = flip ? -1.0f : 1.0f;
    const float b = bank * scale;
    // Wings, tail, fuselage, canopy, propeller: original polygon art.
    DrawTriangle({p.x - 30*scale, p.y + 8*d*scale + b}, {p.x + 30*scale, p.y + 8*d*scale - b},
                 {p.x, p.y - 2*d*scale}, wing);
    DrawTriangle({p.x - 14*scale, p.y + 20*d*scale}, {p.x + 14*scale, p.y + 20*d*scale},
                 {p.x, p.y + 12*d*scale}, wing);
    DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y), 8*scale, 24*scale, body);
    DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y - 4*d*scale), 4.5f*scale, 10*scale,
                Color{70, 160, 220, 255});
    DrawCircleV({p.x - 18*scale, p.y + 6*d*scale}, 4*scale, body);
    DrawCircleV({p.x + 18*scale, p.y + 6*d*scale}, 4*scale, body);
    const float prop = std::sin(static_cast<float>(GetTime()) * 70.0f) * 14.0f * scale;
    DrawLineEx({p.x - 14*scale, p.y - 24*d*scale}, {p.x + 14*scale, p.y - 24*d*scale},
               2.5f*scale, Fade(WHITE, 0.55f));
    DrawCircleV({p.x + prop*0.2f, p.y - 24*d*scale}, 2.5f*scale, DARKGRAY);
}

void DrawCarrier(Vector2 p, float hpFrac) {
    DrawRectangleRounded({p.x - 105, p.y - 42, 210, 84}, 0.25f, 8, Color{72, 82, 92, 255});
    DrawRectangleRounded({p.x - 88, p.y - 30, 176, 60}, 0.2f, 8, Color{96, 104, 112, 255});
    for (int i = -3; i <= 3; ++i)
        DrawRectangle(static_cast<int>(p.x + i*24 - 2), static_cast<int>(p.y - 28), 4, 56,
                      Fade(WHITE, 0.35f));
    DrawRectangle(static_cast<int>(p.x + 58), static_cast<int>(p.y - 24), 28, 48,
                  Color{58, 66, 76, 255});
    DrawCircleV({p.x - 70, p.y}, 12, Color{150, 60, 50, 255});
    DrawCircleV({p.x + 20, p.y}, 12, Color{150, 60, 50, 255});
    DrawRectangle(static_cast<int>(p.x - 90), static_cast<int>(p.y - 58), 180, 8, Fade(BLACK, 0.5f));
    DrawRectangle(static_cast<int>(p.x - 90), static_cast<int>(p.y - 58),
                  static_cast<int>(180 * std::clamp(hpFrac, 0.0f, 1.0f)), 8, RED);
}
}  // namespace

int main() {
    InitWindow(kW, kH, GAME_WINDOW_TITLE);
    InitAudioDevice();
    SetTargetFPS(60);

    Sound shoot = MakeTone(880, 420, 0.07f, 0.18f);
    Sound boom = MakeTone(120, 35, 0.45f, 0.55f, true);
    Sound hit = MakeTone(220, 90, 0.18f, 0.4f, true);
    Sound powerSnd = MakeTone(523, 1046, 0.22f, 0.3f);
    Sound bombSnd = MakeTone(90, 28, 0.8f, 0.7f, true);

    Shader ocean = LoadShaderFromMemory(kVertexShader, kOceanShader);
    const int locTime = GetShaderLocation(ocean, "time");
    const int locScroll = GetShaderLocation(ocean, "scroll");
    const int locFlash = GetShaderLocation(ocean, "flash");
    Image whiteImg = GenImageColor(1, 1, WHITE);
    Texture2D whiteTex = LoadTextureFromImage(whiteImg);
    UnloadImage(whiteImg);
    // Kenney Pixel Shmup sprites (CC0), embedded from assets/.
    Texture2D playerSprite = LoadKenneySprite(kenney::ship_player, kenney::ship_player_size);
    Texture2D fighterSprite = LoadKenneySprite(kenney::ship_green, kenney::ship_green_size);
    Texture2D kamikazeSprite = LoadKenneySprite(kenney::ship_red, kenney::ship_red_size);
    Texture2D bomberSprite = LoadKenneySprite(kenney::ship_yellow, kenney::ship_yellow_size);
    Texture2D rocketSprite = LoadKenneySprite(kenney::rocket, kenney::rocket_size);
    Texture2D enemyRocketSprite = LoadKenneySprite(kenney::rocket_red, kenney::rocket_red_size);
    Texture2D bulletSprite = LoadKenneySprite(kenney::bullet, kenney::bullet_size);
    Texture2D islandGreen = LoadKenneySprite(kenney::island_green, kenney::island_green_size);
    Texture2D islandBrown = LoadKenneySprite(kenney::island_brown, kenney::island_brown_size);
    Shader fire = LoadShaderFromMemory(kVertexShader, kFireShader);
    const int locFireTime = GetShaderLocation(fire, "time");
    const int locFireAge = GetShaderLocation(fire, "age");
    std::vector<FireHit> fireHits;
    float rocketTimer = 0.0f;
    Texture2D carrierSprite = MakeCarrierTexture();
    float bossWarning = 0.0f, bossBurstTimer = 2.0f, bossSpiral = 0.0f;
    float victoryTimer = -1.0f, totalTime = 0.0f;
    int kills = 0;

    State state = State::Title;
    Vector2 player{240, 540};
    std::vector<Bullet> bullets;
    std::vector<Enemy> enemies;
    std::vector<Power> powers;
    std::vector<Particle> particles;
    int score = 0, lives = 3, bombs = 2, weapon = 1;
    float elapsed = 0, spawnTimer = 0, fireTimer = 0, invuln = 0, shield = 0;
    float scroll = 0, shake = 0, bombFlash = 0, lastTap = -10;
    bool touchWasDown = false, carrierSpawned = false;

    auto explode = [&](Vector2 p, int count, Color c) {
        for (int i = 0; i < count; ++i) {
            const float a = RandRange(0, 2*PI), sp = RandRange(40, 260);
            particles.push_back({{p.x, p.y}, {std::cos(a)*sp, std::sin(a)*sp},
                                 RandRange(0.3f, 0.9f), c});
        }
    };
    auto reset = [&]() {
        player = {240, 540}; bullets.clear(); enemies.clear(); powers.clear(); particles.clear();
        score = 0; lives = 3; bombs = 2; weapon = 1; elapsed = 0; spawnTimer = 0.5f;
        invuln = 1.0f; shield = 0; carrierSpawned = false; rngState = 19430604u;
        victoryTimer = -1.0f; totalTime = 0.0f; kills = 0; bossWarning = 0.0f;
        state = State::Playing;
    };

    while (!WindowShouldClose()) {
        const float dt = std::min(GetFrameTime(), 1.0f/30.0f);
        const bool touchDown = GetTouchPointCount() > 0;
        const bool touchPressed = touchDown && !touchWasDown;
        touchWasDown = touchDown;
        const float now = static_cast<float>(GetTime());
        const bool doubleTap = touchPressed && (now - lastTap < 0.35f);
        if (touchPressed) lastTap = now;

        if ((state == State::Title || state == State::GameOver || state == State::Victory) &&
            (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || touchPressed)) reset();
        if (IsKeyPressed(KEY_P) && state == State::Playing) state = State::Paused;
        else if (IsKeyPressed(KEY_P) && state == State::Paused) state = State::Playing;

        if (state == State::Playing) {
            elapsed += dt; totalTime += dt; scroll += dt * 95.0f;
            if (victoryTimer > 0.0f) { victoryTimer -= dt;
                if (victoryTimer <= 0.0f) state = State::Victory; }
            invuln = std::max(0.0f, invuln - dt);
            shield = std::max(0.0f, shield - dt);
            shake = std::max(0.0f, shake - dt * 2.0f);
            bombFlash = std::max(0.0f, bombFlash - dt * 1.6f);

            Vector2 move{0, 0};
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move.x -= 1;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1;
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move.y -= 1;
            if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move.y += 1;
            player.x += move.x * 300.0f * dt;
            player.y += move.y * 300.0f * dt;
            if (touchDown) {
                Vector2 tp = GetTouchPosition(0);
                player.x += (tp.x - player.x) * std::min(1.0f, dt * 14.0f);
                player.y += ((tp.y - 70.0f) - player.y) * std::min(1.0f, dt * 14.0f);
            }
            player.x = std::clamp(player.x, 28.0f, kW - 28.0f);
            player.y = std::clamp(player.y, 90.0f, kH - 36.0f);

            rocketTimer -= dt;
            if (weapon >= 2 && rocketTimer <= 0.0f &&
                (IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z) || touchDown)) {
                rocketTimer = 0.55f;
                bullets.push_back({{player.x - 22, player.y - 6}, {-70, -330}, false, true, true});
                bullets.push_back({{player.x + 22, player.y - 6}, {70, -330}, false, true, true});
            }
            const bool firing = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z) || touchDown ||
                                IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            fireTimer -= dt;
            if (firing && fireTimer <= 0.0f) {
                fireTimer = 0.13f;
                bullets.push_back({{player.x, player.y - 26}, {0, -560}, false, true});
                if (weapon >= 2) {
                    bullets.push_back({{player.x - 16, player.y - 12}, {-45, -540}, false, true});
                    bullets.push_back({{player.x + 16, player.y - 12}, {45, -540}, false, true});
                }
                if (weapon >= 3) {
                    bullets.push_back({{player.x - 26, player.y - 4}, {-130, -500}, false, true});
                    bullets.push_back({{player.x + 26, player.y - 4}, {130, -500}, false, true});
                }
                PlaySound(shoot);
            }

            if ((IsKeyPressed(KEY_X) || doubleTap) && bombs > 0) {
                --bombs; bombFlash = 1.0f; shake = 0.7f; PlaySound(bombSnd);
                for (Bullet& b : bullets) if (b.enemy) b.alive = false;
                for (Enemy& e : enemies) {
                    e.hp -= (e.kind == EnemyKind::Carrier ? 18 : 6);
                    explode(e.pos, 12, ORANGE);
                }
            }

            spawnTimer -= dt;
            if (elapsed > 56.0f && elapsed <= 60.0f && !carrierSpawned) bossWarning = 1.0f;
            const bool bossTime = elapsed > 60.0f && !carrierSpawned;
            if (bossTime) {
                carrierSpawned = true;
                bossWarning = 0.0f; bossBurstTimer = 2.2f;
                enemies.push_back({{240, -70}, {0, 34}, EnemyKind::Carrier, 160, 0, 0.6f, true});
            } else if (spawnTimer <= 0.0f && !carrierSpawned && victoryTimer < 0.0f) {
                spawnTimer = std::max(0.42f, 1.05f - elapsed * 0.008f);
                const float roll = Rand01();
                Enemy e; e.pos = {RandRange(45, kW - 45), -35}; e.t = RandRange(0, 6);
                if (roll < 0.62f) { e.kind = EnemyKind::Fighter; e.hp = 1; e.vel = {0, RandRange(105, 150)}; }
                else if (roll < 0.84f) { e.kind = EnemyKind::Kamikaze; e.hp = 1; e.vel = {0, 80}; }
                else { e.kind = EnemyKind::Bomber; e.hp = 7; e.vel = {0, 55}; }
                e.fireTimer = RandRange(0.7f, 1.8f);
                enemies.push_back(e);
                if (Rand01() < 0.35f) {  // wingman pair, a 1943-style formation
                    Enemy w = e; w.pos.x = std::clamp(e.pos.x + 58, 40.0f, kW - 40.0f);
                    enemies.push_back(w);
                }
            }

            for (Enemy& e : enemies) {
                e.t += dt;
                if (e.kind == EnemyKind::Fighter) {
                    e.pos.x += std::sin(e.t * 2.4f) * 55.0f * dt;
                    e.pos.y += e.vel.y * dt;
                } else if (e.kind == EnemyKind::Kamikaze) {
                    Vector2 d{player.x - e.pos.x, player.y - e.pos.y};
                    const float len = std::max(1.0f, std::sqrt(d.x*d.x + d.y*d.y));
                    const float sp = e.pos.y > 120 ? 175.0f : 95.0f;
                    e.pos.x += d.x / len * sp * dt;
                    e.pos.y += std::max(55.0f, d.y / len * sp) * dt;
                } else if (e.kind == EnemyKind::Bomber) {
                    e.pos.y += e.vel.y * dt;
                } else {  // Carrier parks near the top and strafes slowly.
                    if (e.pos.y < 168) e.pos.y += e.vel.y * dt;
                    e.pos.x = 240 + std::sin(e.t * 0.45f) * 85.0f;
                }
                e.fireTimer -= dt;
                const float fireEvery = e.kind == EnemyKind::Carrier ? 0.55f :
                                        e.kind == EnemyKind::Bomber ? 1.25f : 1.9f;
                if (e.fireTimer <= 0.0f && e.pos.y > 20 && e.pos.y < player.y - 60) {
                    e.fireTimer = fireEvery * RandRange(0.8f, 1.25f);
                    Vector2 from = e.pos;
                    if (e.kind == EnemyKind::Carrier) from.x += (Rand01() < 0.5f ? -70 : 20);
                    Vector2 d{player.x - from.x, player.y - from.y};
                    const float len = std::max(1.0f, std::sqrt(d.x*d.x + d.y*d.y));
                    const float sp = 205.0f + elapsed * 0.5f;
                    bullets.push_back({from, {d.x/len*sp, d.y/len*sp}, true, true});
                    if (e.kind == EnemyKind::Carrier)
                        bullets.push_back({from, {d.x/len*sp - 55, d.y/len*sp}, true, true});
                    if ((e.kind == EnemyKind::Carrier || e.kind == EnemyKind::Bomber) &&
                        Rand01() < 0.45f)
                        bullets.push_back({{e.pos.x - 40, e.pos.y + 18}, {-60, 150}, true, true, true});
                }
                if (e.kind == EnemyKind::Carrier && e.pos.y >= 160) {
                    bossBurstTimer -= dt;
                    if (e.hp < 107 && bossBurstTimer <= 0.0f) {
                        bossBurstTimer = e.hp < 54 ? 1.5f : 2.3f;
                        const int shots = e.hp < 54 ? 18 : 12;
                        for (int i = 0; i < shots; ++i) {
                            const float a = bossSpiral + i * 2.0f * PI / shots;
                            bullets.push_back({e.pos, {std::cos(a)*150.0f,
                                                       std::sin(a)*150.0f + 55.0f}, true, true});
                        }
                        bossSpiral += 0.45f;
                        PlaySound(hit);
                    }
                }
                if (e.pos.y > kH + 70) e.alive = false;
            }

            for (Bullet& b : bullets) {
                if (b.rocket) {  // gentle homing: rockets curve toward their target
                    Vector2 target = player;
                    if (!b.enemy) {
                        float best = 1e9f;
                        for (const Enemy& e : enemies) {
                            const float dx = e.pos.x - b.pos.x, dy = e.pos.y - b.pos.y;
                            const float d2 = dx*dx + dy*dy;
                            if (d2 < best) { best = d2; target = e.pos; }
                        }
                    }
                    Vector2 d{target.x - b.pos.x, target.y - b.pos.y};
                    const float len = std::max(1.0f, std::sqrt(d.x*d.x + d.y*d.y));
                    const float turn = b.enemy ? 260.0f : 420.0f;
                    b.vel.x += d.x / len * turn * dt;
                    b.vel.y += d.y / len * turn * dt;
                    const float sp = std::sqrt(b.vel.x*b.vel.x + b.vel.y*b.vel.y);
                    const float cap = b.enemy ? 265.0f : 430.0f;
                    if (sp > cap) { b.vel.x *= cap/sp; b.vel.y *= cap/sp; }
                    if (Rand01() < 0.7f)
                        particles.push_back({b.pos, {RandRange(-18,18), RandRange(25,70)},
                                             0.32f, Color{255, 150, 60, 255}});
                }
                b.pos.x += b.vel.x * dt; b.pos.y += b.vel.y * dt;
                if (b.pos.y < -30 || b.pos.y > kH + 30 || b.pos.x < -30 || b.pos.x > kW + 30)
                    b.alive = false;
            }
            for (Bullet& b : bullets) {
                if (!b.alive || b.enemy) continue;
                for (Enemy& e : enemies) {
                    if (!e.alive) continue;
                    const float r = e.kind == EnemyKind::Carrier ? 128.0f :
                                    e.kind == EnemyKind::Bomber ? 34.0f : 22.0f;
                    const float dx = b.pos.x - e.pos.x, dy = b.pos.y - e.pos.y;
                    if (dx*dx + dy*dy < r*r) {
                        b.alive = false; e.hp -= b.rocket ? 3 : 1;
                        fireHits.push_back({b.pos, 0.0f,
                                            e.kind == EnemyKind::Carrier ? 74.0f : 46.0f});
                        explode(b.pos, 3, YELLOW);
                        break;
                    }
                }
            }
            for (Enemy& e : enemies) {
                if (e.alive && e.hp <= 0) {
                    e.alive = false; ++kills;
                    score += e.kind == EnemyKind::Carrier ? 5000 :
                             e.kind == EnemyKind::Bomber ? 500 : 100;
                    explode(e.pos, e.kind == EnemyKind::Carrier ? 90 : 22, ORANGE);
                    shake = std::max(shake, e.kind == EnemyKind::Carrier ? 0.9f : 0.25f);
                    PlaySound(boom);
                    if (Rand01() < 0.16f || e.kind == EnemyKind::Bomber) {
                        const float r = Rand01();
                        powers.push_back({e.pos, r < 0.5f ? PowerKind::Weapon :
                                                 r < 0.8f ? PowerKind::Shield : PowerKind::Bomb, true});
                    }
                    if (e.kind == EnemyKind::Carrier) {
                        // Mission complete: big explosion, then victory screen.
                        victoryTimer = 2.6f; bombFlash = 1.0f;
                        for (Bullet& b : bullets) if (b.enemy) b.alive = false;
                        fireHits.push_back({e.pos, 0.0f, 260.0f});
                        fireHits.push_back({{e.pos.x - 90, e.pos.y}, 0.0f, 170.0f});
                        fireHits.push_back({{e.pos.x + 90, e.pos.y}, 0.0f, 170.0f});
                    }
                }
            }

            bool hurt = false;
            if (invuln <= 0.0f) {
                for (Bullet& b : bullets) {
                    if (!b.alive || !b.enemy) continue;
                    const float dx = b.pos.x - player.x, dy = b.pos.y - player.y;
                    if (dx*dx + dy*dy < 13*13) { b.alive = false; hurt = true;
                        fireHits.push_back({b.pos, 0.0f, 56.0f}); }
                }
                for (Enemy& e : enemies) {
                    if (!e.alive || e.kind == EnemyKind::Carrier) continue;
                    const float dx = e.pos.x - player.x, dy = e.pos.y - player.y;
                    if (dx*dx + dy*dy < 34*34) { e.alive = false; explode(e.pos, 20, RED); hurt = true; }
                }
            }
            if (hurt) {
                if (shield > 0) { shield = 0; invuln = 1.2f; PlaySound(hit); }
                else {
                    --lives; weapon = std::max(1, weapon - 1); invuln = 2.0f; shake = 0.8f;
                    explode(player, 34, RED); PlaySound(hit);
                    if (lives <= 0) state = State::GameOver;
                }
            }

            for (Power& p : powers) {
                p.pos.y += 105.0f * dt;
                const float dx = p.pos.x - player.x, dy = p.pos.y - player.y;
                if (dx*dx + dy*dy < 34*34) {
                    p.alive = false; score += 250; PlaySound(powerSnd);
                    if (p.kind == PowerKind::Weapon) weapon = std::min(3, weapon + 1);
                    if (p.kind == PowerKind::Shield) shield = 8.0f;
                    if (p.kind == PowerKind::Bomb) bombs = std::min(5, bombs + 1);
                }
                if (p.pos.y > kH + 30) p.alive = false;
            }
            for (FireHit& f : fireHits) f.age += dt * 2.6f;
            fireHits.erase(std::remove_if(fireHits.begin(), fireHits.end(),
                [](const FireHit& f){ return f.age >= 1.0f; }), fireHits.end());
            for (Particle& p : particles) {
                p.life -= dt; p.pos.x += p.vel.x * dt; p.pos.y += p.vel.y * dt;
                p.vel.y += 160.0f * dt;
            }
            bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                [](const Bullet& b){ return !b.alive; }), bullets.end());
            enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                [](const Enemy& e){ return !e.alive; }), enemies.end());
            powers.erase(std::remove_if(powers.begin(), powers.end(),
                [](const Power& p){ return !p.alive; }), powers.end());
            particles.erase(std::remove_if(particles.begin(), particles.end(),
                [](const Particle& p){ return p.life <= 0; }), particles.end());
        }

        BeginDrawing();
        const float sx = shake > 0 ? RandRange(-7, 7) * shake : 0;
        const float sy = shake > 0 ? RandRange(-7, 7) * shake : 0;
        // Scrolling Pacific painted by the ocean fragment shader.
        ClearBackground(Color{8, 62, 105, 255});
        {
            const float t = static_cast<float>(GetTime());
            SetShaderValue(ocean, locTime, &t, SHADER_UNIFORM_FLOAT);
            SetShaderValue(ocean, locScroll, &scroll, SHADER_UNIFORM_FLOAT);
            SetShaderValue(ocean, locFlash, &bombFlash, SHADER_UNIFORM_FLOAT);
            BeginShaderMode(ocean);
            DrawTexturePro(whiteTex, {0, 0, 1, 1}, {0, 0, kW, kH}, {0, 0}, 0, WHITE);
            EndShaderMode();
        }
        for (int i = 0; i < 4; ++i) {
            const float x = 70.0f + static_cast<float>((i * 173) % 340);
            const float y = std::fmod(static_cast<float>(i * 260) + scroll * 0.72f,
                                      static_cast<float>(kH + 220)) - 110;
            DrawSprite(i % 2 == 0 ? islandGreen : islandBrown,
                       {x + sx, y + sy}, 150.0f, false, 0);
        }

        for (const Power& p : powers) {
            const Color c = p.kind == PowerKind::Weapon ? GOLD :
                            p.kind == PowerKind::Shield ? SKYBLUE : RED;
            DrawCircleV({p.pos.x + sx, p.pos.y + sy}, 15, Fade(BLACK, 0.45f));
            DrawCircleLines(static_cast<int>(p.pos.x + sx), static_cast<int>(p.pos.y + sy), 15, c);
            const char* label = p.kind == PowerKind::Weapon ? "P" :
                                p.kind == PowerKind::Shield ? "S" : "B";
            DrawText(label, static_cast<int>(p.pos.x + sx - 6), static_cast<int>(p.pos.y + sy - 10),
                     20, c);
        }
        for (const Enemy& e : enemies) {
            Vector2 p{e.pos.x + sx, e.pos.y + sy};
            if (e.kind == EnemyKind::Carrier) {
                DrawEllipse(static_cast<int>(p.x + 8), static_cast<int>(p.y + 14), 168, 74,
                            Fade(BLACK, 0.30f));
                for (int i = 0; i < 5; ++i)  // foam wake trailing the hull
                    DrawLineEx({p.x - 150 - i * 16, p.y - 46 + i * 6},
                               {p.x - 196 - i * 22, p.y - 62 + i * 10}, 3,
                               Fade(WHITE, 0.35f - i * 0.05f));
                DrawSprite(carrierSprite, p, 336.0f, false, 0);
                DrawSprite(kamikazeSprite, {p.x - 104, p.y - 26}, 34.0f, false, 90);
                DrawSprite(fighterSprite, {p.x - 62, p.y + 30}, 34.0f, false, 90);
                DrawText("CV-43", static_cast<int>(p.x + 96), static_cast<int>(p.y - 34),
                         22, Fade(WHITE, 0.9f));
                DrawRectangle(static_cast<int>(p.x - 130), static_cast<int>(p.y - 96), 260, 11,
                              Fade(BLACK, 0.55f));
                DrawRectangle(static_cast<int>(p.x - 130), static_cast<int>(p.y - 96),
                              static_cast<int>(260 * std::clamp(e.hp / 160.0f, 0.0f, 1.0f)), 11,
                              e.hp < 54 ? RED : ORANGE);
                DrawText("BOSS - ENEMY CARRIER CV-43", static_cast<int>(p.x - 118),
                         static_cast<int>(p.y - 120), 19, GOLD);
            }
            else if (e.kind == EnemyKind::Bomber)
                DrawSprite(bomberSprite, p, 104.0f, true, 0);
            else if (e.kind == EnemyKind::Kamikaze)
                DrawSprite(kamikazeSprite, p, 62.0f, true, std::sin(e.t * 9.0f) * 7.0f);
            else
                DrawSprite(fighterSprite, p, 70.0f, true, std::sin(e.t * 2.4f) * 8.0f);
        }
        if (state != State::Title && !(invuln > 0 && std::fmod(now * 12.0f, 2.0f) < 1.0f)) {
            if (weapon >= 2) {  // wingmen at weapon level 2+
                DrawSprite(playerSprite, {player.x - 44 + sx, player.y + 24 + sy}, 46.0f, false, 0);
                DrawSprite(playerSprite, {player.x + 44 + sx, player.y + 24 + sy}, 46.0f, false, 0);
            }
            DrawSprite(playerSprite, {player.x + sx, player.y + sy}, 72.0f, false,
                       (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) ? -9.0f :
                       (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) ? 9.0f : 0.0f);
            if (shield > 0)
                DrawCircleLines(static_cast<int>(player.x + sx), static_cast<int>(player.y + sy),
                                36, Fade(SKYBLUE, 0.75f));
        }
        for (const Bullet& b : bullets) {
            const float ang = std::atan2(b.vel.y, b.vel.x) * RAD2DEG + 90.0f;
            if (b.rocket)
                DrawSprite(b.enemy ? enemyRocketSprite : rocketSprite,
                           {b.pos.x + sx, b.pos.y + sy}, 26.0f, false, ang);
            else if (b.enemy)
                DrawCircleV({b.pos.x + sx, b.pos.y + sy}, 4.5f, Color{255, 92, 72, 255});
            else
                DrawSprite(bulletSprite, {b.pos.x + sx, b.pos.y + sy}, 13.0f, false, ang);
        }
        // Fire-shader impacts, additive so flames glow over sprites/boss.
        {
            const float t = static_cast<float>(GetTime());
            SetShaderValue(fire, locFireTime, &t, SHADER_UNIFORM_FLOAT);
            BeginBlendMode(BLEND_ADDITIVE);
            BeginShaderMode(fire);
            for (const FireHit& f : fireHits) {
                SetShaderValue(fire, locFireAge, &f.age, SHADER_UNIFORM_FLOAT);
                DrawTexturePro(whiteTex, {0, 0, 1, 1},
                               {f.pos.x + sx, f.pos.y + sy, f.size, f.size},
                               {f.size/2, f.size/2}, 0, WHITE);
            }
            // Boss burns continuously once badly damaged.
            for (const Enemy& e : enemies)
                if (e.kind == EnemyKind::Carrier && e.hp < 80) {
                    const float age = 0.25f + 0.2f * std::sin(t * 7.0f);
                    SetShaderValue(fire, locFireAge, &age, SHADER_UNIFORM_FLOAT);
                    DrawTexturePro(whiteTex, {0, 0, 1, 1},
                                   {e.pos.x - 52 + sx, e.pos.y + sy, 92, 92},
                                   {46, 46}, 0, WHITE);
                    DrawTexturePro(whiteTex, {0, 0, 1, 1},
                                   {e.pos.x + 34 + sx, e.pos.y - 8 + sy, 70, 70},
                                   {35, 35}, 0, WHITE);
                }
            EndShaderMode();
            EndBlendMode();
        }
        for (const Particle& p : particles)
            DrawCircleV({p.pos.x + sx, p.pos.y + sy}, 3.0f, Fade(p.color, std::min(1.0f, p.life)));
        if (bombFlash > 0)
            DrawRectangle(0, 0, kW, kH, Fade(WHITE, bombFlash * 0.55f));

        // HUD + Cleverboy Games banner.
        DrawRectangle(0, 0, kW, 54, Fade(BLACK, 0.42f));
        DrawText("CLEVERBOY GAMES", 132, 6, 20, GOLD);
        DrawText(TextFormat("SCORE %d", score), 14, 30, 18, WHITE);
        DrawText(TextFormat("LIVES %d  BOMBS %d", lives, bombs), 300, 30, 18, WHITE);
        if (state == State::Playing && !carrierSpawned && victoryTimer < 0)
            DrawText(TextFormat("Carrier in %ds", std::max(0, 60 - static_cast<int>(elapsed))),
                     178, 30, 16, SKYBLUE);

        if (bossWarning > 0 && state == State::Playing &&
            std::fmod(now * 3.0f, 2.0f) < 1.4f) {
            DrawRectangle(0, 250, kW, 64, Fade(RED, 0.75f));
            DrawText("WARNING", 168, 258, 34, WHITE);
            DrawText("Enemy carrier approaching!", 112, 292, 19, YELLOW);
        }
        if (state == State::Title) {
            DrawRectangle(0, 120, kW, 330, Fade(BLACK, 0.38f));
            DrawText(GAME_TITLE_LINE1, (kW - MeasureText(GAME_TITLE_LINE1, 40)) / 2, 168, 40, GOLD);
            DrawText(GAME_TITLE_LINE2, (kW - MeasureText(GAME_TITLE_LINE2, 52)) / 2, 218, 52, WHITE);
            DrawText("Drag / WASD to fly - auto-fire on touch", 58, 300, 19, WHITE);
            DrawText("SPACE fire    X / double-tap bomb", 92, 330, 19, WHITE);
            DrawText("Sink the boss carrier at 60s to win!", 76, 360, 19, SKYBLUE);
            DrawText("Tap or press ENTER to start", 108, 402, 21, YELLOW);
        } else if (state == State::Paused) {
            DrawRectangle(0, 0, kW, kH, Fade(BLACK, 0.5f));
            DrawText("PAUSED", 178, 290, 40, WHITE);
        } else if (state == State::Victory) {
            DrawRectangle(0, 150, kW, 330, Fade(BLACK, 0.58f));
            DrawText("VICTORY!", 132, 185, 52, GOLD);
            DrawText("Enemy carrier CV-43 sunk.", 104, 252, 23, WHITE);
            DrawText(TextFormat("Final score  %d", score), 132, 300, 24, YELLOW);
            DrawText(TextFormat("Planes down  %d", kills), 142, 336, 22, WHITE);
            DrawText(TextFormat("Mission time  %d:%02d",
                                static_cast<int>(totalTime) / 60,
                                static_cast<int>(totalTime) % 60), 132, 370, 22, WHITE);
            DrawText("Tap or press ENTER to fly again", 82, 424, 21, SKYBLUE);
        } else if (state == State::GameOver) {
            DrawRectangle(0, 180, kW, 250, Fade(BLACK, 0.55f));
            DrawText("GAME OVER", 128, 230, 44, RED);
            DrawText(TextFormat("Final score %d", score), 150, 296, 24, WHITE);
            DrawText("Tap or press ENTER to fly again", 82, 348, 21, YELLOW);
        }
        EndDrawing();
    }

    UnloadTexture(playerSprite); UnloadTexture(fighterSprite);
    UnloadTexture(kamikazeSprite); UnloadTexture(bomberSprite);
    UnloadTexture(carrierSprite); UnloadTexture(whiteTex);
    UnloadTexture(rocketSprite); UnloadTexture(enemyRocketSprite);
    UnloadTexture(bulletSprite); UnloadTexture(islandGreen); UnloadTexture(islandBrown);
    UnloadShader(fire);
    UnloadShader(ocean);
    UnloadSound(shoot); UnloadSound(boom); UnloadSound(hit);
    UnloadSound(powerSnd); UnloadSound(bombSnd);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
