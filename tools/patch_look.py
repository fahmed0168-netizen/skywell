import re

p = 'src/game/shaft.cpp'
s = open(p).read()

old_pal = s[s.index("const Palette kPalettes[6] = {"):s.index("};", s.index("const Palette kPalettes[6] = {")) + 3]
new_pal = '''const Palette kPalettes[6] = {
  { {0.16f,0.45f,0.22f}, {0.22f,0.58f,0.27f}, {0.34f,0.72f,0.34f}, {0.95f,0.42f,0.28f} }, // deep leaves
  { {0.14f,0.40f,0.26f}, {0.20f,0.53f,0.31f}, {0.31f,0.66f,0.36f}, {0.98f,0.72f,0.24f} }, // cool leaves
  { {0.19f,0.48f,0.20f}, {0.26f,0.62f,0.25f}, {0.40f,0.76f,0.31f}, {0.30f,0.78f,0.80f} }, // lime
  { {0.12f,0.36f,0.30f}, {0.17f,0.48f,0.40f}, {0.27f,0.62f,0.50f}, {0.95f,0.35f,0.55f} }, // teal
  { {0.17f,0.42f,0.24f}, {0.23f,0.55f,0.28f}, {0.36f,0.70f,0.33f}, {0.85f,0.45f,0.95f} }, // leaf
  { {0.14f,0.44f,0.28f}, {0.20f,0.57f,0.33f}, {0.33f,0.70f,0.38f}, {0.99f,0.55f,0.20f} }, // bright
};'''
s = s.replace(old_pal, new_pal)

start = s.index("void pushWallBand(")
end = s.index("} // namespace")
new_wall = '''// A rounded blob: three stacked boxes with a wider middle. At the sizes this game draws it reads
// as a soft clump, and it costs 108 vertices, so foliage is cheap.
void pushBlob(std::vector<SceneVertex>& out, float cx, float cy, float cz, float r, Vec3 col){
  AABB mid{ Vec3{cx - r, cy - r * 0.62f, cz - r}, Vec3{cx + r, cy + r * 0.62f, cz + r} };
  pushBox(out, mid, col);
  AABB top{ Vec3{cx - r * 0.72f, cy + r * 0.50f, cz - r * 0.72f},
            Vec3{cx + r * 0.72f, cy + r * 0.95f, cz + r * 0.72f} };
  pushBox(out, top, col);
  AABB bot{ Vec3{cx - r * 0.78f, cy - r * 0.95f, cz - r * 0.78f},
            Vec3{cx + r * 0.78f, cy - r * 0.42f, cz + r * 0.78f} };
  pushBox(out, bot, col);
}

void pushWallBand(std::vector<SceneVertex>& out, float y0, float y1, const Palette& p, int index){
  const float t = 1.4f;
  const float z0 = -2.2f, z1 = 2.2f;
  // warm rock behind the leaves, so the wall has body where the clumps part
  AABB l{ { -kShaftHalfW - t, y0, z0 }, { -kShaftHalfW - 0.02f, y1, z1 } };
  AABB r{ {  kShaftHalfW + 0.02f, y0, z0 }, {  kShaftHalfW + t, y1, z1 } };
  pushBox(out, l, Vec3{0.86f, 0.78f, 0.62f});
  pushBox(out, r, Vec3{0.88f, 0.80f, 0.64f});

  // big rounded foliage clumps along the face, always just outside the play line
  for(int i = 0; i < 5; ++i){
    float cy = y0 + (y1 - y0) * ((float)i + 0.5f) / 5.0f;
    float k = (float)((index * 31 + i * 17) % 7) / 6.0f;
    float rad = 0.85f + 0.75f * k;
    Vec3 leaf = (i & 1) ? p.light : p.dark;
    pushBlob(out, -kShaftHalfW - rad * 0.55f, cy, 0.0f, rad, leaf);
    pushBlob(out,  kShaftHalfW + rad * 0.55f, cy, 0.0f, rad, leaf);
    pushBlob(out, -kShaftHalfW - rad * 1.35f, cy + 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));
    pushBlob(out,  kShaftHalfW + rad * 1.35f, cy - 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));
  }
  // bright rock bands across the face: the thing the eye tracks while climbing
  for(int i = 0; i < 4; ++i){
    float a = y0 + 2.5f * (float)i;
    AABB lr{ { -kShaftHalfW - 0.06f, a, z0 }, { -kShaftHalfW + 0.10f, a + 0.20f, z1 } };
    AABB rr{ {  kShaftHalfW - 0.10f, a, z0 }, {  kShaftHalfW + 0.06f, a + 0.20f, z1 } };
    pushBox(out, lr, p.rib);
    pushBox(out, rr, p.rib);
  }
}

// Two layers of scenery behind the well. They sit at different depths, so the perspective camera
// gives real parallax for free: the far layer barely moves, the near layer moves a lot.
void pushBackdrop(std::vector<SceneVertex>& out, float y0, float y1, int index){
  const float far = -11.0f, near = -6.0f;
  for(int i = 0; i < 3; ++i){
    float cx = -7.0f + 7.0f * (float)i + (float)((index * 13 + i * 5) % 5) - 2.0f;
    float rad = 3.4f + 0.8f * (float)((index + i) % 3);
    pushBlob(out, cx, y0 + (y1 - y0) * 0.5f + rad * 0.4f, far, rad, Vec3{0.62f, 0.80f, 0.92f});
  }
  for(int i = 0; i < 4; ++i){
    float cx = -8.0f + 5.3f * (float)i + (float)((index * 7 + i * 3) % 4) - 1.5f;
    float rad = 1.9f + 0.7f * (float)((index + i * 2) % 3);
    pushBlob(out, cx, y0 + (y1 - y0) * 0.35f + rad * 0.3f, near, rad, Vec3{0.16f, 0.55f, 0.50f});
    AABB trunk{ Vec3{cx - 0.22f, y0, near}, Vec3{cx + 0.22f, y0 + (y1 - y0) * 0.45f, near + 0.3f} };
    pushBox(out, trunk, Vec3{0.55f, 0.40f, 0.26f});
  }
}

'''
s = s[:start] + new_wall + s[end:]
s = s.replace("  pushWallBand(c.verts, c.y0, c.y1, p, index);",
              "  pushBackdrop(c.verts, c.y0, c.y1, index);\n  pushWallBand(c.verts, c.y0, c.y1, p, index);")

