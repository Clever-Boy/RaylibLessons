# Lesson 6 — Audio

Move with WASD, collect coins, press SPACE to jump, M to toggle music, and +/- for master volume. All sound effects are generated in code, so the program runs without audio assets.

- Call `InitAudioDevice()` before loading or playing audio. At shutdown, unload every `Sound`/`Music` first, then `CloseAudioDevice()`, then `CloseWindow()`.
- `Wave` is sample data in CPU RAM, like `Image` for pictures. `Sound` is the playable audio buffer made from it, like `Texture2D` is made from an `Image`. `LoadSound("assets/coin.wav")` does both steps for a file; this lesson builds samples and calls `LoadSoundFromWave`.
- A sample is one number describing speaker displacement at one instant. This lesson uses 44,100 mono frames per second and signed 16-bit samples. A 0.25-second sound therefore has `44100 × 0.25 = 11,025` frames.
- A sine note is `amplitude × sin(2π × frequency × t)`. The envelope fades the start/end so the waveform does not click. The jump sound accumulates phase while its frequency sweeps from 320 Hz to 920 Hz.
- Short effects belong in `Sound`: decoded and ready for instant, repeated playback. Long music belongs in `Music`: streamed in chunks from a file. Call `UpdateMusicStream(music)` every frame or playback stalls when its buffers empty.
- Optional streamed music: put `music.ogg` or `music.mp3` in an `assets/` folder beside the folder you launch `./game` from. Without one, the program plays a generated 3.6-second melody as a looping `Sound` instead.
- Trigger effects on events: `IsKeyPressed(KEY_SPACE)` for a jump and the collision moment for a coin. `IsKeyDown` would retrigger on every frame. Pitch, pan, and volume are multipliers/settings applied before `PlaySound`: pitch `1.0` is original, pan `-1/0/+1` is left/center/right, volume `0..1` is silent to full.

Build from this folder with the command in the root README.
