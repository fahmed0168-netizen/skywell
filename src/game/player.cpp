#include "player.h"
#include "shaft.h"
#include <cmath>

namespace sky {

namespace {
const float kAttachEpsilon = 0.02f;
}

void Player::reset(float startY, int startWall){
  pos = Vec2((float)startWall * (kShaftHalfW - kPlayerRadius), startY);
  vel = Vec2(0.0f, 0.0f);
  wall = startWall;
  spin = 0.0f; spinVel = 0.0f;
  flips = 1;
  alive = true;
  started = false;
  maxY = startY;
  airTime = 0.0f;
  kickLock = 0.0f;
  animPhase = 0.0f;
  lean = 0.0f;
  kicks = 0;
  flipCount = 0;
  evKick = evFlip = evGrab = false;
}

void Player::step(float dt, bool kickPressed){
  evKick = evFlip = evGrab = false;
  if(!alive) return;
  if(kickLock > 0.0f) kickLock -= dt;
  if(kickLock < 0.0f) kickLock = 0.0f;

  if(wall != 0){
    // hanging on a wall: no horizontal speed, and a slow slide unless the run has not started
    vel.x = 0.0f;
    vel.y = started ? -kSlideSpeed : 0.0f;
    pos.y += vel.y * dt;
    pos.x = (float)wall * (kShaftHalfW - kPlayerRadius);

    if(kickPressed){
      vel.x = -(float)wall * kKickVX;
      vel.y = kKickVY;
      wall = 0;
      airTime = 0.0f;
      flips = 1;
      started = true;
      kickLock = 0.06f;
      spin = 0.0f;
      spinVel = 0.0f;
      ++kicks;
      evKick = true;
    }
  } else {
    airTime += dt;
    if(kickPressed && flips > 0 && airTime > 0.02f){
      vel.y = vel.y * 0.30f + kFlipVY;
      vel.x *= 0.45f;
      flips = 0;
      spinVel = (kicks & 1) ? 9.6f : -9.6f;
      ++flipCount;
      evFlip = true;
    }
    vel.y -= kGravity * dt;
    if(vel.y < -kMaxFall) vel.y = -kMaxFall;
    pos.x += vel.x * dt;
    pos.y += vel.y * dt;

    float lim = kShaftHalfW - kPlayerRadius;
    if(kickLock <= 0.0f){
      if(pos.x <= -lim + kAttachEpsilon && vel.x <= 0.0f){
        pos.x = -lim;
        wall = -1;
        vel.x = 0.0f;
        airTime = 0.0f;
        flips = 1;
        spinVel = 0.0f;
        evGrab = true;
      } else if(pos.x >= lim - kAttachEpsilon && vel.x >= 0.0f){
        pos.x = lim;
        wall = 1;
        vel.x = 0.0f;
        airTime = 0.0f;
        flips = 1;
        spinVel = 0.0f;
        evGrab = true;
      }
    }
    if(pos.x < -lim) pos.x = -lim;
    if(pos.x >  lim) pos.x =  lim;
  }

  // backflip rotation, then settle upright
  if(spinVel != 0.0f){
    spin += spinVel * dt;
    spinVel = damp(spinVel, 0.0f, 3.2f, dt);
    if(std::fabs(spinVel) < 0.8f){
      spinVel = 0.0f;
    }
  } else {
    spin = damp(spin, 0.0f, 16.0f, dt);
    if(std::fabs(spin) < 0.01f) spin = 0.0f;
  }

  // cosmetic lean: the body tips into the direction it is travelling
  float target = wall != 0 ? (float)wall * 0.10f : clampf(-vel.x * 0.022f, -0.28f, 0.28f);
  lean = damp(lean, target, 8.0f, dt);
  animPhase += dt * (wall != 0 ? 2.0f : 9.0f);

  if(pos.y > maxY) maxY = pos.y;
}

bool Player::hitsTrap(const Shaft& shaft) const {
  return shaft.hitsTrap(pos.x, pos.y, kPlayerRadius * 0.82f);
}

} // namespace sky
