# Lesson 1 — Install, first window, first input

A circle you move with WASD / arrow keys; spacebar toggles its color.

- Mental model: your code -> `raylib.h` API -> rcore (window/input, GLFW underneath) + rlgl (drawing) -> OpenGL. raylib is not header-only; the implementation is compiled into `libraylib.a`.
- Coordinates: `(0, 0)` is top-left, y grows down — so W subtracts from `pos.y`.
- Delta time: `speed * dt` — at 60 FPS, `240 * 0.0167 ≈ 4` px/frame; at 30 FPS, `240 * 0.0333 ≈ 8` px/frame. Same pixels per second either way.
- `IsKeyDown` is true every frame while held (movement); `IsKeyPressed` is true only on the first frame (one-shot actions like the color toggle).

Build from this folder with the command in the root README.
