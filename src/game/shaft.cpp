#include "shaft.h"
#include "../core/log.h"
#include <cmath>
#include <cstring>

namespace sky {

namespace {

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
  // shallow in z on purpose: the camera looks straight down the shaft, and a deep wall would put
  // its front face much closer to the camera than the play line, which makes the well look narrow
  const float z0 = -0.9f, z1 = 0.9f;
  // warm rock behind the leaves, so the wall has body where the clumps part
  AABB l{ { -kShaftHalfW - t, y0, z0 }, { -kShaftHalfW - 0.02f, y1, z1 } };
  AABB r{ {  kShaftHalfW + 0.02f, y0, z0 }, {  kShaftHalfW + t, y1, z1 } };
  pushBox(out, l, Vec3{0.87f, 0.78f, 0.62f});
  pushBox(out, r, Vec3{0.89f, 0.80f, 0.64f});

  // big rounded foliage clumps along the face, always just outside the play line
  for(int i = 0; i < 5; ++i){
    float cy = y0 + (y1 - y0) * ((float)i + 0.5f) / 5.0f;
    float k = (float)((index * 31 + i * 17) % 7) / 6.0f;
    float rad = 0.85f + 0.75f * k;
    Vec3 leaf = (i & 1) ? p.light : p.dark;
    // the clumps sit strictly outside the play line: a blob whose inner edge crossed it would
    // draw over the climber, which is exactly what made the character hard to see
    pushBlob(out, -kShaftHalfW - rad * 1.02f, cy, 0.0f, rad, leaf);
    pushBlob(out,  kShaftHalfW + rad * 1.02f, cy, 0.0f, rad, leaf);
    pushBlob(out, -kShaftHalfW - rad * 1.95f, cy + 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));
    pushBlob(out,  kShaftHalfW + rad * 1.95f, cy - 0.5f, -0.6f, rad * 0.75f, shade(leaf, 0.72f));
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
  const float zFar = -24.0f, zNear = -9.5f;
  // both layers sit outside the well, so the shaft itself stays open sky and stays readable
  // clouds: small and far, so they read as sky rather than as rock
  for(int i = 0; i < 4; ++i){
    float cx = -6.0f + 4.0f * (float)i + (float)((index * 11 + i * 7) % 5) - 2.0f;
    float cy = y0 + (y1 - y0) * (0.25f + 0.5f * (float)((index + i) % 3));
    float rad = 0.9f + 0.5f * (float)((index * 3 + i) % 3);
    pushBlob(out, cx, cy, -20.0f, rad, Vec3{1.0f, 0.99f, 0.97f});
    pushBlob(out, cx + rad * 1.1f, cy - rad * 0.2f, -20.2f, rad * 0.7f, Vec3{1.0f, 0.99f, 0.96f});
  }
  for(int i = 0; i < 4; ++i){
    float side = (i % 2) ? 1.0f : -1.0f;
    float cx = side * (6.6f + 1.9f * (float)((index * 7 + i * 3) % 4));
    float rad = 2.1f + 0.6f * (float)((index + i * 2) % 3);
    pushBlob(out, cx, y0 + (y1 - y0) * 0.35f + rad * 0.3f, zNear, rad, Vec3{0.16f, 0.55f, 0.50f});
    AABB trunk{ Vec3{cx - 0.22f, y0, zNear}, Vec3{cx + 0.22f, y0 + (y1 - y0) * 0.45f, zNear + 0.3f} };
    pushBox(out, trunk, Vec3{0.55f, 0.40f, 0.26f});
  }
}

} // namespace

