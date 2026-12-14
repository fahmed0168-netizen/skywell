import re

# ---------------- camera: closer, so the climber is unmistakable ----------------
p = 'src/game/player.h'
s = open(p).read()
s = s.replace("constexpr float kCamDist      = 12.0f;", "constexpr float kCamDist      = 9.6f;")
s = s.replace("constexpr float kFovYDeg      = 52.0f;", "constexpr float kFovYDeg      = 48.0f;")
open(p, 'w').write(s)

# ---------------- foliage must never sit on the play line ----------------
p = 'src/game/shaft.cpp'
s = open(p).read()
s = s.replace("""    pushBlob(out, -kShaftHalfW - rad * 0.55f, cy, 0.0f, rad, leaf);
    pushBlob(out,  kShaftHalfW + rad * 0.55f, cy, 0.0f, rad, leaf);
    pushBlob(out, -kShaftHalfW - rad * 1.35f, cy + 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));
    pushBlob(out,  kShaftHalfW + rad * 1.35f, cy - 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));""",
"""    // the clumps sit strictly outside the play line: a blob whose inner edge crossed it would
    // draw over the climber, which is exactly what made the character hard to see
    pushBlob(out, -kShaftHalfW - rad * 1.02f, cy, 0.0f, rad, leaf);
    pushBlob(out,  kShaftHalfW + rad * 1.02f, cy, 0.0f, rad, leaf);
    pushBlob(out, -kShaftHalfW - rad * 1.95f, cy + 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));
    pushBlob(out,  kShaftHalfW + rad * 1.95f, cy - 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));""")

# clouds in the sky, behind everything
s = s.replace("""  for(int i = 0; i < 4; ++i){
    float side = (i % 2) ? 1.0f : -1.0f;
    float cx = side * (6.6f + 1.9f * (float)((index * 7 + i * 3) % 4));""",
"""  // clouds: flat pale blobs far behind the well, so the sky is not an empty field of orange
  for(int i = 0; i < 2; ++i){
    float side = (i % 2) ? 1.0f : -1.0f;
    float cx = side * (4.0f + 3.5f * (float)((index * 11 + i * 7) % 5));
    float cy = y0 + (y1 - y0) * (0.30f + 0.45f * (float)((index + i) % 3));
    float rad = 1.5f + 0.8f * (float)((index * 3 + i) % 3);
    pushBlob(out, cx, cy, -13.0f, rad, Vec3{0.99f, 0.97f, 0.92f});
    pushBlob(out, cx + rad * 0.9f, cy - rad * 0.25f, -13.2f, rad * 0.7f, Vec3{0.98f, 0.95f, 0.90f});
  }
  for(int i = 0; i < 4; ++i){
    float side = (i % 2) ? 1.0f : -1.0f;
    float cx = side * (6.6f + 1.9f * (float)((index * 7 + i * 3) % 4));""")

# ---------------- hazards: colours that fight the greens and the orange ----------------
s = s.replace("""  Vec3 hot{0.98f, 0.34f, 0.30f};
  Vec3 hotTip{1.0f, 0.85f, 0.62f};
  Vec3 steel{0.72f, 0.76f, 0.80f};
  Vec3 steelDark{0.42f, 0.46f, 0.52f};
  Vec3 beamCol{0.95f, 0.30f, 0.85f};""",
"""  // Danger palette: violet and magenta against the greens, cyan against the orange sky. Nothing
  // in the world is these colours except something that can kill you.
  Vec3 hot{0.62f, 0.10f, 0.72f};
  Vec3 hotTip{1.0f, 0.99f, 1.0f};
  Vec3 steel{0.52f, 0.16f, 0.70f};
  Vec3 steelDark{0.30f, 0.06f, 0.42f};
  Vec3 beamCol{0.10f, 0.92f, 0.96f};""")
s = s.replace("""        AABB tip{ { x - 0.075f, t.y - hh - 0.06f, z0 + 0.5f }, { x + 0.075f, t.y + hh + 0.06f, z1 - 0.5f } };
        pushBox(out, tip, Vec3{1.0f, 0.88f, 0.99f});""",
"""        AABB tip{ { x - 0.075f, t.y - hh - 0.06f, z0 + 0.5f }, { x + 0.075f, t.y + hh + 0.06f, z1 - 0.5f } };
        pushBox(out, tip, Vec3{0.85f, 1.0f, 1.0f});""")
s = s.replace("""      AABB core{ { -kShaftHalfW + 0.42f, t.y - 0.035f, z0 + 0.45f },
                 {  kShaftHalfW - 0.42f, t.y + 0.035f, z1 - 0.45f } };
      pushBox(out, core, Vec3{1.0f, 0.92f, 1.0f});""",
"""      AABB core{ { -kShaftHalfW + 0.42f, t.y - 0.035f, z0 + 0.45f },
                 {  kShaftHalfW - 0.42f, t.y + 0.035f, z1 - 0.45f } };
      pushBox(out, core, Vec3{0.90f, 1.0f, 1.0f});""")
