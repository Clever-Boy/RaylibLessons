# Raylib Lessons

Learning [raylib](https://www.raylib.com/) in C++17 on macOS (Apple Silicon), one small buildable program per lesson.

## Lessons

| # | Lesson | What it covers |
|---|--------|----------------|
| 1 | [First window](lesson-01-first-window/) | Install, game loop, WASD movement, delta time, `IsKeyDown` vs `IsKeyPressed`, spacebar color toggle |
| 2 | [Shapes, colors, and text](lesson-02-shapes-colors-text/) | Shape functions, draw order (painter's algorithm), `Color`/`Fade`, centered text with `MeasureText`, `TextFormat` score counter |

| 3 | [Textures](lesson-03-textures/) | `Image` (CPU) vs `Texture2D` (GPU), loading files, `DrawTexturePro` source/dest/origin, tint, filtering |

| 4 | [Sprites and animation](lesson-04-sprites-animation/) | Sprite sheet/atlas, source-rect frame slicing, frame timer, horizontal flip via negative width |

| 5 | [Collision](lesson-05-collision/) | Circle-circle, AABB, circle-rectangle (clamp), axis-separated movement and wall sliding |

| 6 | [Audio](lesson-06-audio/) | `Wave` vs `Sound`, generated effects, streamed `Music`, volume/pitch/pan |

| 7 | [2D camera](lesson-07-2d-camera/) | `Camera2D` target/offset/zoom/rotation, smooth follow, screen↔world transforms, HUD vs world drawing |

| 8 | [3D basics](lesson-08-3d-basics/) | `Camera3D`, orbit camera, perspective vs orthographic, depth buffer, basic 3D shapes |

| 9 | [Shaders](lesson-09-shaders/) | Vertex/fragment shaders, attributes/varyings/uniforms, diffuse+specular lighting, plasma effect |

| 10 | [A small complete game](lesson-10-complete-game/) | Coin Arena: states, entities, camera, collision, audio, shader background, win/lose/restart |
| 11 | [Breakout with shaders](lesson-11-breakout-shaders/) | Bonus project: paddle-angle physics, bricks/lives/levels, multi-ball/sticky/laser power-ups, particles, generated audio, plasma + ball-glow + impact-flash fragment shader |

| 12 | [Pacific Strike 1943](lesson-12-pacific-strike/) | Bonus project: original vertical shmup - scrolling ocean, formations, kamikazes, bombers, power-ups, wingmen, carrier boss, generated art/audio, mobile web build |

| 13 | [Render texture post-processing](lesson-13-render-texture-postprocessing/) | Framebuffer two-pass rendering, CRT shader: barrel distortion, chromatic aberration, scanlines, vignette |

The original 10-lesson series is complete, with Lessons 11-12 as bonus game projects. Good next steps: real assets, models/animation, render-texture post-processing, and shipping a build.

## Setup (macOS)

```sh
brew install raylib pkg-config
pkg-config --modversion raylib
```

## Build any lesson

```sh
cd lesson-01-first-window
clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib) -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
./game
```

raylib is free and open source under the zlib/libpng license.
