# Bonus Lesson 12 - Pacific Strike 1943

An original vertical shoot-'em-up in the spirit of classic 1940s arcade
shmups such as *1943: The Battle of Midway*: scrolling Pacific ocean and
islands, fighter formations, kamikazes, bombers, power-ups (P weapon /
S shield / B bomb), wingmen at higher weapon levels, and a three-phase
carrier boss (warning banner at ~56s, aimed turrets, radial bullet bursts
under 2/3 HP, faster spiral bursts under 1/3 HP).

## Assets and licensing

No Capcom or *1943* assets are used - those are not freely licensed.
Sprites are from Kenney's *Pixel Shmup* pack (CC0 1.0 - free for any
project including commercial, attribution appreciated but not required):
player/enemy ships, island terrain, rockets and bullets. They are embedded
as byte arrays in `kenney_sprites.h` (license in
`assets/KENNEY_LICENSE.txt`) so the single-file web build needs no asset
requests: https://kenney-assets.itch.io/pixel-shmup

The scrolling ocean is a GLSL fragment shader (waves, foam, sun glint,
bomb flash) and bullet impacts - including hits on the boss, which burns
continuously once badly damaged - use an additive procedural fire shader.
Both are GLSL 330 on desktop / ES 1.00 on web. Sounds are generated.
Homing rockets: yours at weapon level 2+, enemy rockets from bombers and
the carrier.

## Controls

- WASD/arrows or drag (touch/mouse) to fly; touch auto-fires
- Hold SPACE/Z to fire, X or double-tap for a bomb, P pause
- ENTER/tap to start and restart

## Build (macOS)

```sh
clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib) \
  -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
./game
```

## Mobile / web

Same source builds with Emscripten (needs `emcc` + raylib `PLATFORM_WEB`):

```sh
RAYLIB_WEB_DIR=/path/to/raylib ./web/build-web.sh
```

Published at https://clever-boy.github.io/RaylibLessons/pacific-strike/
