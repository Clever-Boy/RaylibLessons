# Lesson 9 — Shaders

Press 1 for a lit 3D scene, 2 for an animated plasma fragment shader, TAB to switch, and L to toggle the lighting shader. Drag to orbit in mode 1; move the mouse in mode 2.

- A shader is a small program that runs on the GPU. The vertex shader runs once per vertex and writes `gl_Position`. The fragment shader runs for each covered pixel/fragment and writes the final color. An 800×450 full-screen quad can therefore run the fragment shader about 360,000 times per frame.
- Attributes are per-vertex inputs such as `vertexPosition` and `vertexNormal`. Varyings are vertex-shader outputs matched to fragment-shader inputs; the GPU interpolates them across each triangle. Uniforms are values constant for a draw, such as time, mouse position, and light position.
- raylib binds standard names automatically when declared: `vertexPosition`, `vertexTexCoord`, `vertexNormal`, `vertexColor`, `mvp`, `matModel`, `matNormal`, `texture0`, and `colDiffuse`. Custom uniforms need `GetShaderLocation` once and `SetShaderValue` when they change.
- `LoadShaderFromMemory` compiles GLSL strings embedded in the program. Desktop raylib shaders here use `#version 330`. `LoadShader("shader.vs", "shader.fs")` is the file-based equivalent.
- Lighting model: ambient light is a constant floor. Lambert diffuse is `max(dot(normal, lightDirection), 0)`: 1 when facing the light, 0.5 at 60°, and 0 at or beyond 90°. Blinn-Phong specular adds a view-dependent highlight. Attenuation makes the point light weaker with distance.
- Plasma model: the fragment shader evaluates sine waves from the pixel's normalized position, time, and mouse uniform. No texture image contains the pattern; every pixel computes its own color.
- Draw with `BeginShaderMode(shader)` / `EndShaderMode()`. Unload shaders with `UnloadShader` before closing the window. If a shader fails to compile, raylib prints the GLSL error to the console; paste that text verbatim when debugging.

Build from this folder with the command in the root README.
