# Lesson 10 — A small complete game: Coin Arena

Collect 15 coins before your health reaches zero. WASD/arrows move, Q/E or the mouse aims, and left mouse or SPACE shoots. Press ENTER to start and R to restart after winning or losing.

This capstone combines the series:

- Game loop, input, delta time, shapes, and HUD text from Lessons 1–2.
- Generated textures drawn with `DrawTexturePro` from Lessons 3–4.
- Circle collision, circle-rectangle collision, and axis-separated wall sliding from Lesson 5.
- Generated sound effects from Lesson 6.
- A smooth-follow `Camera2D` and screen-to-world mouse aiming from Lesson 7.
- A fragment-shader animated background from Lesson 9.
- Lesson 8's 3D mode is intentionally not forced into this 2D game.

Architecture notes:

- `GameState` separates title, playing, won, and lost. Update rules run only in the playing state; drawing still shows the arena behind overlays.
- Entities are small structs in `std::vector`s: bullets, enemies, coins, and particles. Dead entities are removed with erase-remove.
- Enemy spawning accelerates over time, contact damage has a cooldown, and shooting has a cooldown. Those timers prevent one event from applying every frame.
- The deterministic RNG makes the coin layout and spawns reproducible while debugging. Replace its seed with time-based randomness when you want a different run each launch.
- Resources are created once before the loop and unloaded in reverse order at shutdown: shader, sounds, textures, audio device, window.

Good next modifications: add enemy separation so chasers do not overlap, make bullets collide with walls, add a minimap, load real sprite/audio assets, or move the background shader into a render-texture post-processing pass.

Build from this folder with the command in the root README.
