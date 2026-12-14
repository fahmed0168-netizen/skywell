#pragma once
// The climber. One controller, one fixed timestep, no engine: gravity, a wall kick, a backflip
// that buys height, and a slow slide down the wall when you hesitate.
#include "../core/math.h"

namespace sky {

struct Player {
  Vec2 pos;                 // centre of the body, metres
  Vec2 vel;
  int   wall = -1;          // -1 on the left wall, +1 on the right wall, 0 in the air
  float spin = 0.0f;        // radians, for the backflip
  float spinVel = 0.0f;
  int   flips = 1;          // backflips left before the next wall contact
  bool  alive = true;
  bool  started = false;    // before the first kick the climber holds on instead of sliding
  float maxY = 0.0f;
  float airTime = 0.0f;
  float kickLock = 0.0f;    // ignores the wall just left for a moment
  float animPhase = 0.0f;
  float lean = 0.0f;        // cosmetic tilt, radians
  int   kicks = 0;
  int   flipCount = 0;

  // Events for this step, cleared at the top of every step.
  bool evKick = false;
  bool evFlip = false;
  bool evGrab = false;

  void reset(float startY = 0.0f, int startWall = -1);
  void step(float dt, bool kickPressed);
  bool hitsTrap(const class Shaft& shaft) const;
  float height() const { return maxY; }
  bool attached() const { return wall != 0; }
};

} // namespace sky
