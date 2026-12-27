# Lesson 8 — 3D basics

Drag to orbit, use the wheel to dolly/zoom, WASD to move the player cube, P to toggle perspective/orthographic projection, and R to reset.

- Coordinates: X right, Y up, Z toward the viewer. A camera at positive Z looking at the origin looks along −Z. The ground is the XZ plane at `y = 0`.
- `Camera3D` fields: `position` is where the camera is, `target` is what it looks at, `up` says which way is up, `fovy` is vertical field of view in perspective mode, and `projection` selects perspective or orthographic.
- Draw 3D objects between `BeginMode3D(camera)` and `EndMode3D()`. Draw HUD after `EndMode3D()` in screen coordinates.
- The depth buffer stores the nearest surface depth for each pixel. That replaces Lesson 2's painter's algorithm: 3D draw order does not decide which object is in front.
- Perspective: distant objects look smaller. At distance 10 with `fovy = 60°`, visible height is `2 × 10 × tan(30°) ≈ 11.55` world units; with an 800×450 window, visible width is about `20.53`.
- Orthographic: distance does not change apparent size and parallel lines stay parallel. In raylib, orthographic `fovy` is visible height in world units, not degrees, so this lesson uses 14 instead of 60 after toggling.
- Orbit camera: yaw rotates around Y, pitch raises/lowers the camera, and radius is distance from the target. Position is `target + radius × (sin(yaw)cos(pitch), sin(pitch), cos(yaw)cos(pitch))`.
- `DrawCube` position is the cube center. A cube of height 4 centered at `y = 2` sits on the ground. `DrawCylinder` position is its base center and it grows upward by `height`.

Build from this folder with the command in the root README.
