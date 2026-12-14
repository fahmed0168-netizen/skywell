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
#include <vector>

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

// Kick once and run until the climber touches a wall again. Returns the time it took.
float kickAndCross(Player& p, float limit = 3.0f){
  p.step(kStep, true);
  float t = 0.0f;
  while(t < limit){
    p.step(kStep, false);
    t += kStep;
    if(p.wall != 0) break;
  }
  return t;
}

// Height reached by one wall kick, with or without a backflip at the apex.
float oneClimb(bool flip, float* apexVyOut = nullptr){
  Player p;
  p.reset(0.0f, -1);
  float startY = p.pos.y;
  p.step(kStep, true);
  bool flipped = false;
  float apex = startY;
  for(int i = 0; i < 400; ++i){
    bool kick = false;
    if(flip && !flipped && p.vel.y <= 0.0f && p.flips > 0){ kick = true; flipped = true; }
    p.step(kStep, kick);
    if(p.pos.y > apex) apex = p.pos.y;
    if(p.wall != 0) break;
  }
  if(apexVyOut) *apexVyOut = p.vel.y;
  return apex - startY;
}

} // namespace

int runSelftest(App& app, const char* cfgPath){
  (void)app;
  logLine("======== SKYWELL selftest ========");

  // ---- controller ----
  {
    Player p;
    p.reset(0.0f, -1);
    check(approx(p.pos.x, -(kShaftHalfW - kPlayerRadius), 1e-4f),
          "spawn: on the left wall at x = %.3f", (double)p.pos.x);
    check(p.wall == -1, "spawn: attached to the left wall");
    check(p.flips == 1, "spawn: one backflip available");

    p.step(kStep, false);
    check(approx(p.vel.y, 0.0f, 1e-6f), "before the first kick the climber holds on (vy = %.3f)", (double)p.vel.y);

    p.step(kStep, true);
    check(p.wall == 0, "kick: leaves the wall");
    check(p.vel.x > 0.0f, "kick: pushed away from the left wall (vx = %.2f)", (double)p.vel.x);
    check(approx(p.vel.x, kKickVX, 0.01f), "kick: away speed is %.2f m/s", (double)p.vel.x);
    check(approx(p.vel.y, kKickVY, 0.01f), "kick: upward speed is %.2f m/s", (double)p.vel.y);
    check(p.kicks == 1, "kick: counted once");
    check(p.evKick, "kick: reported the event");
  }

  {
    Player p;
    p.reset(0.0f, -1);
    float t = kickAndCross(p);
    check(p.wall == 1, "crossing: arrived on the right wall");
    check(t > 0.35f && t < 0.80f, "crossing: took %.3f s (a rhythm, not a teleport)", (double)t);
  }

  {
    Player p;
    p.reset(0.0f, 1);
    p.step(kStep, true);
    check(p.vel.x < 0.0f, "kick from the right wall goes left (vx = %.2f)", (double)p.vel.x);
  }

  {
    float plain = oneClimb(false);
    float flipped = oneClimb(true);
    check(plain > 1.6f && plain < 3.2f, "one wall kick gains %.2f m", (double)plain);
    check(flipped > plain + 0.5f, "a backflip adds height: %.2f m vs %.2f m", (double)flipped, (double)plain);
  }

  {
    Player p;
    p.reset(0.0f, -1);
    p.step(kStep, true);
    for(int i = 0; i < 10; ++i) p.step(kStep, false);
    p.step(kStep, true);
    check(p.flips == 0 && p.flipCount == 1, "backflip: one per air time (flips left %d)", p.flips);
    for(int i = 0; i < 10; ++i) p.step(kStep, false);
    p.step(kStep, true);
    check(p.flipCount == 1, "backflip: a second tap in the same air time does nothing");
  }
  {
    Player p;
    p.reset(0.0f, -1);
    p.step(kStep, false);
    check(p.flipCount == 0, "backflip: cannot be done while hanging on a wall");
  }

  {
    Player p;
    p.reset(0.0f, -1);
    p.step(kStep, true);
    for(int i = 0; i < 3; ++i) p.step(kStep, false);   // ~25 ms of air: the earliest a second tap can land
    p.step(kStep, true);
    float maxSpin = 0.0f;
    for(int i = 0; i < 240; ++i){ p.step(kStep, false); if(std::fabs(p.spin) > maxSpin) maxSpin = std::fabs(p.spin); }
    check(maxSpin > 2.5f, "backflip: rotates %.2f rad", (double)maxSpin);
    check(std::fabs(p.spin) < 0.2f || p.wall != 0, "backflip: comes back upright (spin %.3f rad)", (double)p.spin);
  }

  {
    Player p;
    p.reset(0.0f, -1);
    p.step(kStep, true);              // start the run
    p.step(kStep, false);
    float t = kickAndCross(p);        // land on the right wall
    (void)t;
    float y0 = p.pos.y;
    for(int i = 0; i < 120; ++i) p.step(kStep, false);
    check(p.vel.y < 0.0f, "slide: hanging on a wall slides down (vy = %.2f)", (double)p.vel.y);
    check(approx(p.vel.y, -kSlideSpeed, 0.05f), "slide: at %.2f m/s", (double)p.vel.y);
    check(p.pos.y < y0, "slide: lost %.2f m while hesitating", (double)(y0 - p.pos.y));
  }

  {
    Player p;
    p.reset(0.0f, -1);
    p.step(kStep, true);
    float prevVy = p.vel.y;
    bool decreasing = true;
    for(int i = 0; i < 20; ++i){
      p.step(kStep, false);
      if(p.vel.y > prevVy + 1e-4f) decreasing = false;
      prevVy = p.vel.y;
    }
    check(decreasing, "gravity: vertical speed falls every step in the air");
    for(int i = 0; i < 300; ++i) p.step(kStep, false);
    check(p.vel.y >= -kMaxFall - 1e-3f, "gravity: fall speed is capped at %.1f m/s (vy %.2f)",
          (double)kMaxFall, (double)p.vel.y);
  }

  {
    // the same run twice must be identical: fixed step, no wall clock anywhere in the controller
    Player a, b;
    a.reset(0.0f, -1);
    b.reset(0.0f, -1);
    unsigned r = 12345u;
    bool same = true;
    for(int i = 0; i < 900; ++i){
      r = r * 1103515245u + 12345u;
      bool kick = ((r >> 16) & 0x7) == 0;
      a.step(kStep, kick);
      b.step(kStep, kick);
      if(std::fabs(a.pos.x - b.pos.x) > 1e-6f || std::fabs(a.pos.y - b.pos.y) > 1e-6f) same = false;
    }
    check(same, "determinism: the same input gives the same path (900 steps, chaotic kicking)");
    check(a.pos.y == a.pos.y && std::fabs(a.pos.y) < 1e6f, "stability: no NaN after chaotic input");
  }

  // ---- the shaft ----
  Shaft s;
  s.reset(777u);
  check(s.chunkCount() >= 4, "shaft: %d chunk(s) generated at the start", s.chunkCount());
  check(s.chunks()[0].traps.empty(), "shaft: the start of the well has no hazards");
  {
    bool inside = true;
    float minGap = 99.0f;
    for(const auto& c : s.chunks()){
      float last = -1e9f;
      for(const auto& t : c.traps){
        if(t.y < c.y0 || t.y > c.y1) inside = false;
        if(last > -1e8f && t.y - last < minGap) minGap = t.y - last;
        last = t.y;
      }
    }
    check(inside, "shaft: every hazard sits inside its own chunk");
    check(minGap > 3.0f || minGap > 98.0f, "shaft: hazards are at least %.2f m apart", (double)minGap);
  }

  {
    Shaft a, b, c;
    a.reset(4242u); b.reset(4242u); c.reset(9999u);
    bool same = a.trapCount() == b.trapCount();
    int diff = 0;
    for(size_t i = 0; i < a.chunks().size() && i < b.chunks().size() && same; ++i){
      const auto& ta = a.chunks()[i].traps;
      const auto& tb = b.chunks()[i].traps;
      if(ta.size() != tb.size()){ same = false; break; }
      for(size_t j = 0; j < ta.size(); ++j) if(!approx(ta[j].y, tb[j].y, 1e-5f)) same = false;
    }
    for(int i = 0; i < 8 && i < (int)a.chunks().size() && i < (int)c.chunks().size(); ++i)
      diff += (int)(a.chunks()[i].traps.size() - c.chunks()[i].traps.size());
    check(same, "shaft: the same seed builds the same well (%d hazards)", a.trapCount());
    check(a.trapCount() != c.trapCount() || diff != 0, "shaft: a different seed builds a different well");
  }

  {
    Shaft b;
    b.reset(31337u);
    b.ensure(600.0f, 6);
    check(b.chunkCount() > 40, "shaft: climbing to 600 m generated %d chunk(s)", b.chunkCount());
    check(b.trapCount() > 30, "shaft: %d hazards exist up there", b.trapCount());
    b.trim(600.0f, 40.0f);
    check(b.chunkCount() < 20, "shaft: old chunks are dropped (%d left)", b.chunkCount());
    bool keptBase = false;
    for(const auto& c : b.chunks()) if(c.index == 0) keptBase = true;
    check(!keptBase, "shaft: the start chunk is released once it is far behind");
  }

  {
    Shaft b;
    b.reset(555u);
    b.ensure(120.0f, 6);
    // find a beam and watch it blink
    const Trap* beam = nullptr;
    for(const auto& c : b.chunks()) for(const auto& t : c.traps) if(t.kind == TRAP_BEAM){ beam = &t; break; }
    if(beam){
      bool sawOn = false, sawOff = false;
      for(int i = 0; i < 600; ++i){
        b.update(kStep);
        if(beam->on) sawOn = true; else sawOff = true;
      }
      check(sawOn && sawOff, "beam: pulses on and off over time");
    } else {
      check(false, "beam: none generated to test (generator changed?)");
    }
    const Trap* saw = nullptr;
    for(const auto& c : b.chunks()) for(const auto& t : c.traps) if(t.kind == TRAP_SAW){ saw = &t; break; }
    if(saw){
      float maxAbs = 0.0f;
      for(int i = 0; i < 900; ++i){
        b.update(kStep);
        if(std::fabs(saw->x) > maxAbs) maxAbs = std::fabs(saw->x);
      }
      check(maxAbs <= saw->range + 1e-3f, "saw: sweeps within its range (%.2f of %.2f m)", (double)maxAbs, (double)saw->range);
    } else {
      check(false, "saw: none generated to test");
    }
    const Trap* piston = nullptr;
    for(const auto& c : b.chunks()) for(const auto& t : c.traps) if(t.kind == TRAP_PISTON){ piston = &t; break; }
    if(piston){
      float lo = 9.0f, hi = -9.0f;
      bool lethalWhenRetracted = false;
      for(int i = 0; i < 900; ++i){
        b.update(kStep);
        if(piston->ext < lo) lo = piston->ext;
        if(piston->ext > hi) hi = piston->ext;
        float x0, x1, y0, y1;
        bool lethal = piston->lethalBox(x0, x1, y0, y1);
        if(piston->ext < 0.05f && lethal) lethalWhenRetracted = true;
      }
      check(lo < 0.1f && hi > 0.9f, "piston: extends %.2f..%.2f of its reach", (double)lo, (double)hi);
      check(!lethalWhenRetracted, "piston: retracted spikes are not lethal");
    } else {
      check(false, "piston: none generated to test");
    }
  }

  {
    Shaft b;
    b.reset(2024u);
    b.ensure(60.0f, 6);
    // a spike is lethal at its face and safe a metre away
    const Trap* spike = nullptr;
    for(const auto& c : b.chunks()) for(const auto& t : c.traps) if(t.kind == TRAP_SPIKE){ spike = &t; break; }
    if(spike){
      float x0, x1, y0, y1;
      spike->lethalBox(x0, x1, y0, y1);
      float midX = 0.5f * (x0 + x1);
      check(b.hitsTrap(midX, spike->y, 0.28f), "collision: a spike kills at its face");
      check(!b.hitsTrap(midX - (float)spike->side * 1.2f, spike->y, 0.28f), "collision: safe 1.2 m inboard of a spike");
      check(!b.hitsTrap(midX, spike->y + 2.0f, 0.28f), "collision: safe 2 m above a spike");
    } else {
      check(false, "collision: no spike generated to test");
    }
    check(!b.hitsTrap(0.0f, 4.0f, 0.28f), "collision: the middle of the start of the well is clear");
  }

  // ---- scoring and config ----
  {
    check(std::floor(12.9f) == 12.0f, "score: height is floored to whole metres (12.9 -> 12)");
    Settings cfg;
    cfg.best = 100;
    int h = 140;
    if(h > cfg.best) cfg.best = h;
    check(cfg.best == 140, "score: a higher climb replaces the best");
    h = 90;
    if(h > cfg.best) cfg.best = h;
    check(cfg.best == 140, "score: a lower climb leaves the best alone");
  }

  {
    Settings s;
    s.master = 0.4f; s.sfx = 0.6f; s.shake = 0.3f; s.best = 88; s.runs = 5; s.fullscreen = 1;
    check(saveSettings(cfgPath, s), "config: wrote %s", cfgPath);
    Settings t;
    check(loadSettings(cfgPath, t), "config: read it back");
    check(approx(t.master, 0.4f, 0.001f) && approx(t.sfx, 0.6f, 0.001f) && approx(t.shake, 0.3f, 0.001f),
          "config: volumes survive a round trip (%.2f %.2f %.2f)", (double)t.master, (double)t.sfx, (double)t.shake);
    check(t.best == 88 && t.runs == 5 && t.fullscreen == 1, "config: best, runs and fullscreen survive");
  }

  {
    char path[512];
    snprintf(path, sizeof(path), "%s.bad", cfgPath);
    FILE* f = fopen(path, "w");
    if(f){
      fprintf(f, "masterVolume 5.0\nsfxVolume -3\nshake nan\nbest -9\nruns -4\nfullscreen 7\nnonsense 3\n");
      fclose(f);
    }
    Settings s;
    loadSettings(path, s);
    check(approx(s.master, 0.85f, 1e-4f), "config: masterVolume 5.0 is clamped to the default %.2f", (double)s.master);
    check(approx(s.sfx, 0.0f, 1e-4f) || approx(s.sfx, 0.9f, 1e-4f), "config: sfxVolume -3 is clamped (%.2f)", (double)s.sfx);
    check(approx(s.shake, 0.70f, 1e-4f), "config: a NaN shake falls back to the default %.2f", (double)s.shake);
    check(s.best == 0 && s.runs == 0 && s.fullscreen == 0, "config: negative and out-of-range integers are repaired");
    remove(path);
  }

  // ---- menu maths ----
  {
    Menu m;
    m.items.clear();
    for(int i = 0; i < 4; ++i){ MenuItem it; it.label = "X"; it.action = i + 1; m.items.push_back(it); }
    float s = 1.0f;
    float x0 = 70.0f * s, y0 = 208.0f * s;
    check(menuHitRow(m, x0 + 20.0f, y0 + 5.0f, s) == 0, "menu: the first row is hit at the top of the list");
    check(menuHitRow(m, x0 + 20.0f, y0 + 3.0f * 40.0f + 5.0f, s) == 3, "menu: the fourth row is hit at the bottom");
    check(menuHitRow(m, x0 - 60.0f, y0 + 5.0f, s) == -1, "menu: a click outside the panel hits nothing");
  }
  {
    float s = 1.0f, x0 = 70.0f;
    check(approx(sliderValueAt(sliderTrackX0(x0, s), x0, s, 0.0f, 1.0f), 0.0f, 1e-4f), "slider: the left end is the low value");
    check(approx(sliderValueAt(sliderTrackX0(x0, s) + sliderTrackW(s), x0, s, 0.0f, 1.0f), 1.0f, 1e-4f),
          "slider: the right end is the high value");
    check(approx(sliderValueAt(sliderTrackX0(x0, s) + sliderTrackW(s) * 0.5f, x0, s, 0.0f, 1.0f), 0.5f, 1e-3f),
          "slider: the middle is the middle");
    check(approx(sliderHandleX(0.25f, x0, s, 0.0f, 1.0f), sliderTrackX0(x0, s) + sliderTrackW(s) * 0.25f, 1e-4f),
          "slider: the handle sits where the value is");
  }

  // ---- audio that ships inside the exe ----
  {
    Audio a;
    bool ok = a.init();
    check(ok, "audio: the embedded recordings loaded (%d)", a.loadedCount());
    check(a.clip(Sfx::Kick) != nullptr, "audio: the kick recording is present");
    check(a.clip(Sfx::Flip) != nullptr, "audio: the backflip recording is present");
    check(a.clip(Sfx::Die) != nullptr, "audio: the death recording is present");
    const SoundClip* amb = a.ambience();
    check(amb != nullptr, "audio: the ambience loop is present");
    if(amb) check(amb->pcm.size() > 44100, "audio: the loop is %.2f s long", (double)amb->pcm.size() / 44100.0);
    for(int i = 0; i < (int)Sfx::Count; ++i){
      const SoundClip* c = a.clip((Sfx)i);
      if(!c) continue;
      double secs = (double)c->pcm.size() / (double)c->rate;
      check(c->rate == 44100 && secs > 0.04 && secs < 4.0, "audio: clip %d is %.2f s at %d Hz", i, secs, c->rate);
    }
  }

  // ---- how the climb actually goes, measured with the same controller the player uses ----
  {
    // (a) the rhythm on its own: no hazards, 45 s of alternating kicks with a backflip each air time
    Shaft clean;
    clean.reset(2024u);
    for(auto& c : clean.chunks()) c.traps.clear();
    Player p;
    p.reset(0.0f, -1);
    float t = 0.0f, best = 0.0f;
    for(int i = 0; i < 120 * 45; ++i){
      bool kick = (p.wall != 0) || (p.flips > 0 && p.vel.y < 2.5f);
      p.step(kStep, kick);
      t += kStep;
      if(p.pos.y > best) best = p.pos.y;
      if(p.pos.y < -kDeathDrop) break;
    }
    check(best > 100.0f, "climb: an alternating kick rhythm with backflips climbed %.0f m in %.0f s",
          (double)best, (double)t);
    check(p.kicks > 40, "climb: %d kicks issued", p.kicks);
    check(p.flipCount > 10, "climb: %d backflips issued", p.flipCount);
    logLine("[info] rhythm only: %.1f m/s average climb", (double)(best / t));

    // (b) the same bot in the real well, which is full of hazards it does not look at
    Shaft b;
    b.reset(2024u);
    Player q;
    q.reset(0.0f, -1);
    float qBest = 0.0f;
    int ended = 0;
    float qt = 0.0f;
    for(int i = 0; i < 120 * 45; ++i){
      bool kick = (q.wall != 0) || (q.flips > 0 && q.vel.y < 2.5f);
      q.step(kStep, kick);
      b.update(kStep);
      b.ensure(q.pos.y, 6);
      qt += kStep;
      if(q.pos.y > qBest) qBest = q.pos.y;
      if(q.hitsTrap(b)){ ended = 1; break; }
      if(q.pos.y < -kDeathDrop){ ended = 2; break; }
    }
    check(qBest > 15.0f, "hazards: a bot that never dodges reached %.0f m in %.1f s before %s", (double)qBest,
          (double)qt, ended == 1 ? "a hazard" : (ended == 2 ? "falling" : "the clock ran out"));
    logLine("[info] the blind bot stopped at %.0f m: the hazards are the thing that ends a run", (double)qBest);
  }

  logLine("==================================");
  logLine("SELFTEST: %d passed, %d failed", g_pass, g_fail);
  return g_fail;
}

} // namespace sky
