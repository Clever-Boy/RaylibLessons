# Lesson 11 (bonus project) — Breakout with shaders

A complete Breakout game: 60 bricks, paddle-angle aiming, three lives,
levels, particles, generated sound effects, and a GLSL fragment-shader
background.

## Controls

- Mouse or A/D / arrow keys: move paddle
- SPACE or left mouse: launch ball
- P: pause
- ENTER: next level after clearing a level
- R: restart after game over

## What the shader does

The background is one full-screen quad. Its fragment shader runs for every
pixel and combines:

- animated plasma waves from sine functions,
- a glow around the ball using the `ballPosition` uniform,
- a short arena flash using the `impact` uniform when a brick is hit,
- scanlines and a vignette.

C++ sends `time`, `resolution`, `ballPosition`, and `impact` to the shader
with `GetShaderLocation` and `SetShaderValue` (Lesson 9).

## Game ideas used

- Circle-rectangle collision from Lesson 5.
- Paddle hit position controls bounce angle: center is straight up, edges
  reach 65 degrees from vertical.
- Four physics substeps per frame prevent a fast ball tunnelling through
  bricks or the paddle.
- From level 2, the top two brick rows need two hits.
- Generated tones, so no audio files are needed (Lesson 6).

## Build (macOS)

```sh
clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib) -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
./game
```
