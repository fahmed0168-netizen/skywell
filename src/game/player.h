#pragma once
// The climber. Cling to a wall, charge a jump, fly to the other wall. Tap in the air and the
// backflip reverses you onto the wall you came from, higher than you left it.
#include "../core/math.h"

namespace sky {

// Tuning shared by the controller, the generator and the tests.
constexpr float kShaftHalfW   = 3.6f;    // inner face of each play wall
constexpr float kPlayerRadius = 0.34f;
constexpr float kGravity      = 30.0f;
constexpr float kMaxFall      = 24.0f;
constexpr float kJumpVXMin    = 8.0f;    // a tap
constexpr float kJumpVXMax    = 14.0f;   // a full hold
constexpr float kJumpVYMin    = 9.0f;
constexpr float kJumpVYMax    = 15.0f;
constexpr float kChargeMax    = 0.42f;   // seconds of hold for a full power jump
constexpr float kFlipBoost    = 12.0f;    // the backflip's extra push
constexpr float kClingSlideAt = 2.4f;    // cling longer than this and you start sliding
constexpr float kClingSlide   = 2.6f;    // m/s once you start sliding
constexpr float kCamDist      = 10.5f;
constexpr float kFovYDeg      = 50.0f;
constexpr float kDeathDrop    = 5.4f;    // metres below the camera centre that ends a run

struct Player {
  Vec2 pos;                 // body centre
  Vec2 vel;
  int   wall = -1;          // -1 left, +1 right, 0 in the air
  bool  alive = true;
  bool  charging = false;   // a press is down and the jump has not been released yet
  // The app points this at the shaft. Kick surfaces are data, so the controller never assumes a
  // continuous wall: if no surface is here, there is nothing to hold on to.
  bool (*kickable)(void* ctx, int side, float y) = nullptr;
  void* kickCtx = nullptr;
  bool canKick(int side) const { return kickable ? kickable(kickCtx, side, pos.y) : true; }
  float charge = 0.0f;      // seconds held, clamped to kChargeMax
  float clingTime = 0.0f;
  float airTime = 0.0f;
  float maxY = 0.0f;
  float spin = 0.0f;        // backflip rotation, radians
  float spinVel = 0.0f;
  int   flipsLeft = 1;
  int   jumps = 0;
  int   flips = 0;
  int   coins = 0;
  int   originWall = -1;    // the wall this jump started from
  float lean = 0.0f;

  // events for the caller, cleared every step
  bool evJump = false;
  bool evFlip = false;
  bool evCling = false;
  bool evSlide = false;

  void reset(float startY = 0.0f, int startWall = -1);
  // press: the button went down this step. release: it came up. held: it is down.
  void step(float dt, bool press, bool release, bool held);
  float jumpPower() const { return clampf(charge / kChargeMax, 0.0f, 1.0f); }
  bool attached() const { return wall != 0; }
};

} // namespace sky
