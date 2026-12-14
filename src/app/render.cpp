#include "app.h"
#include "../core/log.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

namespace sky {

Vec3 skyColorFor(float y){
  // bright and warm, getting paler as you climb towards the sun
  float t = clampf(y / 260.0f, 0.0f, 1.0f);
  Vec3 low{0.99f, 0.62f, 0.30f};
  Vec3 high{1.00f, 0.86f, 0.62f};
  return Vec3{low.x + (high.x - low.x) * t, low.y + (high.y - low.y) * t, low.z + (high.z - low.z) * t};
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
// The climber: a chunky cartoon figure with a dark outline pass behind it. The outline is what
// makes it readable at 800x600 against bright foliage: the shape is drawn once slightly larger in
// near-black and once in colour, with the dark pass pushed back in z so the colour always wins.
void buildPlayerBodyEx(App& app, std::vector<SceneVertex>& out, float grow, bool outline){
  const Player& p = app.player;
  Vec3 pivot{ p.pos.x, p.pos.y, 0.0f };
  float ang = p.spin;
  float tuck = p.wall != 0 ? 0.10f : 0.24f;
  const Vec3 ink{0.10f, 0.07f, 0.12f};

  Vec3 body{0.99f, 0.96f, 0.90f}, bodyLight{0.93f, 0.88f, 0.80f};
  Vec3 head{0.99f, 0.93f, 0.84f}, cap{0.93f, 0.24f, 0.22f}, shoe{0.20f, 0.24f, 0.42f};
  Vec3 hand{0.99f, 0.93f, 0.84f};

  auto B = [&](Vec3 c, Vec3 h, Vec3 col){
    Vec3 cc = outline ? Vec3{c.x, c.y, c.z - grow * 1.8f} : c;
    Vec3 hh{ h.x + grow, h.y + grow, h.z + grow };
    addBoxRot(out, pivot, cc, hh, ang, outline ? ink : col);
  };

  B(Vec3{pivot.x, pivot.y - 0.02f, 0.0f}, Vec3{0.30f, 0.29f, 0.19f}, body);
  B(Vec3{pivot.x, pivot.y - 0.22f, 0.02f}, Vec3{0.26f, 0.11f, 0.17f}, bodyLight);
  B(Vec3{pivot.x, pivot.y + 0.40f, 0.0f}, Vec3{0.23f, 0.21f, 0.19f}, head);
  B(Vec3{pivot.x, pivot.y + 0.60f, 0.0f}, Vec3{0.22f, 0.06f, 0.18f}, cap);
  B(Vec3{pivot.x, pivot.y + 0.62f, 0.16f}, Vec3{0.13f, 0.05f, 0.06f}, cap);
  float armY = p.wall != 0 ? 0.26f : 0.06f;
  B(Vec3{pivot.x - 0.31f, pivot.y + armY, 0.0f}, Vec3{0.075f, 0.15f, 0.08f}, bodyLight);
  B(Vec3{pivot.x + 0.31f, pivot.y + armY, 0.0f}, Vec3{0.075f, 0.15f, 0.08f}, bodyLight);
  B(Vec3{pivot.x - 0.31f, pivot.y + armY + 0.16f, 0.0f}, Vec3{0.08f, 0.06f, 0.08f}, hand);
  B(Vec3{pivot.x + 0.31f, pivot.y + armY + 0.16f, 0.0f}, Vec3{0.08f, 0.06f, 0.08f}, hand);
  B(Vec3{pivot.x - 0.12f, pivot.y - 0.36f + tuck, 0.0f}, Vec3{0.085f, 0.14f, 0.10f}, shoe);
  B(Vec3{pivot.x + 0.12f, pivot.y - 0.36f + tuck, 0.0f}, Vec3{0.085f, 0.14f, 0.10f}, shoe);
  B(Vec3{pivot.x - 0.12f, pivot.y - 0.52f + tuck * 1.4f, 0.04f}, Vec3{0.10f, 0.06f, 0.12f}, shoe);
  B(Vec3{pivot.x + 0.12f, pivot.y - 0.52f + tuck * 1.4f, 0.04f}, Vec3{0.10f, 0.06f, 0.12f}, shoe);
  // eyes are colour-only: an outline eye would be invisible
  if(!outline){
    addBoxRot(out, pivot, Vec3{pivot.x - 0.09f, pivot.y + 0.40f, 0.19f}, Vec3{0.035f, 0.045f, 0.02f}, ang, ink);
    addBoxRot(out, pivot, Vec3{pivot.x + 0.09f, pivot.y + 0.40f, 0.19f}, Vec3{0.035f, 0.045f, 0.02f}, ang, ink);
  }
}

void buildPlayerBody(App& app, std::vector<SceneVertex>& out){
  buildPlayerBodyEx(app, out, 0.055f, true);
  buildPlayerBodyEx(app, out, 0.0f, false);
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
  app.renderer.beginScene(view, proj, eye, Vec3{-0.35f, 0.82f, 0.45f}, fog, 0.0035f);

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
    // the score: a big bare number, no unit, top centre, the way the original shows it
    snprintf(buf, sizeof(buf), "%d", (int)std::floor(app.player.maxY));
    float sc = 4.6f * s;
    float tw = r.textWidth(buf, sc);
    float nx = w * 0.5f - tw * 0.5f, ny = 14.0f * s;
    // a soft dark wash behind the number so it reads on bright sky, without becoming a panel
    for(int i = 0; i < 3; ++i){
      float pad = (30.0f + 22.0f * (float)i) * s;
      r.drawRect(w * 0.5f - tw * 0.5f - pad, ny - 8.0f * s + (float)i * 4.0f * s,
                 tw + pad * 2.0f, (sc * 0.80f + 16.0f * s) - (float)i * 8.0f * s,
                 Vec3{0.20f, 0.10f, 0.02f}, 0.09f);
    }
    r.drawText(nx + 3.0f * s, ny + 3.0f * s, sc, Vec3{0.25f, 0.13f, 0.05f}, 0.55f, buf);
    r.drawText(nx, ny, sc, Vec3{1.0f, 1.0f, 1.0f}, 1.0f, buf);

    // coins, top left: a coin and a count
    float iy = 20.0f * s;
    r.drawRect(22.0f * s, iy, 20.0f * s, 20.0f * s, Vec3{1.0f, 0.80f, 0.22f}, 1.0f);
    r.drawRect(26.0f * s, iy + 4.0f * s, 12.0f * s, 12.0f * s, Vec3{1.0f, 0.94f, 0.55f}, 1.0f);
    snprintf(buf, sizeof(buf), "%d", app.player.coins);
    r.drawText(50.0f * s, iy + 2.0f * s, 1.9f * s, Vec3{1.0f, 1.0f, 1.0f}, 1.0f, buf);

    // best, under the coins: a cup and a count
    float ty = 50.0f * s;
    r.drawRect(24.0f * s, ty, 16.0f * s, 12.0f * s, Vec3{1.0f, 0.78f, 0.20f}, 1.0f);
    r.drawRect(29.0f * s, ty + 12.0f * s, 6.0f * s, 5.0f * s, Vec3{1.0f, 0.78f, 0.20f}, 1.0f);
    r.drawRect(26.0f * s, ty + 17.0f * s, 12.0f * s, 4.0f * s, Vec3{0.95f, 0.62f, 0.12f}, 1.0f);
    snprintf(buf, sizeof(buf), "%d", app.cfg.best);
    r.drawText(50.0f * s, ty + 2.0f * s, 1.9f * s, Vec3{1.0f, 1.0f, 1.0f}, 1.0f, buf);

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
      snprintf(buf, sizeof(buf), "%d", app.flashMark);
      float fw = r.textWidth(buf, 3.0f * s);
      r.drawText(w * 0.5f - fw * 0.5f, h * 0.26f, 3.0f * s, Vec3{1.0f, 1.0f, 0.85f}, a, buf);
    }
    if(app.hintTimer > 0.0f && !app.hintDone && app.state == ST_PLAY){
      float a = clampf(app.hintTimer, 0.0f, 1.0f);
      const char* hint = "HOLD TO JUMP HIGHER    TAP IN THE AIR TO BACKFLIP";
      float hw = r.textWidth(hint, 1.5f * s);
      r.drawText(w * 0.5f - hw * 0.5f + 2.0f * s, h * 0.40f + 2.0f * s, 1.5f * s, Vec3{0.28f, 0.16f, 0.06f}, 0.5f * a, hint);
      r.drawText(w * 0.5f - hw * 0.5f, h * 0.40f, 1.5f * s, Vec3{1.0f, 1.0f, 1.0f}, a, hint);
    }
    const char* line = "SPACE / CLICK  HOLD = HIGHER JUMP     TAP IN THE AIR  BACKFLIP     ESC  MENU";
    // a translucent strip behind the key line: dark brown text vanished where it crossed the dark
    // foliage, which read as two half-lines. A strip plus a light colour reads on every background.
    r.drawRect(0.0f, h - 40.0f * s, w, 40.0f * s, Vec3{0.12f, 0.07f, 0.02f}, 0.22f);
    r.drawText(25.0f * s, h - 27.0f * s, 1.2f * s, Vec3{0.16f, 0.09f, 0.02f}, 0.75f, line);
    r.drawText(24.0f * s, h - 28.0f * s, 1.2f * s, Vec3{0.98f, 0.97f, 0.94f}, 0.95f, line);
  }
  r.endHud();
}

} // namespace sky
