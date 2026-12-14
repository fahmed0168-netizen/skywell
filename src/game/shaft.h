#pragma once
// The shaft: the climbing well itself. Geometry is generated in 10 m chunks as the player rises,
// each chunk carries its own hazards, and every hazard is animated from a single time value so a
// run is reproducible from its seed.
#include <vector>
#include "../core/math.h"
#include "../render/renderer.h"
#include "player.h"

namespace sky {

// Tuning that the physics, the generator and the tests all share.
constexpr float kChunkH      = 10.0f;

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
  float by = 0.0f;         // blade centre height on its rail (saws slide vertically)

  void update(float dt);
  // Lethal box in world space for this instant; returns false when the hazard is harmless now.
  bool lethalBox(float& x0, float& x1, float& y0, float& y1) const;
  bool lethalCircle(float& cx, float& cy, float& cr) const;
};

// A kick surface. Collision lives here, on surface objects, not on the green column: the column is
// painted backdrop. If the answer ever comes back that the green is also kickable, flip
// Shaft::setBackdropKickable(true) instead of rewriting the level.
struct Peg {
  int   side = -1;        // -1 left, +1 right
  float x = 0.0f;         // face x
  float y = 0.0f;         // centre height
  float hh = 0.60f;       // half height of the kickable span
};

struct Coin {
  float x = 0.0f, y = 0.0f;
  bool taken = false;
};

struct Chunk {
  int   index = 0;
  float y0 = 0.0f, y1 = 0.0f;
  std::vector<SceneVertex> verts;     // merged static geometry
  std::vector<Trap> traps;
  std::vector<Peg>  pegs;
  std::vector<Coin> coins;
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
  // Is there a kick surface at this height on this side? This is the only place the controller asks.
  bool kickableAt(int side, float y) const;
  // 0 = jungle, 1 = castle. Themes alternate every two chunks (20 m) as you climb.
  static int themeForIndex(int index);   // one theme per run, set when the level starts
  static void setRunTheme(int t);
  int themeAt(float y) const { int i = (int)(y / kChunkH); if(i < 0) i = 0; return themeForIndex(i); }
  void setBackdropKickable(bool on) { backdropKickable_ = on; }
  bool backdropKickable() const { return backdropKickable_; }
  int  collectCoins(float x, float y, float radius);   // marks them taken, returns how many
  const Trap* nearestTrap(float y, float within) const;

  const std::vector<Chunk>& chunks() const { return chunks_; }
  std::vector<Chunk>& chunks() { return chunks_; }
  unsigned seed() const { return seed_; }
  int chunkCount() const { return (int)chunks_.size(); }
  int trapCount() const;
  int coinCount() const;   // coins still in the shaft
  // The bottom of the well, drawn once and never regenerated.
  const std::vector<SceneVertex>& base() const { return base_; }

  static void buildTrapGeometry(const Trap& t, std::vector<SceneVertex>& out);

private:
  unsigned seed_ = 1;
  bool backdropKickable_ = true;    // the green face is kickable everywhere; pegs are extra grips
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
