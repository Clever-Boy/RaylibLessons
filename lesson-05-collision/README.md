# Lesson 5 — Collision

Collect 5 coins while sliding along a wall; WASD moves the player circle.

- Circle vs circle: collide when the distance between centers is at most `r1 + r2`. Compare squared: `dx² + dy² <= (r1+r2)²` — no `sqrt` needed. Here `r1 + r2 = 20 + 12 = 32`, threshold `1024`.
- Rectangle vs rectangle (AABB — axis-aligned bounding box): collide only when they overlap on **both** axes: `a.x < b.x + b.width && a.x + a.width > b.x && a.y < b.y + b.height && a.y + a.height > b.y`. Failing any one test means separated.
- Circle vs rectangle: clamp the circle's center into the rectangle (`closestX = clamp(cx, rect.x, rect.x+width)`, same for Y) to get the nearest point in the rect, then it's a point-vs-circle distance test against the radius.
- Axis-separated movement gives wall sliding for free: apply X movement, undo it if colliding; then Y the same. Diagonal movement into a wall keeps the unblocked axis.
- raylib helpers: `CheckCollisionCircles`, `CheckCollisionRecs`, `CheckCollisionCircleRec` — same math, already written.

Build from this folder with the command in the root README.
