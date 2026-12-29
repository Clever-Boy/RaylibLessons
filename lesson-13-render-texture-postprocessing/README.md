# Lesson 13 - Render textures and post-processing

Draw the scene into an off-screen `RenderTexture2D` (framebuffer), then
draw that texture to the window through a fragment shader: barrel
distortion, chromatic aberration, scanlines, vignette. This is how CRT,
bloom, blur, pixelation and screen-shake effects are built.

Key trap: OpenGL render textures are upside down, so the source rectangle
height is negative (`{0, 0, width, -height}`) to flip it upright.

Controls: WASD/arrows move, SPACE toggles the effect, 1/2/3 strength.

```sh
clang++ -std=c++17 main.cpp -o game $(pkg-config --cflags --libs raylib) \
  -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
./game
```