open(p, 'w').write(s)

# ---------------- the climber gets a dark outline so it never disappears ----------------
p = 'src/app/render.cpp'
s = open(p).read()
start = s.index("void buildPlayerBody(App& app, std::vector<SceneVertex>& out){")
end = s.index("\n}\n", s.index("addBoxRot(out, pivot, Vec3{pivot.x + 0.12f, pivot.y - 0.52f", start)) + 3
new_body = '''// The climber: a chunky cartoon figure with a dark outline pass behind it. The outline is what
// makes it readable at 800x600 against bright foliage: the shape is drawn once slightly larger in
// near-black and once in colour, with the dark pass pushed back in z so the colour always wins.
void buildPlayerBodyEx(App& app, std::vector<SceneVertex>& out, float grow, bool outline){
  const Player& p = app.player;
  Vec3 pivot{ p.pos.x, p.pos.y, 0.0f };
  float ang = p.spin;
  float tuck = p.wall != 0 ? 0.10f : 0.24f;
  const Vec3 ink{0.10f, 0.07f, 0.12f};

  Vec3 body{0.99f, 0.96f, 0.90f}, bodyLight{0.93f, 0.88f, 0.80f};
  Vec3 head{0.99f, 0.93f, 0.84f}, cap{0.93f, 0.24f, 0.22f}, shoe{0.20f, 0.24f, 0.42f};
  Vec3 hand{0.99f, 0.93f, 0.84f};

  auto B = [&](Vec3 c, Vec3 h, Vec3 col){
    Vec3 cc = outline ? Vec3{c.x, c.y, c.z - grow * 1.8f} : c;
    Vec3 hh{ h.x + grow, h.y + grow, h.z + grow };
    addBoxRot(out, pivot, cc, hh, ang, outline ? ink : col);
  };

  B(Vec3{pivot.x, pivot.y - 0.02f, 0.0f}, Vec3{0.30f, 0.29f, 0.19f}, body);
  B(Vec3{pivot.x, pivot.y - 0.22f, 0.02f}, Vec3{0.26f, 0.11f, 0.17f}, bodyLight);
  B(Vec3{pivot.x, pivot.y + 0.40f, 0.0f}, Vec3{0.23f, 0.21f, 0.19f}, head);
  B(Vec3{pivot.x, pivot.y + 0.60f, 0.0f}, Vec3{0.22f, 0.06f, 0.18f}, cap);
  B(Vec3{pivot.x, pivot.y + 0.62f, 0.16f}, Vec3{0.13f, 0.05f, 0.06f}, cap);
  float armY = p.wall != 0 ? 0.26f : 0.06f;
  B(Vec3{pivot.x - 0.31f, pivot.y + armY, 0.0f}, Vec3{0.075f, 0.15f, 0.08f}, bodyLight);
  B(Vec3{pivot.x + 0.31f, pivot.y + armY, 0.0f}, Vec3{0.075f, 0.15f, 0.08f}, bodyLight);
  B(Vec3{pivot.x - 0.31f, pivot.y + armY + 0.16f, 0.0f}, Vec3{0.08f, 0.06f, 0.08f}, hand);
  B(Vec3{pivot.x + 0.31f, pivot.y + armY + 0.16f, 0.0f}, Vec3{0.08f, 0.06f, 0.08f}, hand);
  B(Vec3{pivot.x - 0.12f, pivot.y - 0.36f + tuck, 0.0f}, Vec3{0.085f, 0.14f, 0.10f}, shoe);
  B(Vec3{pivot.x + 0.12f, pivot.y - 0.36f + tuck, 0.0f}, Vec3{0.085f, 0.14f, 0.10f}, shoe);
  B(Vec3{pivot.x - 0.12f, pivot.y - 0.52f + tuck * 1.4f, 0.04f}, Vec3{0.10f, 0.06f, 0.12f}, shoe);
  B(Vec3{pivot.x + 0.12f, pivot.y - 0.52f + tuck * 1.4f, 0.04f}, Vec3{0.10f, 0.06f, 0.12f}, shoe);
  // eyes are colour-only: an outline eye would be invisible
  if(!outline){
    addBoxRot(out, pivot, Vec3{pivot.x - 0.09f, pivot.y + 0.40f, 0.19f}, Vec3{0.035f, 0.045f, 0.02f}, ang, ink);
    addBoxRot(out, pivot, Vec3{pivot.x + 0.09f, pivot.y + 0.40f, 0.19f}, Vec3{0.035f, 0.045f, 0.02f}, ang, ink);
  }
}

void buildPlayerBody(App& app, std::vector<SceneVertex>& out){
  buildPlayerBodyEx(app, out, 0.055f, true);
  buildPlayerBodyEx(app, out, 0.0f, false);
}
'''
s = s[:start] + new_body + s[end:]
open(p, 'w').write(s)
print("look pass 2 patched")
