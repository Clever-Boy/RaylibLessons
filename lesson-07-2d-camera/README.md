# Lesson 7 — 2D camera

Explore a 2400×1350 world through an 800×450 window. WASD moves the player, the mouse wheel zooms, Q/E rotates, F toggles follow/free camera, R resets, and left-click places a beacon. In free mode, right-drag pans and wheel zoom stays anchored under the cursor.

- World coordinates say where things are in the game. Screen coordinates are window pixels. `Camera2D` converts between them.
- `target` is the world point being looked at. `offset` is the screen pixel where that target appears. With `offset = {400, 225}` in an 800×450 window, the target is centered.
- Ignoring rotation, `screen = offset + zoom × (world − target)`. With rotation, the zoomed difference is also rotated. Example: offset `(400,225)`, target `(1200,675)`, zoom `2`, world point `(1300,725)` → difference `(100,50)` → zoomed `(200,100)` → screen `(600,325)`.
- Draw world objects between `BeginMode2D(camera)` and `EndMode2D()`. Draw HUD after `EndMode2D()` so text stays fixed to the window instead of scrolling, zooming, or rotating.
- `GetScreenToWorld2D(mouse, camera)` is the inverse transform. Use it for mouse aiming, clicking units, placing buildings, and tile picking. `GetWorldToScreen2D(point, camera)` goes the other way, useful for labels or markers over world objects.
- Visible world width is `window width / zoom`: at zoom `0.5` you see 1600 world units across; at zoom `2` you see 400.
- Smooth follow uses `alpha = 1 − exp(−k×dt)`. At 60 FPS with `k = 5`, alpha is about `0.08`, so the camera closes roughly 8% of the remaining gap per frame without depending on frame rate.

Build from this folder with the command in the root README.
