# Lesson 2 — Shapes, colors, and text

A house scene with a spinning hexagon, a mouse-following ring, centered title text, and a spacebar score counter.

- Shape anchors: rectangles by top-left corner, circles and polygons by center.
- Draw order is depth — there is no 2D z-buffer, so later draws paint over earlier ones. Sky first, text last.
- `Color` is red, green, blue, alpha, each 0–255; `Fade(color, 0.3f)` returns a 30%-opacity copy for overlays.
- Center text by measuring first: `x = (800 - MeasureText(title, 40)) / 2`.
- `TextFormat("Score: %d", score)` works like `printf`; `DrawFPS` is a built-in frame counter.
- The score uses `IsKeyPressed`, so it counts one per press, not 60 per second.

Build from this folder with the command in the root README.
