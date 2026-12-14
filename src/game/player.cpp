#include "player.h"
#include <cmath>

namespace sky {

void Player::reset(float startY, int startWall){
  pos = Vec2((float)startWall * (kShaftHalfW - kPlayerRadius), startY);
  vel = Vec2(0.0f, 0.0f);
  wall = startWall;
  originWall = startWall;
  alive = true;
  charging = false;
  charge = 0.0f;
  clingTime = 0.0f;
  airTime = 0.0f;
  maxY = startY;
  spin = 0.0f;
  spinVel = 0.0f;
  flipsLeft = 1;
  jumps = 0;
  flips = 0;
  coins = 0;
  lean = 0.0f;
  evJump = evFlip = evCling = evSlide = false;
}

void Player::step(float dt, bool press, bool release, bool held){
  evJump = evFlip = evCling = evSlide = false;
  if(!alive) return;

  const float lim = kShaftHalfW - kPlayerRadius;

  if(wall != 0 && !canKick(wall)){
    // there is no peg at this height: nothing to hold, so he keeps falling
    wall = 0;
    clingTime = 0.0f;
    airTime = 0.0f;
    flipsLeft = 1;
  }
  if(wall != 0){
    // ---- clinging ----
    clingTime += dt;
    airTime = 0.0f;
    vel.x = 0.0f;
    pos.x = (float)wall * lim;
    if(clingTime > kClingSlideAt){
      if(!evSlide && clingTime < kClingSlideAt + dt * 1.5f) evSlide = true;
      vel.y = -kClingSlide;
    } else {
      vel.y = 0.0f;
    }
    pos.y += vel.y * dt;

    if(press){
      charging = true;
      charge = 0.0f;
    }
    if(charging && held) charge = clampf(charge + dt, 0.0f, kChargeMax);
    if(charging && (release || !held)){
      float c = jumpPower();
      vel.x = -(float)wall * lerpf(kJumpVXMin, kJumpVXMax, c);
      vel.y = lerpf(kJumpVYMin, kJumpVYMax, c);
      originWall = wall;
      wall = 0;
      charging = false;
      charge = 0.0f;
      clingTime = 0.0f;
      airTime = 0.0f;
      flipsLeft = 1;
      ++jumps;
      evJump = true;
    }
  } else {
    // ---- in the air ----
    airTime += dt;
    if(press && flipsLeft > 0 && airTime > 0.0f){
      // The backflip: reverse direction and add the push. Done early it puts you back on the
      // wall you left, a little higher. Done late it lands there much higher. If you are too far
      // out to make it back, you fall, which is the risk the move carries.
      vel.x = -vel.x * 1.05f;
      vel.y = vel.y * 0.25f + kFlipBoost;
      flipsLeft = 0;
      spinVel = (vel.x > 0.0f ? 1.0f : -1.0f) * 11.0f;
      ++flips;
      evFlip = true;
    }
    vel.y -= kGravity * dt;
    if(vel.y < -kMaxFall) vel.y = -kMaxFall;
    pos.x += vel.x * dt;
    pos.y += vel.y * dt;

    // arriving at a wall means clinging to it, not bouncing off it
    if(pos.x <= -lim && vel.x < 0.0f){
      pos.x = -lim;
      if(kickable && !kickable(kickCtx, -1, pos.y)){ vel.x = 0.0f; pos.x = -lim + 0.01f; }
      else { wall = -1;
      vel.x = 0.0f;
      vel.y = 0.0f;
      clingTime = 0.0f;
      airTime = 0.0f;
      flipsLeft = 1;
      spin = 0.0f;
      spinVel = 0.0f;
      evCling = true; }
    } else if(pos.x >= lim && vel.x > 0.0f){
      pos.x = lim;
      if(kickable && !kickable(kickCtx, 1, pos.y)){ vel.x = 0.0f; pos.x = lim - 0.01f; }
      else { wall = 1;
      vel.x = 0.0f;
      vel.y = 0.0f;
      clingTime = 0.0f;
      airTime = 0.0f;
      flipsLeft = 1;
      spin = 0.0f;
      spinVel = 0.0f;
      evCling = true; }
    }
    if(pos.x < -lim) pos.x = -lim;
    if(pos.x >  lim) pos.x =  lim;
  }

  if(spinVel != 0.0f){
    spin += spinVel * dt;
    spinVel = damp(spinVel, 0.0f, 2.2f, dt);
    if(std::fabs(spinVel) < 1.0f) spinVel = 0.0f;
  } else {
    spin = damp(spin, 0.0f, 18.0f, dt);
    if(std::fabs(spin) < 0.01f) spin = 0.0f;
  }

  float target = wall != 0 ? 0.0f : clampf(-vel.x * 0.02f, -0.22f, 0.22f);
  lean = damp(lean, target, 8.0f, dt);

  if(pos.y > maxY) maxY = pos.y;
}

} // namespace sky
