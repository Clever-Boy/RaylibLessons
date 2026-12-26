# Lesson 3 — Textures

A spinning coin texture moved with WASD, generated in code so it runs anywhere.

- `Image` lives in CPU RAM (you can edit its pixels); `Texture2D` lives in GPU VRAM (fast to draw). `LoadTextureFromImage` uploads; `LoadTexture("assets/coin.png")` loads a file directly.
- Load once before the loop, draw every frame, `UnloadTexture` at the end. Loading inside the loop would re-upload every frame.
- `DrawTexturePro(texture, source, dest, origin, rotation, tint)`: source = which part of the texture, dest = where and how big on screen, origin = pivot point. Origin at dest center makes rotation spin in place; origin `{0,0}` would orbit around the top-left corner.
- Tint multiplies colors — `WHITE` is unchanged, `Fade(WHITE, 0.5f)` is half-transparent, `RED` reddens.
- File paths are relative to the folder you run `./game` from. If a texture fails to load, `texture.id == 0` — check that first.
- `SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR)` smooths scaling; `TEXTURE_FILTER_POINT` keeps pixel art crisp.

Build from this folder with the command in the root README.
