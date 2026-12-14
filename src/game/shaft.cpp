#include "shaft.h"
#include "../core/log.h"
#include <cmath>
#include <cstring>

namespace sky {

namespace {
int g_runTheme = 0;   // one theme for the whole run: jungle 0, castle 1


struct Palette { Vec3 dark, light, rib, accent; };

// Six colour bands, each three chunks tall, so the well changes character as it climbs.
const Palette kPalettes[6] = {
  { {0.16f,0.45f,0.22f}, {0.22f,0.58f,0.27f}, {0.34f,0.72f,0.34f}, {0.95f,0.42f,0.28f} }, // deep leaves
  { {0.14f,0.40f,0.26f}, {0.20f,0.53f,0.31f}, {0.31f,0.66f,0.36f}, {0.98f,0.72f,0.24f} }, // cool leaves
  { {0.19f,0.48f,0.20f}, {0.26f,0.62f,0.25f}, {0.40f,0.76f,0.31f}, {0.30f,0.78f,0.80f} }, // lime
  { {0.12f,0.36f,0.30f}, {0.17f,0.48f,0.40f}, {0.27f,0.62f,0.50f}, {0.95f,0.35f,0.55f} }, // teal
  { {0.17f,0.42f,0.24f}, {0.23f,0.55f,0.28f}, {0.36f,0.70f,0.33f}, {0.85f,0.45f,0.95f} }, // leaf
  { {0.14f,0.44f,0.28f}, {0.20f,0.57f,0.33f}, {0.33f,0.70f,0.38f}, {0.99f,0.55f,0.20f} }, // bright
};
const Palette& paletteFor(int index){
  int band = (index / 3) % 6;
  if(band < 0) band += 6;
  return kPalettes[band];
}

Vec3 shade(Vec3 c, float k){ return Vec3(c.x*k, c.y*k, c.z*k); }

bool circleAABB(float cx, float cy, float r, float x0, float x1, float y0, float y1){
  float nx = cx < x0 ? x0 : (cx > x1 ? x1 : cx);
  float ny = cy < y0 ? y0 : (cy > y1 ? y1 : cy);
  float dx = cx - nx, dy = cy - ny;
  return dx*dx + dy*dy < r*r;
}

// One hazard per 10 m chunk early on, then two, then three. Beyond that the speed grows instead of
// the count, because a shaft packed with hazards stops being readable.
int hazardCount(int index){
  if(index <= 0) return 0;
  if(index == 1) return 1;
  if(index <= 3) return 2;
  return 3;
}

float hazardSpeedScale(int index){
  float k = (float)index / 26.0f;
  if(k > 1.0f) k = 1.0f;
  return 0.75f + 0.85f * k;
}

// A rounded blob: three stacked boxes with a wider middle. At the sizes this game draws it reads
// as a soft clump, and it costs 108 vertices, so foliage is cheap.
void pushBlob(std::vector<SceneVertex>& out, float cx, float cy, float cz, float r, Vec3 col){
  // Five slabs whose widths follow a circle. The three-box version left square steps on the column
  // edge, which is the one thing the reference never shows: its foliage is round clumps.
  // More slabs for bigger blobs: a fixed seven leaves visible steps on a tree crown but is plenty
  // for a small leaf clump, and the crowns are the biggest things on screen.
  int kSlabs = (int)(r * 4.0f);
  if(kSlabs < 7) kSlabs = 7;
  if(kSlabs > 13) kSlabs = 13;
  for(int i = 0; i < kSlabs; ++i){
    float u0 = -1.0f + 2.0f * (float)i / (float)kSlabs;
    float u1 = -1.0f + 2.0f * (float)(i + 1) / (float)kSlabs;
    float um = (u0 + u1) * 0.5f;
    float w = std::sqrt(1.0f - um * um);
    if(w < 0.12f) w = 0.12f;
    AABB b{ Vec3{cx - r * w, cy + r * u0, cz - r * 0.55f},
            Vec3{cx + r * w, cy + r * u1, cz + r * 0.55f} };
    pushBox(out, b, col);
  }
}

// A blocky seven-segment digit, painted flat on the column face. The height markers are the only
// text that lives in the world rather than on the HUD, so it stays simple and reads small.
void pushDigit(std::vector<SceneVertex>& out, float x, float y, float s, int d, Vec3 col, float dz = 0.0f){
  static const int kSeg[10][7] = {
    {1,1,1,1,1,1,0},{0,1,1,0,0,0,0},{1,1,0,1,1,0,1},{1,1,1,1,0,0,1},{0,1,1,0,0,1,1},
    {1,0,1,1,0,1,1},{1,0,1,1,1,1,1},{1,1,1,0,0,0,0},{1,1,1,1,1,1,1},{1,1,1,1,0,1,1}};
  if(d < 0 || d > 9) return;
  const float w = s * 0.58f, th = s * 0.105f, zz0 = -0.60f + dz, zz1 = -0.52f + dz;
  auto seg = [&](float cx, float cy, float hw, float hh){
    AABB b{ Vec3{cx - hw, cy - hh, zz0}, Vec3{cx + hw, cy + hh, zz1} };
    pushBox(out, b, col);
  };
  if(kSeg[d][0]) seg(x + w * 0.5f, y + s, w * 0.42f, th * 0.5f);
  if(kSeg[d][1]) seg(x + w, y + s * 0.5f, th * 0.5f, s * 0.30f);
  if(kSeg[d][2]) seg(x + w, y - s * 0.5f, th * 0.5f, s * 0.30f);
  if(kSeg[d][3]) seg(x + w * 0.5f, y - s, w * 0.42f, th * 0.5f);
  if(kSeg[d][4]) seg(x, y - s * 0.5f, th * 0.5f, s * 0.30f);
  if(kSeg[d][5]) seg(x, y + s * 0.5f, th * 0.5f, s * 0.30f);
  if(kSeg[d][6]) seg(x + w * 0.5f, y, w * 0.42f, th * 0.5f);
}

void pushNumber(std::vector<SceneVertex>& out, float x, float y, float s, int v, Vec3 col, float dz = 0.0f){
  char b[12];
  int n = 0;
  if(v <= 0){ b[n++] = '0'; }
  while(v > 0 && n < 11){ b[n++] = (char)('0' + v % 10); v /= 10; }
  for(int i = 0; i < n; ++i)
    pushDigit(out, x + (float)i * s * 1.35f, y, s, b[n - 1 - i] - '0', col, dz);
}

void pushWallBand(std::vector<SceneVertex>& out, float y0, float y1, const Palette& p, int index){
  // shallow in z on purpose: the camera looks straight down the shaft, and a deep wall would put
  // its front face much closer to the camera than the play line, which makes the well look narrow
  const float z0 = -0.9f, z1 = 0.9f;
  // A narrow body just outside the play line, then clumps. Nothing solid reaches further out, so
  // the column's edge is ragged and the sky, the trees and the river stay visible past it.
  // The column edge is a chain of overlapping round clumps, each drawn once in a darker green as an
  // outline and once in leaf colour inside it. Nothing straight is drawn on the silhouette: the
  // reference's edge is all round clumps, and square steps were the biggest visual gap.
  {
    const int kClumps = 14;
    for(int i = 0; i < kClumps; ++i){
      float cy = y0 + (y1 - y0) * ((float)i + 0.5f) / (float)kClumps;
      for(int sd = 0; sd < 2; ++sd){
        float sgn = sd ? 1.0f : -1.0f;
        unsigned h = (unsigned)(index * 733 + i * 97 + sd * 41 + 13);
        float k = (float)(h % 1000u) / 999.0f;
        float rad = 0.34f + 0.22f * k;
        float cyk = cy + (k - 0.5f) * 0.55f;
        float cx = sgn * (kShaftHalfW + rad * 0.98f);
        // dark outline behind, leaf colour in front: the clump gets a rim like the footage
        bool cas = Shaft::themeForIndex(index) == 1;
        Vec3 rim = cas ? Vec3{0.46f, 0.51f, 0.58f} : shade(p.dark, 0.70f);
        Vec3 fill = cas ? ((i & 1) ? Vec3{0.34f, 0.62f, 0.32f} : Vec3{0.80f, 0.85f, 0.90f})
                        : ((i & 1) ? p.light : p.dark);
        pushBlob(out, cx, cyk, -0.42f, rad + 0.15f, rim);
        pushBlob(out, cx, cyk, -0.34f, rad, fill);
      }
    }
  }

  // The column face the climber works against: solid foliage filling the play line, drawn behind
  // the player. Without it the well reads as a gap between two trees, which is the opposite of the
  // reference, where the monkey climbs up the front of one wide column with sky past its edges.
  {
    bool castle = Shaft::themeForIndex(index) == 1;
    Vec3 faceCol = castle ? Vec3{0.74f, 0.79f, 0.85f}
                          : Vec3{p.light.x * 0.92f, p.light.y * 0.98f, p.light.z * 0.92f};
    AABB face{ Vec3{-kShaftHalfW - 0.05f, y0, -1.15f}, Vec3{kShaftHalfW + 0.05f, y1, -0.80f} };
    pushBox(out, face, faceCol);
    if(castle){
      Vec3 seam{0.52f, 0.57f, 0.64f};
      for(int row = 0; row < 16; ++row){
        float yy = y0 + 0.62f * (float)row;
        AABB hline{ Vec3{-kShaftHalfW, yy - 0.022f, -0.79f}, Vec3{kShaftHalfW, yy + 0.022f, -0.74f} };
        pushBox(out, hline, seam);
        float off = (row & 1) ? 0.45f : 0.0f;
        for(float vx = -kShaftHalfW + 0.45f + off; vx < kShaftHalfW; vx += 0.9f){
          AABB vline{ Vec3{vx - 0.022f, yy, -0.79f}, Vec3{vx + 0.022f, yy + 0.62f, -0.74f} };
          pushBox(out, vline, seam);
        }
      }
      // Moss: irregular blobs hanging from the joints, in two greens, not rectangles on the face.
      for(int m = 0; m < 9; ++m){
        float mx = -3.0f + 0.75f * (float)((index * 13 + m * 11) % 9);
        float my = y0 + 0.62f * (float)((index * 5 + m * 3) % 16);
        float mr = 0.09f + 0.07f * (float)((index + m) % 3);
        Vec3 mg = (m & 1) ? Vec3{0.34f, 0.62f, 0.30f} : Vec3{0.25f, 0.50f, 0.25f};
        pushBlob(out, mx, my - mr * 0.7f, -0.70f, mr, mg);
        if(m % 3 == 0) pushBlob(out, mx + mr * 0.8f, my - mr * 1.6f, -0.70f, mr * 0.7f, mg);
      }
    }
    // The face stays flat. Tiled rectangles across it read as a bad texture; the reference's column
    // is one saturated green with clumped shading at the edges only.
  }

  // The height marker: every chunk base is a multiple of 10 m, so the line and its painted number
  // land on 10 m intervals. It sits in front of the face and behind the climber, so it reads as
  // painted on the column.
  {
    Vec3 ink{0.16f, 0.09f, 0.04f}, paint{0.99f, 0.95f, 0.80f};
    for(float x = -8.6f; x < 8.6f; x += 0.64f){
      AABB d{ Vec3{x, y0 - 0.05f, -0.62f}, Vec3{x + 0.36f, y0 + 0.05f, -0.54f} };
      pushBox(out, d, ink);
    }
    // dark outline behind, light fill in front: on a dark green face a single pale pass was a ghost
    pushNumber(out, -2.66f, y0 + 0.40f, 0.345f, index * 10, ink, -0.03f);
    pushNumber(out, -2.62f, y0 + 0.44f, 0.30f, index * 10, paint, 0.0f);
    // The flagpole that stands on every ten-metre line in the footage: dark shaft, pale cap, magenta
    // pennant. World geometry on the face, behind the climber.
    {
      float fx = -2.55f;
      AABB staff{ Vec3{fx - 0.07f, y0 - 0.15f, -0.55f}, Vec3{fx + 0.07f, y0 + 1.55f, -0.30f} };
      pushBox(out, staff, Vec3{0.20f, 0.14f, 0.10f});
      AABB cap{ Vec3{fx - 0.12f, y0 + 1.50f, -0.58f}, Vec3{fx + 0.12f, y0 + 1.66f, -0.27f} };
      pushBox(out, cap, Vec3{0.86f, 0.80f, 0.66f});
      Vec3 p0{ fx + 0.06f, y0 + 1.52f, -0.42f };
      Vec3 p1{ fx + 0.06f, y0 + 1.16f, -0.42f };
      Vec3 p2{ fx + 0.80f, y0 + 1.36f, -0.42f };
      pushTri(out, p0, p1, p2, Vec3{0.86f, 0.24f, 0.62f});
    }
  }
  // no horizontal bars on the wall: a bright bar reads as a ledge you can land on, and in this game
  // landing on the wrong thing kills you, so the face stays clear
}

// Two layers of scenery behind the well. They sit at different depths, so the perspective camera
// gives real parallax for free: the far layer barely moves, the near layer moves a lot.
void pushBackdrop(std::vector<SceneVertex>& out, float y0, float y1, int index){
  const float zFar = -24.0f, zNear = -9.5f;
  // both layers sit outside the well, so the shaft itself stays open sky and stays readable
  // No cloud geometry inside the play column. A shape floating in the shaft reads as a ledge you
  // can land on, and this game kills you for landing on the wrong thing, so the sky stays clean
  // and the only things in the column are walls, hazards and coins. Interest comes from the tree
  // crowns at the sides, which sit outside the play line.
  for(int i = 0; i < 2; ++i){
    float side = (i % 2) ? 1.0f : -1.0f;
    float cx = side * (9.6f + 1.8f * (float)((index * 7 + i * 3) % 3));
    float rad = 1.9f + 0.7f * (float)((index + i * 2) % 3);
    float cy = y0 + (y1 - y0) * 0.30f + rad * 0.4f;
    // a crown of overlapping circles rather than stacked boxes
    bool cas = Shaft::themeForIndex(index) == 1;
    Vec3 crownA = cas ? Vec3{0.68f, 0.74f, 0.81f} : Vec3{0.13f, 0.52f, 0.48f};
    Vec3 crownB = cas ? Vec3{0.78f, 0.83f, 0.89f} : Vec3{0.17f, 0.60f, 0.55f};
    Vec3 crownC = cas ? Vec3{0.58f, 0.64f, 0.72f} : Vec3{0.12f, 0.47f, 0.44f};
    pushBlob(out, cx, cy, zNear, rad * 0.78f, crownA);
    pushBlob(out, cx + rad * 0.46f, cy + rad * 0.22f, zNear, rad * 0.52f, crownB);
    pushBlob(out, cx - rad * 0.48f, cy + rad * 0.16f, zNear, rad * 0.50f, crownC);
    pushBlob(out, cx - rad * 0.10f, cy + rad * 0.52f, zNear, rad * 0.44f, crownB);
    pushBlob(out, cx + rad * 0.22f, cy - rad * 0.42f, zNear, rad * 0.40f, crownC);
    AABB trunk{ Vec3{cx - 0.20f, y0 - 1.0f, zNear}, Vec3{cx + 0.20f, cy - rad * 0.5f, zNear + 0.3f} };
    pushBox(out, trunk, Vec3{0.52f, 0.38f, 0.24f});
  }
  // Clouds in the sky past the column: white tops with a coral underside, far back so they drift
  // slowly. They stay outside the column, so nothing in the play area can read as a ledge.
  {
    // Small scattered clouds, not one boulder: three lobes at a readable size, kept outside the
    // column so nothing in the play area can read as a ledge.
    float side = (index & 1) ? 1.0f : -1.0f;
    float k1 = (float)((index * 37) % 7) / 6.0f;
    float ccx = side * (7.6f + 3.0f * k1);
    float ccy = y0 + (y1 - y0) * (0.30f + 0.40f * (float)((index * 11) % 5) / 4.0f);
    float crad = 0.62f + 0.22f * k1;
    bool casSky = Shaft::themeForIndex(index) == 1;
    pushBlob(out, ccx, ccy, -8.5f, crad, casSky ? Vec3{1.00f, 0.72f, 0.62f} : Vec3{1.00f, 1.00f, 1.00f});
    pushBlob(out, ccx + crad * 0.90f, ccy - crad * 0.22f, -8.5f, crad * 0.66f,
             Vec3{1.00f, 0.80f, 0.70f});
    pushBlob(out, ccx - crad * 0.85f, ccy - crad * 0.16f, -8.5f, crad * 0.58f,
             Vec3{1.00f, 0.94f, 0.90f});
    pushBlob(out, ccx + crad * 0.30f, ccy + crad * 0.55f, -8.5f, crad * 0.52f,
             Vec3{1.00f, 1.00f, 1.00f});
  }
}

} // namespace

void Trap::update(float dt){
  t += dt;
  switch(kind){
    case TRAP_SAW: {
      // the blade slides up and down its short vertical rail, bolted flat to the column
      by = y + range * std::sin(t * omega + phase);
      angle = t * 7.5f;
      break;
    }
    case TRAP_BEAM: {
      float cycle = std::fmod(t + phase, period);
      if(cycle < 0.0f) cycle += period;
      on = cycle < period * duty;
      break;
    }
    case TRAP_PISTON: {
      float cycle = std::fmod(t + phase, period);
      if(cycle < 0.0f) cycle += period;
      ext = 0.5f - 0.5f * std::cos(6.2831853f * cycle / period);
      break;
    }
    default: break;
  }
}

bool Trap::lethalBox(float& x0, float& x1, float& y0, float& y1) const {
  if(kind == TRAP_SPIKE){
    if(side < 0){ x0 = -kShaftHalfW; x1 = -kShaftHalfW + 0.95f; }
    else        { x0 =  kShaftHalfW - 0.95f; x1 = kShaftHalfW; }
    y0 = y - hh; y1 = y + hh;
    return true;
  }
  if(kind == TRAP_PISTON){
    float reach = 0.30f + ext * 1.35f;
    if(side < 0){ x0 = -kShaftHalfW; x1 = -kShaftHalfW + reach; }
    else        { x0 =  kShaftHalfW - reach; x1 = kShaftHalfW; }
    y0 = y - 0.45f; y1 = y + 0.45f;
    return ext > 0.10f;                 // retracted spikes are not lethal
  }
  if(kind == TRAP_BEAM){
    if(!on) return false;
    x0 = -kShaftHalfW; x1 = kShaftHalfW;
    y0 = y - hh; y1 = y + hh;
    return true;
  }
  return false;
}

bool Trap::lethalCircle(float& cx, float& cy, float& cr) const {
  if(kind != TRAP_SAW) return false;
  cx = x; cy = by; cr = r;
  return true;
}

void Shaft::buildBase(){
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
  // the river far below, so the base of the climb sits in a landscape rather than in nothing
  AABB river{ { -16.0f, -9.2f, -22.0f }, { 16.0f, -7.8f, -13.0f } };
  pushBox(base_, river, Vec3{0.13f, 0.60f, 0.64f});
  AABB bank{ { -16.0f, -7.8f, -22.0f }, { 16.0f, -7.3f, -13.0f } };
  pushBox(base_, bank, Vec3{0.30f, 0.52f, 0.26f});

  // the ground the tower grows out of
  AABB ground{ { -9.0f, -7.6f, z0 - 1.0f }, { 9.0f, -7.0f, z1 + 1.0f } };
  pushBox(base_, ground, Vec3{0.55f, 0.42f, 0.28f});
}

bool Shaft::kickableAt(int side, float y) const {
  if(backdropKickable_) return true;
  if(side == 0) return false;
  for(const auto& c : chunks_){
    if(y < c.y0 - 2.0f || y > c.y1 + 2.0f) continue;
    for(const auto& pg : c.pegs){
      if(pg.side != side) continue;
      if(std::fabs(pg.y - y) <= pg.hh + 0.55f) return true;
    }
  }
  return false;
}

void Shaft::clear(){
  chunks_.clear();
  generated_ = 0;
}

int Shaft::themeForIndex(int){ return g_runTheme; }

void Shaft::setRunTheme(int t){ g_runTheme = (t == 1) ? 1 : 0; }

void Shaft::reset(unsigned seed){
  clear();
  seed_ = seed ? seed : 1u;
  g_runTheme = (seed_ % 2u) ? 1 : 0;   // one theme per run; the level picks it at the start
  buildBase();
  ensure(0.0f, 4);
  // Always a kick surface under the start. Without it the climber has nothing to hold at spawn and
  // falls before the first input, which is a bug whatever we decide about arc length.
  if(!chunks_.empty()){
    Chunk& c0 = chunks_[0];
    for(int sd = 0; sd < 2; ++sd){
      int side = sd ? 1 : -1;
      Peg pg;
      pg.side = side;
      pg.x = (float)side * (kShaftHalfW - 0.45f);
      pg.y = 0.8f;
      pg.hh = 0.50f;
      c0.pegs.push_back(pg);
      float px = pg.x;
      AABB edge{ Vec3{px - 0.26f, 0.25f, -0.40f}, Vec3{px + 0.26f, 1.35f, 0.06f} };
      pushBox(c0.verts, edge, Vec3{0.42f, 0.16f, 0.05f});
      AABB bar{ Vec3{px - 0.21f, 0.30f, -0.36f}, Vec3{px + 0.21f, 1.30f, 0.10f} };
      pushBox(c0.verts, bar, Vec3{1.00f, 0.56f, 0.12f});
    }
  }
}

void Shaft::generate(int index){
  Chunk c;
  c.index = index;
  c.y0 = (float)index * kChunkH;
  c.y1 = c.y0 + kChunkH;
  const Palette& p = paletteFor(index);
  // Kick surfaces: a handful of slim bright pegs scattered on the column face, irregular gaps of
  // 2 to 4 m, inset from the edge so they sit on the green rather than out in the sky. They are
  // grips on a face that is kickable everywhere, so missing one never strands the climber.
  {
    Rng prng((unsigned)(seed_ * 2246822519u) ^ (unsigned)(index * 2654435761u + 7u));
    int n = 3 + prng.i(2);
    float py = c.y0 + 1.0f + prng.f() * 1.6f;
    int side = prng.i(2) ? 1 : -1;
    for(int i = 0; i < n && py < c.y1 - 1.0f; ++i){
      Peg pg;
      pg.side = side;
      pg.x = (float)side * (kShaftHalfW - 0.45f);
      pg.y = py;
      pg.hh = 0.50f;
      c.pegs.push_back(pg);
      float px = pg.x;
      // A flat rounded bar with a darker outline: thin in depth so there is no visible side or top
      // face. A deep box reads as a crate stuck on the wall, which is what it looked like before.
      AABB edge{ Vec3{px - 0.26f, py - 0.62f, -0.28f}, Vec3{px + 0.26f, py + 0.62f, -0.18f} };
      pushBox(c.verts, edge, Vec3{0.42f, 0.16f, 0.05f});
      AABB bar{ Vec3{px - 0.19f, py - 0.55f, -0.17f}, Vec3{px + 0.19f, py + 0.55f, -0.12f} };
      pushBox(c.verts, bar, Vec3{1.00f, 0.56f, 0.12f});
      AABB cap{ Vec3{px - 0.22f, py + 0.45f, -0.17f}, Vec3{px + 0.22f, py + 0.62f, -0.12f} };
      pushBox(c.verts, cap, Vec3{1.00f, 0.60f, 0.16f});
      side = -side;
      py += 2.0f + prng.f() * 2.0f;
    }
  }
  pushBackdrop(c.verts, c.y0, c.y1, index);
  pushWallBand(c.verts, c.y0, c.y1, p, index);

  Rng rng((unsigned)(seed_ * 2654435761u) ^ (unsigned)(index * 40503u + 17u));
  int count = hazardCount(index);
  float speed = hazardSpeedScale(index);
  float lastY = c.y0 - 100.0f;
  for(int i = 0; i < count; ++i){
    float y = c.y0 + 2.4f + rng.f() * (kChunkH - 5.4f);
    if(y - lastY < 3.2f) y = lastY + 3.2f;
    if(y > c.y1 - 1.4f) break;
    lastY = y;

    Trap t;
    // Every hazard is a circular saw on a short vertical rail bolted flat to the column, with the
    // disc sliding up and down it. No bare rails, no floating spikes, no cross-shaft bars.
    t.kind = TRAP_SAW;
    t.y = y;
    t.side = (rng.i(2) ? 1 : -1);
    t.x = (float)t.side * (kShaftHalfW - 0.80f);
    t.r = 0.42f;
    t.range = 0.85f + 0.35f * rng.f();
    t.omega = (0.55f + 0.55f * rng.f()) * speed;
    t.phase = rng.f() * 6.2831853f;
    t.by = t.y;
    c.traps.push_back(t);
  }
  // coins: the thing that makes a risky jump worth taking
  int coins = 1 + rng.i(2) + (index > 4 ? 1 : 0);
  for(int i = 0; i < coins; ++i){
    Coin cn;
    cn.x = -2.0f + rng.f() * 4.0f;
    cn.y = c.y0 + 3.0f + rng.f() * (kChunkH - 5.0f);
    c.coins.push_back(cn);
  }
  chunks_.push_back(c);
  generated_ = index + 1;
}

void Shaft::ensure(float y, int aheadChunks){
  int need = (int)std::floor(y / kChunkH) + aheadChunks;
  if(need < 4) need = 4;
  while(generated_ <= need) generate(generated_);
}

void Shaft::update(float dt){
  for(auto& c : chunks_)
    for(auto& t : c.traps) t.update(dt);
}

void Shaft::trim(float y, float behind){
  float cut = y - behind;
  for(size_t i = 0; i < chunks_.size();){
    if(chunks_[i].y1 < cut){
      chunks_.erase(chunks_.begin() + (long)i);
    } else {
      ++i;
    }
  }
}

int Shaft::coinCount() const {
  int n = 0;
  for(const auto& c : chunks_) for(const auto& cn : c.coins) if(!cn.taken) ++n;
  return n;
}

int Shaft::trapCount() const {
  int n = 0;
  for(const auto& c : chunks_) n += (int)c.traps.size();
  return n;
}

bool Shaft::hitsTrap(float x, float y, float radius) const {
  for(const auto& c : chunks_){
    if(y < c.y0 - 3.0f || y > c.y1 + 3.0f) continue;
    for(const auto& t : c.traps){
      float x0, x1, y0, y1;
      if(t.lethalBox(x0, x1, y0, y1) && circleAABB(x, y, radius, x0, x1, y0, y1)) return true;
      float cx, cy, cr;
      if(t.lethalCircle(cx, cy, cr)){
        float dx = x - cx, dy = y - cy;
        float rr = cr + radius;
        if(dx*dx + dy*dy < rr*rr) return true;
      }
    }
  }
  return false;
}

int Shaft::collectCoins(float x, float y, float radius){
  int n = 0;
  for(auto& c : chunks_){
    if(y < c.y0 - 2.0f || y > c.y1 + 2.0f) continue;
    for(auto& cn : c.coins){
      if(cn.taken) continue;
      float dx = cn.x - x, dy = cn.y - y;
      if(dx*dx + dy*dy < (radius + 0.42f) * (radius + 0.42f)){ cn.taken = true; ++n; }
    }
  }
  return n;
}

const Trap* Shaft::nearestTrap(float y, float within) const {
  const Trap* best = nullptr;
  float bestD = within;
  for(const auto& c : chunks_){
    for(const auto& t : c.traps){
      float d = std::fabs(t.y - y);
      if(d < bestD){ bestD = d; best = &t; }
    }
  }
  return best;
}

void Shaft::buildTrapGeometry(const Trap& t, std::vector<SceneVertex>& out){
  const float z0 = -1.55f, z1 = 1.55f;
  // Danger palette: violet and magenta against the greens, cyan against the orange sky. Nothing
  // in the world is these colours except something that can kill you.
  // Blade orange-red, rail near-black with pale dashes, mounts dark metal. The reference's saws are
  // the only warm metal in the scene, so they read as danger without a bright outline.
  Vec3 hot{0.62f, 0.10f, 0.72f};
  Vec3 hotTip{1.0f, 0.99f, 1.0f};
  Vec3 steel{0.92f, 0.36f, 0.20f};
  Vec3 steelDark{0.52f, 0.16f, 0.10f};
  Vec3 railCol{0.13f, 0.13f, 0.16f};
  Vec3 railDash{0.74f, 0.76f, 0.80f};

  if(t.kind == TRAP_SPIKE || t.kind == TRAP_PISTON){
    float reach = (t.kind == TRAP_SPIKE) ? 0.95f : (0.30f + t.ext * 1.35f);
    float s = (float)t.side;
    float baseX = s * kShaftHalfW;
    float tipX = s * (kShaftHalfW - reach);
    float halfH = (t.kind == TRAP_SPIKE) ? t.hh : 0.45f;
    // three teeth along the depth of the well
    for(int i = 0; i < 3; ++i){
      float cz = z0 + (z1 - z0) * ((float)i + 0.5f) / 3.0f;
      float hz = 0.30f;
      Vec3 a{baseX, t.y - halfH, cz - hz};
      Vec3 b{baseX, t.y - halfH, cz + hz};
      Vec3 c{baseX, t.y + halfH, cz + hz};
      Vec3 d{baseX, t.y + halfH, cz - hz};
      Vec3 tip{tipX, t.y, cz};
      pushTri(out, a, b, tip, hot);
      pushTri(out, b, c, tip, hot);
      pushTri(out, c, d, tip, hot);
      pushTri(out, d, a, tip, hot);
      Vec3 tp{tipX + s * 0.02f, t.y, cz};
      pushTri(out, Vec3{tipX, t.y - 0.10f, cz}, Vec3{tipX, t.y + 0.10f, cz}, tp, hotTip);
    }
    // the collar the teeth come out of
    AABB collar{ { baseX - (s > 0 ? 0.10f : -0.02f) - 0.06f, t.y - halfH - 0.10f, z0 },
                 { baseX + (s > 0 ? 0.02f : -0.10f) + 0.06f, t.y + halfH + 0.10f, z1 } };
    pushBox(out, collar, steelDark);
  } else if(t.kind == TRAP_SAW){
    // A short vertical rail bolted flat to the column, with the disc sliding up and down it. A rail
    // with no disc on it never exists: the rail is only ever drawn as part of its saw.
    float railTop = t.y + t.range + 0.34f, railBot = t.y - t.range - 0.34f;
    AABB rail{ { t.x - 0.17f, railBot, -0.60f }, { t.x + 0.17f, railTop, -0.34f } };
    pushBox(out, rail, railCol);
    int nd = (int)((railTop - railBot) / 0.22f);
    if(nd < 3) nd = 3;
    if(nd > 14) nd = 14;
    for(int i = 0; i < nd; ++i){
      float yy = railBot + 0.10f + (railTop - railBot - 0.20f) * (float)i / (float)(nd - 1);
      AABB dd{ { t.x - 0.10f, yy - 0.055f, -0.33f }, { t.x + 0.10f, yy + 0.055f, -0.26f } };
      pushBox(out, dd, railDash);
    }
    const int N = 12;
    float r = t.r;
    float cyb = t.by;
    for(int i = 0; i < N; ++i){
      float a0 = t.angle + 6.2831853f * (float)i / (float)N;
      float a1 = t.angle + 6.2831853f * (float)(i + 1) / (float)N;
      Vec3 c0{ t.x + std::cos(a0) * r, cyb + std::sin(a0) * r, 0.0f };
      Vec3 c1{ t.x + std::cos(a1) * r, cyb + std::sin(a1) * r, 0.0f };
      Vec3 f0{ c0.x, c0.y, 0.20f }, f1{ c1.x, c1.y, 0.20f };
      Vec3 b0{ c0.x, c0.y, -0.20f }, b1{ c1.x, c1.y, -0.20f };
      Vec3 hf{ t.x, cyb, 0.20f }, hb{ t.x, cyb, -0.20f };
      pushTri(out, f0, f1, hf, steel);
      pushTri(out, b1, b0, hb, steelDark);
      pushTri(out, f0, b0, b1, steelDark);
      pushTri(out, f0, b1, f1, steelDark);
      if((i & 1) == 0){
        float am = 0.5f * (a0 + a1);
        Vec3 tip{ t.x + std::cos(am) * (r + 0.16f), cyb + std::sin(am) * (r + 0.16f), 0.0f };
        pushTri(out, Vec3{f0.x, f0.y, 0.14f}, Vec3{f1.x, f1.y, 0.14f}, tip, steel);
        pushTri(out, Vec3{f0.x, f0.y, -0.14f}, tip, Vec3{f1.x, f1.y, -0.14f}, steel);
      }
    }
  } else if(t.kind == TRAP_BEAM){
    // A dark striped rail laid across the shaft with a row of small saws on it. The rail and its
    // mounts are always drawn so the threat is never a surprise. The saws cover the whole span, so
    // what is drawn is exactly what kills you.
    AABB e0{ { -kShaftHalfW, t.y - 0.30f, -0.70f }, { -kShaftHalfW + 0.34f, t.y + 0.30f, -0.10f } };
    AABB e1{ {  kShaftHalfW - 0.34f, t.y - 0.30f, -0.70f }, { kShaftHalfW, t.y + 0.30f, -0.10f } };
    pushBox(out, e0, Vec3{0.26f, 0.26f, 0.30f});
    pushBox(out, e1, Vec3{0.26f, 0.26f, 0.30f});
    AABB rail{ { -kShaftHalfW + 0.30f, t.y - 0.17f, -0.66f }, { kShaftHalfW - 0.30f, t.y + 0.17f, -0.38f } };
    pushBox(out, rail, railCol);
    for(int i = 0; i < 13; ++i){
      float dx = -kShaftHalfW + 0.42f + (2.0f * kShaftHalfW - 0.84f) * (float)i / 12.0f;
      AABB dd{ { dx - 0.085f, t.y - 0.085f, -0.37f }, { dx + 0.085f, t.y + 0.085f, -0.30f } };
      pushBox(out, dd, railDash);
    }
    if(t.on){
      const int blades = 5, N = 9;
      float r = 0.34f;
      for(int b = 0; b < blades; ++b){
        float cx = -kShaftHalfW + 0.62f + (2.0f * kShaftHalfW - 1.24f) * (float)b / (float)(blades - 1);
        for(int i = 0; i < N; ++i){
          float a0 = t.t * 9.0f + 6.2831853f * (float)i / (float)N;
          float a1 = t.t * 9.0f + 6.2831853f * (float)(i + 1) / (float)N;
          Vec3 c0{ cx + std::cos(a0) * r, t.y + std::sin(a0) * r, 0.0f };
          Vec3 c1{ cx + std::cos(a1) * r, t.y + std::sin(a1) * r, 0.0f };
          Vec3 f0{ c0.x, c0.y, 0.20f }, f1{ c1.x, c1.y, 0.20f };
          Vec3 b0v{ c0.x, c0.y, -0.20f }, b1v{ c1.x, c1.y, -0.20f };
          Vec3 hf{ cx, t.y, 0.20f }, hb{ cx, t.y, -0.20f };
          pushTri(out, f0, f1, hf, steel);
          pushTri(out, b1v, b0v, hb, steelDark);
          pushTri(out, f0, b0v, b1v, steelDark);
          pushTri(out, f0, b1v, f1, steelDark);
        }
      }
    }
  }
}

} // namespace sky
