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

## Power-ups

12 of the 60 bricks hide a falling capsule. Catch it with the paddle:

- **M — Multi-ball:** every flying ball splits into three, up to nine balls.
  A life is lost only when the last ball falls.
- **S — Sticky paddle (20 seconds):** balls stick where they land on the
  paddle and ride it. Press SPACE/click to launch; the landing offset
  chooses the launch angle.
- **L — Lasers (15 seconds):** twin cannons appear on the paddle. Hold
  SPACE/click to fire laser bolts that damage bricks.

Catching a capsule also awards 50 points.
