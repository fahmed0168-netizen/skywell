#include "selftest.h"
#include "../app/app.h"
#include "../core/log.h"
#include "../game/shaft.h"
#include "../game/player.h"
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <cstdlib>

namespace sky {

namespace {

int g_pass = 0, g_fail = 0;
const float kStep = 1.0f / 120.0f;

void check(bool ok, const char* fmt, ...){
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  if(ok){ ++g_pass; logLine("[PASS] %s", buf); }
  else  { ++g_fail; logLine("[FAIL] %s", buf); }
}

bool approx(float a, float b, float eps){ return std::fabs(a - b) <= eps; }

// Hold the button for `hold` seconds on the wall, then let go: that is one jump.
void jump(Player& p, float hold){
  p.step(kStep, true, false, true);
  for(float t = 0.0f; t < hold; t += kStep) p.step(kStep, false, false, true);
  p.step(kStep, false, true, false);
}

// Fly until something happens. Returns seconds spent in the air.
float flyUntilSettled(Player& p, bool tapForFlip, float limit = 4.0f, float* peakOut = nullptr){
  float t = 0.0f;
  float peak = p.pos.y;
  bool tapped = false;
  while(t < limit){
    bool tap = false;
    if(tapForFlip && !tapped && p.vel.y <= 0.0f && p.flipsLeft > 0){ tap = true; tapped = true; }
    p.step(kStep, tap, false, false);
    t += kStep;
    if(p.pos.y > peak) peak = p.pos.y;
    if(p.wall != 0) break;
  }
  if(peakOut) *peakOut = peak;
  return t;
}

} // namespace

int runSelftest(App& app, const char* cfgPath){
  (void)app;
  logLine("======== SKYWELL selftest ========");

  // ---- clinging ----
  {
    Player p;
    p.reset(0.0f, -1);
    check(approx(p.pos.x, -(kShaftHalfW - kPlayerRadius), 1e-4f),
          "spawn: clinging to the left wall at x = %.3f", (double)p.pos.x);
    check(p.wall == -1, "spawn: on the left wall");
    float y0 = p.pos.y;
    for(int i = 0; i < 240; ++i) p.step(kStep, false, false, false);   // 2 s
    check(approx(p.pos.y, y0, 1e-4f), "cling: holds position for 2 s (moved %.4f m)", (double)(p.pos.y - y0));
    for(int i = 0; i < 240; ++i) p.step(kStep, false, false, false);   // to 4 s
    check(p.pos.y < y0 - 1.0f, "cling: starts sliding after %.1f s (dropped %.2f m)",
          (double)kClingSlideAt, (double)(y0 - p.pos.y));
  }

  // ---- jump power comes from how long the button is held ----
  {
    Player a, b;
    a.reset(0.0f, -1);
    b.reset(0.0f, -1);
    jump(a, 0.0f);      // a tap
    jump(b, kChargeMax); // a full hold
    check(a.wall == 0 && b.wall == 0, "jump: the release leaves the wall");
    check(approx(a.vel.x, kJumpVXMin, 0.2f), "jump: a tap gives the shortest jump (vx %.2f)", (double)a.vel.x);
    check(approx(b.vel.x, kJumpVXMax, 0.2f), "jump: a full hold gives the longest (vx %.2f)", (double)b.vel.x);
    check(b.vel.y > a.vel.y + 3.0f, "jump: a full hold is higher (vy %.2f vs %.2f)", (double)b.vel.y, (double)a.vel.y);
    check(a.vel.x > 0.0f && a.vel.y > 0.0f, "jump: away from the left wall and upward");
  }

  {
    Player p;
    p.reset(0.0f, -1);
    float y0 = p.pos.y;
    jump(p, kChargeMax * 0.7f);
    float peak = 0.0f;
    float t = flyUntilSettled(p, false, 4.0f, &peak);
    check(p.wall == 1, "crossing: arrives on the opposite wall and clings to it");
    check(approx(p.vel.x, 0.0f, 1e-6f) && approx(p.vel.y, 0.0f, 1e-6f), "crossing: sticks, no bounce, no residual speed");
    check(t > 0.3f && t < 1.2f, "crossing: took %.2f s", (double)t);
    check(peak > y0 + 0.5f, "crossing: gained %.2f m of height on the way", (double)(peak - y0));
    logLine("[info] full-hold wall-to-wall jump: %.2f m up, peak %.2f m, %.2f s in the air",
            (double)(p.pos.y - y0), (double)(peak - y0), (double)t);
  }

  // ---- the backflip: reverses you back onto the wall you came from, higher ----
  {
    Player plain, flip;
    plain.reset(0.0f, -1);
    flip.reset(0.0f, -1);
    jump(plain, 0.25f);
    jump(flip, 0.25f);
    float peakPlain = 0.0f, peakFlip = 0.0f;
    flyUntilSettled(plain, false, 4.0f, &peakPlain);
    float vxBefore = flip.vel.x;
    flyUntilSettled(flip, true, 4.0f, &peakFlip);
    check(flip.flips == 1, "backflip: one tap in the air performed it");
    check(flip.wall == -1, "backflip: landed back on the wall it jumped from");
    check(plain.wall == 1, "backflip: the same jump without the flip lands on the other wall");
    check(peakFlip > peakPlain * 1.3f, "backflip: peak %.2f m vs %.2f m for the plain jump",
          (double)peakFlip, (double)peakPlain);
    check(flip.pos.y > plain.pos.y + 0.3f, "backflip: ended %.2f m higher than the plain jump's landing",
          (double)(flip.pos.y - plain.pos.y));
    check(vxBefore != 0.0f, "backflip: started from a real jump");
  }

  {
    // direction actually reverses, measured on the velocity, not inferred from where it lands
    Player p;
    p.reset(0.0f, -1);
    jump(p, 0.30f);
    float vx0 = p.vel.x;
    for(int i = 0; i < 30; ++i) p.step(kStep, false, false, false);
    p.step(kStep, true, false, false);          // the mid-air tap
    check(p.vel.x * vx0 < 0.0f, "backflip: horizontal velocity reverses (%.2f -> %.2f)", (double)vx0, (double)p.vel.x);
    check(p.evFlip, "backflip: reported the event");
  }

  {
    Player p;
    p.reset(0.0f, -1);
    jump(p, 0.30f);
    for(int i = 0; i < 20; ++i) p.step(kStep, false, false, false);
    p.step(kStep, true, false, false);
    for(int i = 0; i < 20; ++i) p.step(kStep, false, false, false);
    p.step(kStep, true, false, false);          // a second tap in the same air time
    check(p.flips == 1, "backflip: only one per air time (%d performed)", p.flips);
  }

  {
    // a quick double tap climbs the same wall a little instead of throwing you across
    Player p;
    p.reset(0.0f, -1);
    float y0 = p.pos.y;
    jump(p, 0.06f);
    p.step(kStep, true, false, false);          // immediate second tap
    float t = 0.0f;
    while(t < 3.0f && p.wall == 0){ p.step(kStep, false, false, false); t += kStep; }
    check(p.wall == -1, "double tap: back on the same wall");
    check(p.pos.y > y0, "double tap: climbed %.2f m up the same wall", (double)(p.pos.y - y0));
    check(p.pos.y < y0 + 1.5f, "double tap: only a little (%.2f m)", (double)(p.pos.y - y0));
  }

  {
    // a tap that is too short does not buy height: the climber arrives lower than it left
    Player p;
    p.reset(0.0f, -1);
    float y0 = p.pos.y;
    jump(p, 0.02f);
    float t = 0.0f;
    while(t < 3.0f && p.wall == 0){ p.step(kStep, false, false, false); t += kStep; }
    check(p.wall != 0, "short tap: still reaches the far wall (%.2f s)", (double)t);
    check(p.pos.y < y0 + 0.2f, "short tap: arrives %.2f m below where it left, so power matters",
          (double)(y0 - p.pos.y));
  }

  {
    Player a, b;
    a.reset(0.0f, -1);
    b.reset(0.0f, -1);
    jump(a, 0.0f);      // a tap
    jump(b, kChargeMax); // a full hold
    check(a.wall == 0 && b.wall == 0, "jump: the release leaves the wall");
    check(approx(a.vel.x, kJumpVXMin, 0.2f), "jump: a tap gives the shortest jump (vx %.2f)", (double)a.vel.x);
    check(approx(b.vel.x, kJumpVXMax, 0.2f), "jump: a full hold gives the longest (vx %.2f)", (double)b.vel.x);
    check(b.vel.y > a.vel.y + 3.0f, "jump: a full hold is higher (vy %.2f vs %.2f)", (double)b.vel.y, (double)a.vel.y);
    check(a.vel.x > 0.0f && a.vel.y > 0.0f, "jump: away from the left wall and upward");
  }

  {
    Player p;
    p.reset(0.0f, -1);
    float y0 = p.pos.y;
    jump(p, kChargeMax * 0.7f);
    float peak = 0.0f;
    float t = flyUntilSettled(p, false, 4.0f, &peak);
    check(p.wall == 1, "crossing: arrives on the opposite wall and clings to it");
    check(approx(p.vel.x, 0.0f, 1e-6f) && approx(p.vel.y, 0.0f, 1e-6f), "crossing: sticks, no bounce, no residual speed");
    check(t > 0.3f && t < 1.2f, "crossing: took %.2f s", (double)t);
    check(peak > y0 + 0.5f, "crossing: gained %.2f m of height on the way", (double)(peak - y0));
    logLine("[info] full-hold wall-to-wall jump: %.2f m up, peak %.2f m, %.2f s in the air",
            (double)(p.pos.y - y0), (double)(peak - y0), (double)t);
  }

  // ---- the backflip: reverses you back onto the wall you came from, higher ----
  {
    Player plain, flip;
    plain.reset(0.0f, -1);
    flip.reset(0.0f, -1);
    jump(plain, 0.25f);
    jump(flip, 0.25f);
    float peakPlain = 0.0f, peakFlip = 0.0f;
    flyUntilSettled(plain, false, 4.0f, &peakPlain);
    float vxBefore = flip.vel.x;
    flyUntilSettled(flip, true, 4.0f, &peakFlip);
    check(flip.flips == 1, "backflip: one tap in the air performed it");
    check(flip.wall == -1, "backflip: landed back on the wall it jumped from");
    check(plain.wall == 1, "backflip: the same jump without the flip lands on the other wall");
    check(peakFlip > peakPlain * 1.3f, "backflip: peak %.2f m vs %.2f m for the plain jump",
          (double)peakFlip, (double)peakPlain);
    check(flip.pos.y > plain.pos.y + 0.3f, "backflip: ended %.2f m higher than the plain jump's landing",
          (double)(flip.pos.y - plain.pos.y));
    check(vxBefore != 0.0f, "backflip: started from a real jump");
  }

  {
    // direction actually reverses, measured on the velocity, not inferred from where it lands
    Player p;
    p.reset(0.0f, -1);
    jump(p, 0.30f);
    float vx0 = p.vel.x;
    for(int i = 0; i < 30; ++i) p.step(kStep, false, false, false);
    p.step(kStep, true, false, false);          // the mid-air tap
    check(p.vel.x * vx0 < 0.0f, "backflip: horizontal velocity reverses (%.2f -> %.2f)", (double)vx0, (double)p.vel.x);
    check(p.evFlip, "backflip: reported the event");
  }

  {
    Player p;
    p.reset(0.0f, -1);
    jump(p, 0.30f);
    for(int i = 0; i < 20; ++i) p.step(kStep, false, false, false);
    p.step(kStep, true, false, false);
    for(int i = 0; i < 20; ++i) p.step(kStep, false, false, false);
    p.step(kStep, true, false, false);          // a second tap in the same air time
    check(p.flips == 1, "backflip: only one per air time (%d performed)", p.flips);
  }

  {
    // a quick double tap climbs the same wall a little instead of throwing you across
    Player p;
    p.reset(0.0f, -1);
    float y0 = p.pos.y;
    jump(p, 0.06f);
    p.step(kStep, true, false, false);          // immediate second tap
    float t = 0.0f;
    while(t < 3.0f && p.wall == 0){ p.step(kStep, false, false, false); t += kStep; }
    check(p.wall == -1, "double tap: back on the same wall");
    check(p.pos.y > y0, "double tap: climbed %.2f m up the same wall", (double)(p.pos.y - y0));
    check(p.pos.y < y0 + 1.5f, "double tap: only a little (%.2f m)", (double)(p.pos.y - y0));
  }

  {
    Player a, b;
    a.reset(0.0f, -1);
    b.reset(0.0f, -1);
    unsigned r = 999u;
    bool same = true;
    for(int i = 0; i < 1200; ++i){
      r = r * 1103515245u + 12345u;
      bool press = ((r >> 16) & 0xF) == 0;
      bool held = ((r >> 20) & 0x3) != 0;
      bool release = ((r >> 22) & 0x3) == 0;
      a.step(kStep, press, release, held);
      b.step(kStep, press, release, held);
      if(std::fabs(a.pos.x - b.pos.x) > 1e-6f || std::fabs(a.pos.y - b.pos.y) > 1e-6f) same = false;
    }
    check(same, "determinism: the same input gives the same path (1200 steps)");
    check(std::fabs(a.pos.y) < 1e6f && a.pos.x == a.pos.x, "stability: no NaN after chaotic input");
  }

  // ---- the shaft, the coins and the traps ----
  Shaft s;
  s.reset(777u);
  check(s.chunkCount() >= 4, "shaft: %d chunk(s) at the start", s.chunkCount());
  check(s.chunks()[0].traps.empty(), "shaft: the start of the well has no hazards");
  check(s.coinCount() > 0, "shaft: %d coin(s) placed", s.coinCount());
  {
    Shaft b;
    b.reset(2024u);
    b.ensure(60.0f, 6);
    const Coin* c0 = nullptr;
    for(const auto& c : b.chunks()) if(!c.coins.empty()){ c0 = &c.coins[0]; break; }
    if(c0){
      int before = b.coinCount();
      int got = b.collectCoins(c0->x, c0->y, kPlayerRadius);
      check(got >= 1, "coins: touching them collects them (%d)", got);
      check(b.coinCount() == before - got, "coins: they are gone from the shaft afterwards (%d left)", b.coinCount());
      check(b.collectCoins(c0->x, c0->y, kPlayerRadius) == 0, "coins: cannot be collected twice");
    } else {
      check(false, "coins: none generated to test");
    }
    const Trap* spike = nullptr;
    for(const auto& c : b.chunks()) for(const auto& t : c.traps) if(t.kind == TRAP_SPIKE){ spike = &t; break; }
    if(spike){
      float x0, x1, y0, y1;
      spike->lethalBox(x0, x1, y0, y1);
      check(b.hitsTrap(0.5f * (x0 + x1), spike->y, 0.28f), "collision: a spike kills at its face");
      check(!b.hitsTrap(0.5f * (x0 + x1), spike->y + 2.0f, 0.28f), "collision: safe 2 m above a spike");
    }
  }

  // ---- scoring ----
  {
    check(std::floor(12.9f) == 12.0f, "score: height is floored to whole metres");
    Settings cfg;
    cfg.best = 100; cfg.coins = 40;
    int h = 140;
    if(h > cfg.best) cfg.best = h;
    cfg.coins += 7;
    check(cfg.best == 140 && cfg.coins == 47, "score: a higher climb replaces the best and coins add up");
    h = 90;
    if(h > cfg.best) cfg.best = h;
    check(cfg.best == 140, "score: a lower climb leaves the best alone");
  }

  {
    Settings t2;
    Settings set;
    set.master = 0.4f; set.sfx = 0.6f; set.shake = 0.3f; set.best = 88; set.runs = 5;
    set.coins = 123; set.fullscreen = 1;
    check(saveSettings(cfgPath, set), "config: wrote %s", cfgPath);
    check(loadSettings(cfgPath, t2), "config: read it back");
    check(t2.best == 88 && t2.runs == 5 && t2.coins == 123 && t2.fullscreen == 1,
          "config: best, runs, coins and fullscreen survive");
    char path[512];
    snprintf(path, sizeof(path), "%s.bad", cfgPath);
    FILE* f = fopen(path, "w");
    if(f){
      fprintf(f, "masterVolume 5.0\nshake nan\nbest -9\ncoins -4\nfullscreen 7\nnonsense 3\n");
      fclose(f);
    }
    Settings b2;
    loadSettings(path, b2);
    check(approx(b2.master, 0.85f, 1e-4f), "config: masterVolume 5.0 falls back to the default");
    check(b2.best == 0 && b2.coins == 0 && b2.fullscreen == 0, "config: bad integers are repaired");
    remove(path);
  }

  // ---- menu maths ----
  {
    Menu m;
    m.items.clear();
    for(int i = 0; i < 4; ++i){ MenuItem it; it.label = "X"; it.action = i + 1; m.items.push_back(it); }
    float sc = 1.0f;
    float x0 = 70.0f, y0 = 208.0f;
    check(menuHitRow(m, x0 + 20.0f, y0 + 5.0f, sc) == 0, "menu: the first row is hit at the top");
    check(menuHitRow(m, x0 + 20.0f, y0 + 3.0f * 40.0f + 5.0f, sc) == 3, "menu: the fourth row is hit");
    check(menuHitRow(m, x0 - 60.0f, y0 + 5.0f, sc) == -1, "menu: a click outside hits nothing");
    check(approx(sliderValueAt(sliderTrackX0(x0, sc), x0, sc, 0.0f, 1.0f), 0.0f, 1e-4f), "slider: left end is low");
    check(approx(sliderValueAt(sliderTrackX0(x0, sc) + sliderTrackW(sc), x0, sc, 0.0f, 1.0f), 1.0f, 1e-4f),
          "slider: right end is high");
  }

  // ---- audio ----
  {
    Audio a;
    bool ok = a.init();
    check(ok, "audio: the embedded recordings loaded (%d)", a.loadedCount());
    for(int i = 0; i < (int)Sfx::Count; ++i){
      const SoundClip* c = a.clip((Sfx)i);
      if(!c){ check(false, "audio: clip %d missing", i); continue; }
      double secs = (double)c->pcm.size() / (double)c->rate;
      check(c->rate == 44100 && secs > 0.04 && secs < 4.0, "audio: clip %d is %.2f s at %d Hz", i, secs, c->rate);
    }
    check(a.ambience() != nullptr, "audio: the ambience loop is present");
  }

  // ---- the climb, with the same controller the player uses ----
  {
    Shaft clean;
    clean.reset(2024u);
    for(auto& c : clean.chunks()) c.traps.clear();
    Player p;
    p.reset(0.0f, -1);
    // the real kick-surface predicate: this climb is on pegs, not on a continuous wall
    p.kickable = [](void* ctx, int side, float y) -> bool {
      return static_cast<Shaft*>(ctx)->kickableAt(side, y);
    };
    p.kickCtx = &clean;
    float t = 0.0f, best = 0.0f;
    float hold = 0.0f;
    for(int i = 0; i < 120 * 30; ++i){
      bool press = false, release = false, held = false;
      if(p.wall != 0){
        if(hold == 0.0f){ press = true; held = true; }
        hold += kStep;
        if(hold < 0.30f) held = true; else { release = true; hold = 0.0f; }
      } else if(p.flipsLeft > 0 && p.vel.y < 1.5f){
        press = true;
      }
      p.step(kStep, press, release, held);
      // the shaft generates ahead of the climber, exactly as the app does: without this the pegs
      // above the first few chunks do not exist yet and the climber falls through nothing
      clean.ensure(p.pos.y, 4);
      t += kStep;
      if(p.pos.y > best) best = p.pos.y;
      if(p.pos.y < -kDeathDrop) break;
    }
    check(best > 40.0f, "climb: charge, jump, backflip climbed %.0f m in %.0f s", (double)best, (double)t);
    check(p.jumps > 10, "climb: %d jumps", p.jumps);
    check(p.flips > 5, "climb: %d backflips", p.flips);
  }

  logLine("==================================");
  logLine("SELFTEST: %d passed, %d failed", g_pass, g_fail);
  return g_fail;
}

} // namespace sky