void Trap::update(float dt){
  t += dt;
  switch(kind){
    case TRAP_SAW: {
      x = range * std::sin(t * omega + phase);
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
  cx = x; cy = y; cr = r;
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
  // the ground the tower grows out of
  AABB ground{ { -9.0f, -7.6f, z0 - 1.0f }, { 9.0f, -7.0f, z1 + 1.0f } };
  pushBox(base_, ground, Vec3{0.55f, 0.42f, 0.28f});
}

void Shaft::clear(){
  chunks_.clear();
  generated_ = 0;
}

void Shaft::reset(unsigned seed){
  clear();
  seed_ = seed ? seed : 1u;
  buildBase();
  ensure(0.0f, 4);
}

void Shaft::generate(int index){
  Chunk c;
  c.index = index;
  c.y0 = (float)index * kChunkH;
  c.y1 = c.y0 + kChunkH;
  const Palette& p = paletteFor(index);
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
    int pick = rng.i(10);
    if(pick < 4)      t.kind = TRAP_SPIKE;
    else if(pick < 7) t.kind = TRAP_SAW;
    else if(pick < 9) t.kind = TRAP_BEAM;
    else              t.kind = TRAP_PISTON;
    // the first hazards in the well are centre-shaft only: saws and beams you can see coming and
    // time. Wall-mounted hazards only appear once the rhythm is established, at 40 m.
    if(index <= 3 && (t.kind == TRAP_SPIKE || t.kind == TRAP_PISTON))
      t.kind = (rng.i(2) ? TRAP_SAW : TRAP_BEAM);

    t.y = y;
    t.phase = rng.f() * 6.2831853f;
    if(t.kind == TRAP_SPIKE){
      t.side = rng.i(2) ? 1 : -1;
      t.hh = 0.55f;
      t.x = (float)t.side * kShaftHalfW;
    } else if(t.kind == TRAP_PISTON){
      t.side = rng.i(2) ? 1 : -1;
      t.x = (float)t.side * kShaftHalfW;
      t.period = 2.2f - 0.5f * speed;
      t.omega = 6.2831853f / t.period;
    } else if(t.kind == TRAP_SAW){
      t.side = 0;
      t.r = 0.52f;
      t.range = 1.4f + rng.f() * 1.1f;
      t.omega = (0.55f + 0.55f * rng.f()) * speed;
      t.x = t.range * std::sin(t.phase);
    } else {
      t.side = 0;
      t.hh = 0.10f;
      t.period = 2.4f - 0.7f * speed + 0.5f * rng.f();
      t.duty = 0.42f + 0.16f * rng.f();
      t.on = true;
    }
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
  Vec3 hot{0.62f, 0.10f, 0.72f};
  Vec3 hotTip{1.0f, 0.99f, 1.0f};
  Vec3 steel{0.52f, 0.16f, 0.70f};
  Vec3 steelDark{0.30f, 0.06f, 0.42f};
  Vec3 beamCol{0.10f, 0.92f, 0.96f};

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
    const int N = 12;
    float r = t.r;
    for(int i = 0; i < N; ++i){
      float a0 = t.angle + 6.2831853f * (float)i / (float)N;
      float a1 = t.angle + 6.2831853f * (float)(i + 1) / (float)N;
      Vec3 c0{ t.x + std::cos(a0) * r, t.y + std::sin(a0) * r, 0.0f };
      Vec3 c1{ t.x + std::cos(a1) * r, t.y + std::sin(a1) * r, 0.0f };
      Vec3 f0{ c0.x, c0.y, 0.14f }, f1{ c1.x, c1.y, 0.14f };
      Vec3 b0{ c0.x, c0.y, -0.14f }, b1{ c1.x, c1.y, -0.14f };
      Vec3 hubF{ t.x, t.y, 0.14f }, hubB{ t.x, t.y, -0.14f };
      pushTri(out, f0, f1, hubF, steel);
      pushTri(out, b1, b0, hubB, steelDark);
      pushTri(out, f0, b0, b1, steelDark);
      pushTri(out, f0, b1, f1, steelDark);
      // a tooth sticking out of every other rim segment
      if((i & 1) == 0){
        float am = 0.5f * (a0 + a1);
        Vec3 tip{ t.x + std::cos(am) * (r + 0.18f), t.y + std::sin(am) * (r + 0.18f), 0.0f };
        pushTri(out, Vec3{f0.x, f0.y, 0.10f}, Vec3{f1.x, f1.y, 0.10f}, tip, steel);
        pushTri(out, Vec3{f0.x, f0.y, -0.10f}, tip, Vec3{f1.x, f1.y, -0.10f}, steel);
      }
    }
  } else if(t.kind == TRAP_BEAM){
    // Emitters are chunky housings on both walls and are always drawn, so the beam is never a
    // surprise. The beam itself is a fence of thin bars with the shaft visible between them: a
    // solid slab read as a platform you could stand on, which is exactly what it is not.
    AABB e0{ { -kShaftHalfW, t.y - 0.30f, z0 + 0.1f }, { -kShaftHalfW + 0.42f, t.y + 0.30f, z1 - 0.1f } };
    AABB e1{ {  kShaftHalfW - 0.42f, t.y - 0.30f, z0 + 0.1f }, { kShaftHalfW, t.y + 0.30f, z1 - 0.1f } };
    pushBox(out, e0, steelDark);
    pushBox(out, e1, steelDark);
    if(t.on){
      float pulse = 0.78f + 0.22f * std::sin(t.t * 15.0f);
      Vec3 bc{ beamCol.x * pulse, beamCol.y * pulse, beamCol.z * pulse };
      const int bars = 9;
      for(int i = 0; i < bars; ++i){
        float x = -kShaftHalfW + 0.55f + (2.0f * kShaftHalfW - 1.1f) * (float)i / (float)(bars - 1);
        float hh = 0.26f + 0.05f * std::sin(t.t * 15.0f + (float)i);
        AABB bar{ { x - 0.055f, t.y - hh, z0 + 0.35f }, { x + 0.055f, t.y + hh, z1 - 0.35f } };
        pushBox(out, bar, bc);
        AABB tip{ { x - 0.075f, t.y - hh - 0.06f, z0 + 0.5f }, { x + 0.075f, t.y + hh + 0.06f, z1 - 0.5f } };
        pushBox(out, tip, Vec3{0.85f, 1.0f, 1.0f});
      }
      // the core the bars hang off, so it reads as one thing
      AABB core{ { -kShaftHalfW + 0.42f, t.y - 0.035f, z0 + 0.45f },
                 {  kShaftHalfW - 0.42f, t.y + 0.035f, z1 - 0.45f } };
      pushBox(out, core, Vec3{0.90f, 1.0f, 1.0f});
    }
  }
}

} // namespace sky