# the base of the well: bright rock and a hint of the tower footing, not a dark cellar
old_base = s[s.index("void Shaft::buildBase(){"):s.index("void Shaft::clear(){")]
new_base = '''void Shaft::buildBase(){
  base_.clear();
  Palette p = kPalettes[0];
  const float z0 = -2.2f, z1 = 2.2f, t = 1.4f;
  AABB l{ { -kShaftHalfW - t, -7.0f, z0 }, { -kShaftHalfW - 0.02f, 0.0f, z1 } };
  AABB r{ {  kShaftHalfW + 0.02f, -7.0f, z0 }, {  kShaftHalfW + t, 0.0f, z1 } };
  pushBox(base_, l, Vec3{0.86f, 0.78f, 0.62f});
  pushBox(base_, r, Vec3{0.88f, 0.80f, 0.64f});
  for(int i = 0; i < 4; ++i){
    float cy = -6.4f + 1.7f * (float)i;
    pushBlob(base_, -kShaftHalfW - 0.6f, cy, 0.0f, 1.1f, p.dark);
    pushBlob(base_,  kShaftHalfW + 0.6f, cy, 0.0f, 1.1f, p.dark);
  }
  // the ground the tower grows out of
  AABB ground{ { -9.0f, -7.6f, z0 - 1.0f }, { 9.0f, -7.0f, z1 + 1.0f } };
  pushBox(base_, ground, Vec3{0.55f, 0.42f, 0.28f});
}

'''
s = s.replace(old_base, new_base)
open(p, 'w').write(s)
print("shaft.cpp rebuilt")
