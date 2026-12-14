#include "app.h"
#include "../core/log.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

namespace sky {

Vec3 skyColorFor(float y){
  float t = clampf(y / 500.0f, 0.0f, 1.0f);
  Vec3 a{0.06f, 0.08f, 0.14f};
  Vec3 b{0.17f, 0.09f, 0.22f};
  return Vec3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

void uploadChunks(App& app){
  if(!app.baseUploaded){
    app.baseMesh = app.renderer.createMesh(app.shaft.base());
    app.baseUploaded = true;
  }
  for(auto& c : app.shaft.chunks()){
    if(!c.uploaded && !c.verts.empty()){
      c.mesh = app.renderer.createMesh(c.verts);
      c.uploaded = true;
    }
  }
}

namespace {

// A box rotated about a pivot in the xy plane: the backflip is a rotation we see face on.
void addBoxRot(std::vector<SceneVertex>& out, Vec3 pivot, Vec3 c, Vec3 h, float ang, Vec3 col){
  size_t start = out.size();
  AABB b{ Vec3{c.x - h.x, c.y - h.y, c.z - h.z}, Vec3{c.x + h.x, c.y + h.y, c.z + h.z} };
  pushBox(out, b, col);
  if(ang == 0.0f) return;
  float ca = std::cos(ang), sa = std::sin(ang);
  for(size_t i = start; i < out.size(); ++i){
    SceneVertex& v = out[i];
    float dx = v.px - pivot.x, dy = v.py - pivot.y;
    v.px = pivot.x + dx * ca - dy * sa;
    v.py = pivot.y + dx * sa + dy * ca;
    float nx = v.nx, ny = v.ny;
    v.nx = nx * ca - ny * sa;
    v.ny = nx * sa + ny * ca;
  }
}

// The climber: a little low-poly figure. Posed per state - flat against the wall and reaching
// while clinging, tucked in flight, curled through the backflip.
void buildPlayerBody(App& app, std::vector<SceneVertex>& out){
  const Player& p = app.player;
  Vec3 pivot{ p.pos.x, p.pos.y, 0.0f };
  float ang = p.spin;
  float side = p.wall != 0 ? (float)p.wall : (p.vel.x > 0.0f ? -1.0f : 1.0f);
  float tuck = p.wall != 0 ? 0.10f : 0.22f;
  float reach = p.wall != 0 ? 0.30f : 0.16f;
  float squash = p.wall != 0 ? 0.86f : 1.0f;

  Vec3 suit{0.96f, 0.55f, 0.20f}, suitDark{0.78f, 0.40f, 0.14f}, skin{0.98f, 0.89f, 0.76f};
  Vec3 visor{0.28f, 0.95f, 1.0f}, pants{0.19f, 0.23f, 0.37f}, shoe{0.90f, 0.93f, 0.96f};
  Vec3 pack{0.16f, 0.42f, 0.46f};

  // torso, squashed against the wall when clinging
  addBoxRot(out, pivot, Vec3{pivot.x, pivot.y, 0.0f}, Vec3{0.24f * squash, 0.29f, 0.15f}, ang, suit);
  addBoxRot(out, pivot, Vec3{pivot.x, pivot.y + 0.06f, 0.15f}, Vec3{0.15f, 0.04f, 0.02f}, ang, visor);
  addBoxRot(out, pivot, Vec3{pivot.x, pivot.y + 0.45f, 0.0f}, Vec3{0.17f, 0.16f, 0.15f}, ang, skin);
  addBoxRot(out, pivot, Vec3{pivot.x, pivot.y + 0.46f, 0.15f}, Vec3{0.12f, 0.05f, 0.02f}, ang, visor);
  addBoxRot(out, pivot, Vec3{pivot.x - side * 0.10f, pivot.y - 0.02f, -0.20f}, Vec3{0.13f, 0.20f, 0.07f}, ang, pack);

  // arms: reaching up the wall when clinging, out for balance in the air
  float armY = p.wall != 0 ? 0.22f : 0.04f;
  addBoxRot(out, pivot, Vec3{pivot.x - 0.28f * squash, pivot.y + armY, 0.02f},
            Vec3{0.065f, 0.19f, 0.075f}, ang, suitDark);
  addBoxRot(out, pivot, Vec3{pivot.x + 0.28f * squash, pivot.y + armY, 0.02f},
            Vec3{0.065f, 0.19f, 0.075f}, ang, suitDark);

  // legs: knees up against the wall, tucked in the air
  addBoxRot(out, pivot, Vec3{pivot.x - 0.11f, pivot.y - 0.38f + tuck, 0.0f},
            Vec3{0.07f, 0.17f, 0.09f}, ang, pants);
  addBoxRot(out, pivot, Vec3{pivot.x + 0.11f, pivot.y - 0.38f + tuck, 0.0f},
            Vec3{0.07f, 0.17f, 0.09f}, ang, pants);
  addBoxRot(out, pivot, Vec3{pivot.x - 0.11f - reach * 0.2f, pivot.y - 0.58f + tuck * 1.4f, 0.02f},
            Vec3{0.09f, 0.06f, 0.11f}, ang, shoe);
  addBoxRot(out, pivot, Vec3{pivot.x + 0.11f + reach * 0.2f, pivot.y - 0.58f + tuck * 1.4f, 0.02f},
            Vec3{0.09f, 0.06f, 0.11f}, ang, shoe);
}

// A coin: two crossed quads, spinning, so it reads from the side view.
void pushCoin(std::vector<SceneVertex>& out, float x, float y, float t){
  float a = t * 3.0f;
  float w = 0.20f * std::fabs(std::cos(a)) + 0.05f;
  Vec3 gold{1.0f, 0.84f, 0.26f}, goldDark{0.85f, 0.62f, 0.12f};
  AABB a1{ Vec3{x - w, y - 0.24f, -0.03f}, Vec3{x + w, y + 0.24f, 0.03f} };
  pushBox(out, a1, gold);
  AABB a2{ Vec3{x - 0.05f, y - 0.24f, -0.16f}, Vec3{x + 0.05f, y + 0.24f, 0.16f} };
  pushBox(out, a2, goldDark);
}

} // namespace

void renderWorld(App& app, float dt, bool menuCamera){
  (void)dt;
  float cy = menuCamera ? app.menuCamY : app.camY;
  float cx = menuCamera ? 0.0f : app.camX;

  Vec3 shakeOff{0.0f, 0.0f, 0.0f};
  if(app.shakeMag > 0.0005f){
    float t = app.shakeT;
    shakeOff = Vec3{ std::sin(t * 41.0f) * app.shakeMag * 0.22f,
                     std::cos(t * 53.0f) * app.shakeMag * 0.28f, 0.0f };
  }

  // side-on, straight at the shaft: this is a 2D game
  Vec3 eye{ cx + shakeOff.x, cy + shakeOff.y, kCamDist };
  Vec3 center{ cx * 0.55f + shakeOff.x * 0.6f, cy + shakeOff.y * 0.6f, 0.0f };
  Mat4 view = Mat4::lookAt(eye, center, Vec3{0.0f, 1.0f, 0.0f});
  float aspect = (float)app.renderer.width() / (float)app.renderer.height();
  if(aspect < 0.2f) aspect = 1.6f;
  Mat4 proj = Mat4::perspective(rad(kFovYDeg), aspect, 0.4f, 90.0f);
  Vec3 fog = skyColorFor(cy);
  glClearColor(fog.x, fog.y, fog.z, 1.0f);
  app.renderer.beginScene(view, proj, eye, Vec3{-0.35f, 0.82f, 0.45f}, fog, 0.011f);

  Mat4 id;
  if(app.baseUploaded) app.renderer.drawMesh(app.baseMesh, id);
  for(const auto& c : app.shaft.chunks()){
    if(!c.uploaded) continue;
    if(c.y1 < cy - 14.0f || c.y0 > cy + 14.0f) continue;
    app.renderer.drawMesh(c.mesh, id);
  }

  static std::vector<SceneVertex> dyn;
  dyn.clear();

  for(const auto& c : app.shaft.chunks()){
    if(c.y1 < cy - 12.0f || c.y0 > cy + 12.0f) continue;
    for(const auto& t : c.traps) Shaft::buildTrapGeometry(t, dyn);
    for(const auto& cn : c.coins) if(!cn.taken) pushCoin(dyn, cn.x, cn.y, app.runTime + cn.y * 0.3f);
  }

  if(app.cfg.best > 3){
    float y = (float)app.cfg.best;
    if(y > cy - 12.0f && y < cy + 12.0f){
      for(int i = -3; i <= 3; ++i){
        float x0 = (float)i * 1.0f;
        AABB dash{ Vec3{x0 - 0.30f, y - 0.05f, -0.5f}, Vec3{x0 + 0.30f, y + 0.05f, 0.5f} };
        pushBox(dyn, dash, Vec3{1.0f, 0.86f, 0.34f});
      }
    }
  }

  buildPlayerBody(app, dyn);

  for(const auto& p : app.parts){
    if(p.life <= 0.0f) continue;
    float k = p.life / p.maxLife;
    float s = p.size * (0.4f + 0.9f * k);
    AABB b{ Vec3{p.x - s, p.y - s, -s}, Vec3{p.x + s, p.y + s, s} };
    pushBox(dyn, b, p.color);
  }

  if(!dyn.empty()) app.renderer.drawDynamicTris(dyn, id);
  app.renderer.endScene();
}

void renderHud(App& app){
  Renderer& r = app.renderer;
  float s = r.hudScale();
  float w = (float)r.width(), h = (float)r.height();
  char buf[160];

  r.beginHud();
  if(app.state == ST_PLAY || app.state == ST_OVER){
    snprintf(buf, sizeof(buf), "%d", (int)std::floor(app.player.maxY));
    float sc = 3.6f * s;
    float tw = r.textWidth(buf, sc);
    r.drawText(w * 0.5f - tw * 0.5f, 16.0f * s, sc, Vec3{1.0f, 1.0f, 1.0f}, 1.0f, buf);
    r.drawText(w * 0.5f + tw * 0.5f + 8.0f * s, 16.0f * s + 20.0f * s, 1.8f * s,
               Vec3{0.85f, 0.88f, 0.95f}, 0.9f, "M");

    snprintf(buf, sizeof(buf), "BEST %d M", app.cfg.best);
    float bw = r.textWidth(buf, 1.5f * s);
    r.drawText(w * 0.5f - bw * 0.5f, 72.0f * s, 1.5f * s, Vec3{1.0f, 0.86f, 0.34f}, 0.95f, buf);

    // coins: the second half of the score
    snprintf(buf, sizeof(buf), "COINS %d", app.player.coins);
    r.drawText(24.0f * s, 20.0f * s, 1.5f * s, Vec3{1.0f, 0.86f, 0.34f}, 0.95f, buf);
    snprintf(buf, sizeof(buf), "TOTAL %d", app.cfg.coins);
    r.drawText(24.0f * s, 44.0f * s, 1.2f * s, Vec3{0.95f, 0.80f, 0.45f}, 0.8f, buf);

    // the charge bar: how hard the jump will be
    if(app.player.charging){
      float pw = app.player.jumpPower();
      float bx = w * 0.5f - 90.0f * s, by = 104.0f * s;
      r.drawRect(bx, by, 180.0f * s, 12.0f * s, Vec3{0.10f, 0.12f, 0.18f}, 0.85f);
      r.drawRect(bx, by, 180.0f * s * pw, 12.0f * s,
                 Vec3{0.35f + 0.6f * pw, 0.95f - 0.45f * pw, 0.45f}, 0.95f);
    }

    if(app.flash > 0.0f){
      float a = clampf(app.flash / 0.9f, 0.0f, 1.0f);
      snprintf(buf, sizeof(buf), "%d M", app.flashMark);
      float fw = r.textWidth(buf, 3.0f * s);
      r.drawText(w * 0.5f - fw * 0.5f, h * 0.28f, 3.0f * s, Vec3{0.55f, 1.0f, 0.75f}, a, buf);
    }
    if(app.hintTimer > 0.0f && app.state == ST_PLAY){
      float a = clampf(app.hintTimer, 0.0f, 1.0f);
      const char* hint = "HOLD TO JUMP HIGHER    TAP IN THE AIR TO BACKFLIP";
      float hw = r.textWidth(hint, 1.4f * s);
      r.drawText(w * 0.5f - hw * 0.5f, h * 0.40f, 1.4f * s, Vec3{1.0f, 0.95f, 0.8f}, a, hint);
    }
    const char* line = "SPACE / CLICK  HOLD = HIGHER JUMP     TAP IN THE AIR  BACKFLIP     ESC  MENU";
    r.drawText(24.0f * s, h - 28.0f * s, 1.2f * s, Vec3{0.85f, 0.90f, 1.0f}, 0.75f, line);
  }
  r.endHud();
}

} // namespace sky
