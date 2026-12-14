#include "app.h"
#include "../core/log.h"
#include <cstdio>
#include <cmath>
#include <cstdlib>

namespace sky {

void App::emitParticles(float x, float y, int count, Vec3 color, float speed){
  for(int i = 0; i < count; ++i){
    for(auto& p : parts){
      if(p.life > 0.0f) continue;
      float a = (float)(rand() % 1000) / 1000.0f * 6.2831853f;
      float sp = speed * (0.35f + 0.65f * (float)(rand() % 1000) / 1000.0f);
      p.x = x; p.y = y;
      p.vx = std::cos(a) * sp;
      p.vy = std::sin(a) * sp;
      p.maxLife = 0.35f + 0.35f * (float)(rand() % 1000) / 1000.0f;
      p.life = p.maxLife;
      p.size = 0.05f + 0.05f * (float)(rand() % 1000) / 1000.0f;
      p.color = color;
      break;
    }
  }
}

void App::updateParticles(float dt){
  for(auto& p : parts){
    if(p.life <= 0.0f) continue;
    p.life -= dt;
    p.vy -= 14.0f * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.vx *= (1.0f - 2.2f * dt);
  }
}

void App::startRun(unsigned seed){
  for(auto& c : shaft.chunks()) if(c.uploaded){ renderer.destroyMesh(c.mesh); c.uploaded = false; }
  if(baseUploaded){ renderer.destroyMesh(baseMesh); baseUploaded = false; }

  shaft.reset(seed);
  player.reset(0.0f, -1);
  camY = 2.4f;
  camX = 0.0f;
  shakeMag = 0.0f;
  shakeT = 0.0f;
  flash = 0.0f;
  flashMark = 0;
  runTime = 0.0f;
  overTime = 0.0f;
  newBest = false;
  prevBest = cfg.best;
  hintTimer = 6.0f;
  bot.hold = 0.0f;
  bot.pressing = false;
  for(auto& p : parts) p.life = 0.0f;
  state = ST_PLAY;
  logLine("[run] start seed=%u best=%d m coins=%d", seed, cfg.best, cfg.coins);
}

void App::die(){
  if(!player.alive) return;
  player.alive = false;
  state = ST_OVER;
  overTime = 0.0f;
  shakeMag = 0.5f * cfg.shake;
  shakeT = 0.0f;
  audio.play(Sfx::Die, 0.95f * cfg.sfx);
  int h = (int)std::floor(player.maxY);
  cfg.runs += 1;
  cfg.coins += player.coins;
  if(h > cfg.best){
    cfg.best = h;
    newBest = true;
    audio.play(Sfx::Best, 0.75f * cfg.sfx);
  }
  saveSettings(cfgPath.c_str(), cfg);
  logLine("[run] over: height=%d m coins=%d best=%d flips=%d jumps=%d time=%.1f s%s",
          h, player.coins, cfg.best, player.flips, player.jumps, (double)runTime, newBest ? " NEW BEST" : "");
}

void App::updatePlay(float dt, bool press, bool release, bool held){
  // The controller asks the shaft whether a kick surface is at this height. Nothing in the
  // controller assumes a continuous wall: the green column is backdrop, the pegs are the surfaces.
  player.kickable = [](void* ctx, int side, float y) -> bool {
    return static_cast<Shaft*>(ctx)->kickableAt(side, y);
  };
  player.kickCtx = &shaft;
  player.step(dt, press, release, held);

  if(player.evJump){
    audio.play(Sfx::Kick, 0.85f * cfg.sfx);
    float side = player.vel.x > 0.0f ? -1.0f : 1.0f;
    emitParticles(side * (kShaftHalfW - 0.10f), player.pos.y - 0.2f, 5, Vec3{1.0f, 0.78f, 0.42f}, 3.0f);
    shakeMag = 0.08f * cfg.shake;
  }
  if(player.evFlip){
    audio.play(Sfx::Flip, 0.85f * cfg.sfx);
    emitParticles(player.pos.x, player.pos.y - 0.25f, 8, Vec3{0.55f, 0.92f, 1.0f}, 3.2f);
  }
  if(player.evCling){
    audio.play(Sfx::Land, 0.40f * cfg.sfx);
    emitParticles(player.pos.x, player.pos.y - 0.5f, 3, Vec3{0.9f, 0.9f, 0.95f}, 1.6f);
  }
  if(player.evSlide) audio.play(Sfx::Land, 0.25f * cfg.sfx);

  int got = shaft.collectCoins(player.pos.x, player.pos.y, kPlayerRadius);
  if(got > 0){
    player.coins += got;
    emitParticles(player.pos.x, player.pos.y + 0.2f, 6, Vec3{1.0f, 0.86f, 0.30f}, 3.0f);
    audio.play(Sfx::Best, 0.35f * cfg.sfx);
  }

  if(shaft.hitsTrap(player.pos.x, player.pos.y, kPlayerRadius * 0.82f)){
    emitParticles(player.pos.x, player.pos.y, 22, Vec3{1.0f, 0.30f, 0.35f}, 7.0f);
    die();
    return;
  }
  if(player.pos.y < camY - kDeathDrop){
    emitParticles(player.pos.x, player.pos.y, 14, Vec3{0.85f, 0.45f, 0.35f}, 5.0f);
    die();
    return;
  }

  float target = player.pos.y + 2.0f;
  if(target > camY) camY = damp(camY, target, 22.0f, dt);
  if(player.pos.y + 3.2f > camY) camY = player.pos.y + 3.2f;
  camX = damp(camX, player.pos.x * 0.18f, 6.0f, dt);

  int mark = (int)(player.maxY / 50.0f) * 50;
  if(mark > flashMark && mark >= 50){ flashMark = mark; flash = 1.2f; }
  if(flash > 0.0f) flash -= dt;
  if(hintTimer > 0.0f) hintTimer -= dt;
  // the tutorial line is not furniture: once the player has jumped and flipped, it goes away
  if(!hintDone && player.jumps >= 1 && player.flips >= 1){
    hintDone = true;
    hintTimer = 0.0f;
    logLine("[hint] jump and backflip both performed, tutorial line retired");
  }

  runTime += dt;
  shaft.update(dt);
  shaft.ensure(player.pos.y, 6);
  shaft.trim(player.pos.y, 40.0f);
  updateParticles(dt);
}

void App::updateMenu(float dt){
  menuCamY += dt * 2.6f;
  shaft.ensure(menuCamY, 5);
  shaft.update(dt);
  shaft.trim(menuCamY, 40.0f);
  updateParticles(dt);
}

} // namespace sky
