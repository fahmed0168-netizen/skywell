#pragma once
// The shaft: the climbing well itself. Geometry is generated in 10 m chunks as the player rises,
// each chunk carries its own hazards, and every hazard is animated from a single time value so a
// run is reproducible from its seed.
#include <vector>
#include "../core/math.h"
#include "../render/renderer.h"

namespace sky {

// Tuning that the physics, the generator and the tests all share.
constexpr float kShaftHalfW  = 4.0f;    // inner face of each wall, in metres
constexpr float kPlayerRadius = 0.34f;
constexpr float kChunkH      = 10.0f;
constexpr float kGravity     = 26.0f;
constexpr float kKickVX      = 13.0f;
constexpr float kKickVY      = 11.0f;
constexpr float kFlipVY      = 7.0f;
constexpr float kSlideSpeed  = 3.0f;
constexpr float kMaxFall     = 22.0f;
constexpr float kCamDist     = 12.0f;
constexpr float kFovYDeg     = 50.0f;
constexpr float kDeathDrop   = 5.8f;    // metres below the camera centre that ends a run

enum TrapKind {
  TRAP_SPIKE   = 0,   // static spikes on a wall face
  TRAP_SAW     = 1,   // a spinning blade sweeping across the shaft
  TRAP_BEAM    = 2,   // a beam that blinks across the shaft
  TRAP_PISTON  = 3,   // spikes that stab out of a wall and retract
  TRAP_KINDS   = 4
};

struct Trap {
  int   kind = TRAP_SPIKE;
  int   side = -1;         // -1 left wall, +1 right wall, 0 centre
  float y = 0.0f;          // height of the hazard centre
  float x = 0.0f;          // current centre x (saws move)
  float hw = 0.0f;         // half extents of the lethal box (spikes, beams)
  float hh = 0.0f;
  float r = 0.55f;         // saw radius
  float range = 2.2f;      // saw sweep half range
  float omega = 1.0f;      // angular rate of the animation
  float period = 2.0f;     // beam / piston cycle
  float duty = 0.55f;      // beam on fraction
  float phase = 0.0f;
  float t = 0.0f;          // local animation clock
  float angle = 0.0f;      // saw spin
  bool  on = true;         // beam state
  float ext = 0.0f;        // piston extension 0..1

  void update(float dt);
  // Lethal box in world space for this instant; returns false when the hazard is harmless now.
  bool lethalBox(float& x0, float& x1, float& y0, float& y1) const;
  bool lethalCircle(float& cx, float& cy, float& cr) const;
};

struct Chunk {
  int   index = 0;
  float y0 = 0.0f, y1 = 0.0f;
  std::vector<SceneVertex> verts;     // merged static geometry
  std::vector<Trap> traps;
  Mesh  mesh;
  bool  uploaded = false;
};

class Shaft {
public:
  void reset(unsigned seed);
  void clear();                                   // drops geometry and frees meshes through the app
  void ensure(float y, int aheadChunks = 6);      // generate every chunk up to y + ahead*10
  void update(float dt);                          // animate hazards
  void trim(float y, float behind = 30.0f);       // forget chunks well below the player

  bool hitsTrap(float x, float y, float radius) const;
  const Trap* nearestTrap(float y, float within) const;

  const std::vector<Chunk>& chunks() const { return chunks_; }
  std::vector<Chunk>& chunks() { return chunks_; }
  unsigned seed() const { return seed_; }
  int chunkCount() const { return (int)chunks_.size(); }
  int trapCount() const;
  // The bottom of the well, drawn once and never regenerated.
  const std::vector<SceneVertex>& base() const { return base_; }

  static void buildTrapGeometry(const Trap& t, std::vector<SceneVertex>& out);

private:
  unsigned seed_ = 1;
  std::vector<Chunk> chunks_;
  std::vector<SceneVertex> base_;
  int generated_ = 0;
  void generate(int index);
  void buildBase();
};

// Deterministic little RNG: same seed and chunk index give the same hazards on every machine.
struct Rng {
  unsigned s;
  explicit Rng(unsigned seed) : s(seed ? seed : 0x9e3779b9u) {}
  unsigned next(){ s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  float f(){ return (float)(next() & 0xffffff) / 16777216.0f; }
  int   i(int n){ return n > 0 ? (int)(next() % (unsigned)n) : 0; }
};

} // namespace sky
