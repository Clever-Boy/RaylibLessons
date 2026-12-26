# Lesson 4 — Sprites and animation

A squash-and-stretch slime animated from a 4-frame sprite sheet generated in code; WASD moves it and it flips to face its direction.

- A sprite sheet (atlas) packs many frames into one texture. Here: 4 frames of 64×64 side by side in a 256×64 texture. One texture upload, one draw call per sprite — GPUs like it that way.
- The source rectangle slices out the current frame: `source.x = frame * frameWidth`. Frame 0 → x 0–64, frame 1 → 64–128, frame 2 → 128–192, frame 3 → 192–256.
- Animation runs on its own clock: accumulate `dt` into a timer, and every `frameTime` seconds (0.15s here, ~6.7 fps) advance `frame = (frame + 1) % frameCount`. The `%` wraps 3 back to 0. This keeps animation speed identical at any render FPS.
- Flipping is free: a negative `source.width` mirrors the frame horizontally, so one right-facing sheet serves both directions.
- `TEXTURE_FILTER_POINT` keeps scaled pixel art crisp instead of blurry.

Build from this folder with the command in the root README.
