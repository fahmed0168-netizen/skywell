#include "app.h"
#include "../core/log.h"
#include "../render/gl_api.h"
#include "../tests/selftest.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>

namespace sky {

static Platform* g_glPlatform = nullptr;
static void* platformProc(const char* name){ return g_glPlatform ? g_glPlatform->glProc(name) : nullptr; }

struct Args {
  int   width = 1280, height = 720;
  bool  fullscreen = false;
  bool  selftest = false;
  bool  audiotest = false;
  bool  bot = false;
  float shots = 0.0f;
  float inputtest = 0.0f;
  int   bench = 0;
  int   shotTarget = 12;
  unsigned seed = 1;
  std::string shotDir = "shots";
  std::string logPath = "skywell.log";
  std::string cfgPath = "skywell.cfg";
};

static bool bootGraphics(App& app, const Args& a){
  app.plat = createPlatform();
  if(!app.plat->init("SKYWELL", a.width, a.height, a.fullscreen)){
    logLine("FATAL: could not create the window / OpenGL context");
    return false;
  }
  g_glPlatform = app.plat;
  const char* missing = nullptr;
  if(!glLoadFunctions(platformProc, &missing)){
    logLine("FATAL: missing OpenGL entry point: %s", missing ? missing : "?");
    return false;
  }
  if(!app.renderer.init()){ logLine("FATAL: renderer init failed"); return false; }
  app.renderer.setViewport(a.width, a.height);
  app.audio.init();
  bool dev = app.plat->startAudio(app.audio);
  logLine("[audio] device %s, %d recording(s) loaded", dev ? "open" : "NOT open", app.audio.loadedCount());
  app.audio.setMaster(app.cfg.master);
  logLine("[gl] %s | %s", app.renderer.glVersion(), app.renderer.glRenderer());
  return true;
}

// The auto-player: cling, charge for a moment, release, and backflip near the top of the arc.
// It is a rhythm player, not a good one: it does not look at what is coming.
static void botDecide(App& app, bool& press, bool& release, bool& held){
  press = release = held = false;
  const Player& p = app.player;
  if(!p.alive) return;
  if(p.wall != 0){
    if(!app.bot.pressing){
      press = true; held = true; app.bot.pressing = true; app.bot.hold = 0.0f;
    } else {
      app.bot.hold += 1.0f / 120.0f;
      if(app.bot.hold < 0.34f) held = true;
      else { release = true; app.bot.pressing = false; }
    }
  } else {
    app.bot.pressing = false;
    if(p.flipsLeft > 0 && p.vel.y < 1.5f) press = true;    // backflip at the top of the arc
  }
}

// ---------------------------------------------------------------- interactive

static int runInteractive(App& app, Args& a){
  loadSettings(a.cfgPath.c_str(), app.cfg);
  if(!bootGraphics(app, a)) return 2;
  app.cfgPath = a.cfgPath;
  app.shotDir = a.shotDir;
  saveSettings(app.cfgPath.c_str(), app.cfg);
  buildMenus(app);
  app.shaft.reset(2024u);
  if(a.bot) app.startRun(a.seed);
  else app.state = ST_MENU;

  const float step = 1.0f / 120.0f;
  float acc = 0.0f;
  bool wasHeld = false;
  double prev = app.plat->now();
  double fpsClock = prev;
  int fpsFrames = 0;

  while(true){
    RawInput in;
    if(!app.plat->pump(in)) break;
    if(in.resized || in.winW != app.renderer.width() || in.winH != app.renderer.height())
      app.renderer.setViewport(in.winW, in.winH);

    double now = app.plat->now();
    float dt = (float)(now - prev);
    prev = now;
    if(dt > 0.20f) dt = 0.20f;
    if(dt < 0.0f) dt = 0.0f;
    float s = app.renderer.hudScale();

    if(app.state == ST_PLAY){
      if(in.pressed[KEY_ESC]){
        app.state = ST_MENU;
        app.audio.play(Sfx::UiClick, app.cfg.sfx);
      } else if(in.pressed[KEY_R]){
        app.startRun(app.shaft.seed() + 1u);
      } else {
        bool press = in.pressed[KEY_SPACE] || in.clicked;
        bool held = in.down[KEY_SPACE] || in.mouseDown;
        bool release = (a.bot || wasHeld) && !held;
        if(a.bot) botDecide(app, press, release, held);
        wasHeld = held;
        acc += dt;
        int guard = 0;
        while(acc >= step && guard < 10 && app.state == ST_PLAY){
          app.updatePlay(step, press, release, held);
          press = false; release = false;
          acc -= step;
          ++guard;
        }
        if(app.state != ST_PLAY) acc = 0.0f;
      }
    } else if(app.state == ST_OVER){
      app.overTime += dt;
      app.updateParticles(dt);
      app.shakeMag = damp(app.shakeMag, 0.0f, 4.0f, dt);
      app.shakeT += dt;
      handleMenuInput(app, in, s);
    } else {
      handleMenuInput(app, in, s);
      app.updateMenu(dt);
    }
    app.shakeT += dt;
    if(app.state == ST_PLAY) app.shakeMag = damp(app.shakeMag, 0.0f, 7.0f, dt);

    uploadChunks(app);
    bool menuCam = (app.state == ST_MENU || app.state == ST_SETTINGS || app.state == ST_HELP);
    renderWorld(app, dt, menuCam);
    renderHud(app);
    if(app.state == ST_MENU) drawMenuScreen(app, in);
    else if(app.state == ST_SETTINGS) drawSettingsScreen(app, in);
    else if(app.state == ST_HELP) drawHelpScreen(app, in);
    else if(app.state == ST_OVER) drawOverScreen(app, in);
    app.plat->swap();

    ++fpsFrames;
    if(now - fpsClock > 1.0){
      app.fps = (float)fpsFrames / (float)(now - fpsClock);
      fpsFrames = 0;
      fpsClock = now;
      if(app.state == ST_PLAY)
        logLine("[play] %d m  fps %.1f  chunks %d  traps %d  draw calls %d", (int)app.player.maxY,
                (double)app.fps, app.shaft.chunkCount(), app.shaft.trapCount(), app.renderer.drawCalls());
    }
  }
  logLine("[app] window closed");
  app.plat->shutdown();
  return 0;
}

// ---------------------------------------------------------------- screenshots

static void shotName(App& app, char* out, size_t n, const char* tag){
  snprintf(out, n, "%s/%s-%02d.ppm", app.shotDir.c_str(), tag, app.shotsTaken + 1);
}

static int runShots(App& app, Args& a){
  loadSettings(a.cfgPath.c_str(), app.cfg);
  if(!bootGraphics(app, a)) return 2;
  app.cfgPath = a.cfgPath;
  app.shotDir = a.shotDir;
  buildMenus(app);
  app.shaft.reset(2024u);
  app.state = ST_MENU;

  const float step = 1.0f / 120.0f;
  char path[512];

  // 1. the menu, over the living well
  for(int i = 0; i < 90; ++i){ RawInput in; app.plat->pump(in); app.updateMenu(step); }
  uploadChunks(app);
  renderWorld(app, step, true);
  RawInput in0; memset(&in0, 0, sizeof(in0));
  in0.mouseX = 200.0f * app.renderer.hudScale();
  in0.mouseY = 212.0f * app.renderer.hudScale();
  renderHud(app);
  drawMenuScreen(app, in0);
  app.plat->swap();
  shotName(app, path, sizeof(path), "menu");
  app.renderer.screenshot(path);
  ++app.shotsTaken;
  logLine("[shot] %s (menu)", path);

  // 2. the climb, then the fall
  unsigned seed = a.seed;
  while(app.shotsTaken < a.shotTarget){
    app.startRun(seed);
    float t = 0.0f, next = 1.1f;
    bool capturedOver = false;
    bool capturedFlip = false;
    while(t < 70.0f){
      RawInput in;
      if(!app.plat->pump(in)) break;
      if(app.state == ST_PLAY){
        bool bp, br, bh; botDecide(app, bp, br, bh); app.updatePlay(step, bp, br, bh);
        app.shakeMag = damp(app.shakeMag, 0.0f, 7.0f, step);
      } else if(app.state == ST_OVER){
        app.overTime += step;
        app.updateParticles(step);
        if(!capturedOver){
          uploadChunks(app);
          renderWorld(app, step, false);
          renderHud(app);
          drawOverScreen(app, in);
          app.plat->swap();
          shotName(app, path, sizeof(path), "over");
          app.renderer.screenshot(path);
          ++app.shotsTaken;
          logLine("[shot] %s (over at %d m)", path, (int)app.player.maxY);
          capturedOver = true;
        }
        break;
      }
      t += step;
      // a frame mid-backflip: the move that gains the height, caught while it is actually spinning
      if(app.state == ST_PLAY && !capturedFlip && std::fabs(app.player.spin) > 1.6f){
        uploadChunks(app);
        renderWorld(app, step, false);
        renderHud(app);
        app.plat->swap();
        shotName(app, path, sizeof(path), "flip");
        app.renderer.screenshot(path);
        ++app.shotsTaken;
        capturedFlip = true;
        logLine("[shot] %s (backflip: spin %.2f rad at %d m)", path, (double)app.player.spin,
                (int)app.player.maxY);
      }
      if(t >= next && app.state == ST_PLAY){
        uploadChunks(app);
        renderWorld(app, step, false);
        renderHud(app);
        app.plat->swap();
        shotName(app, path, sizeof(path), "climb");
        app.renderer.screenshot(path);
        ++app.shotsTaken;
        logLine("[shot] %s height %d m, %d trap(s) in the shaft, %d chunk(s), draw calls %d",
                path, (int)app.player.maxY, app.shaft.trapCount(), app.shaft.chunkCount(),
                app.renderer.drawCalls());
        next += 1.35f;
        if(app.shotsTaken >= a.shotTarget) break;
      }
    }
    seed += 7u;
    if(app.shotsTaken >= a.shotTarget) break;
  }
  logLine("[shots] %d screenshot(s) written to %s", app.shotsTaken, app.shotDir.c_str());
  app.plat->shutdown();
  return 0;
}

// ---------------------------------------------------------------- real input test

static int runInputTest(App& app, Args& a){
  loadSettings(a.cfgPath.c_str(), app.cfg);
  if(!bootGraphics(app, a)) return 2;
  buildMenus(app);
  app.startRun(a.seed);
  const float step = 1.0f / 120.0f;
  double t0 = app.plat->now();
  double nextPress = 0.0;
  bool pressDown = false;
  double pressAt = 0.0;
  int posted = 0;
  logLine("[input] posting real WM_KEYDOWN/WM_KEYUP for SPACE to this window for %.1f s",
          (double)a.inputtest);
  while(true){
    RawInput in;
    if(!app.plat->pump(in)) break;
    double now = app.plat->now() - t0;
    if(now >= a.inputtest) break;
    if(!pressDown && now >= nextPress){
      app.plat->injectKey(0x20, true);       // VK_SPACE, the same message a keyboard sends
      pressDown = true; pressAt = now; ++posted;
    } else if(pressDown && now - pressAt > 0.06){
      app.plat->injectKey(0x20, false);
      pressDown = false;
      nextPress = now + 0.10;
    }
    if(app.state == ST_PLAY) app.updatePlay(step, in.pressed[KEY_SPACE] || in.clicked, false, in.down[KEY_SPACE] || in.mouseDown);
    uploadChunks(app);
    renderWorld(app, step, false);
    renderHud(app);
    app.plat->swap();
  }
  int kicks = app.player.jumps;
  int height = (int)app.player.maxY;
  bool ok = (kicks > 0 && height > 3);
  logLine("[input] posted %d space press(es); the game saw %d kick(s) and climbed %d m -> %s",
          posted, kicks, height, ok ? "PASS" : "FAIL");
  app.plat->shutdown();
  return ok ? 0 : 1;
}

// ---------------------------------------------------------------- audio

static int runAudioTest(App& app, Args& a){
  loadSettings(a.cfgPath.c_str(), app.cfg);
  if(!bootGraphics(app, a)) return 2;
  const char* names[(int)Sfx::Count] = {"ui-click", "kick", "flip", "land", "die", "best"};
  for(int i = 0; i < (int)Sfx::Count; ++i){
    const SoundClip* c = app.audio.clip((Sfx)i);
    if(c){
      logLine("[audio] %-9s %6d frames (%.2f s)", names[i], (int)c->pcm.size(),
              (double)c->pcm.size() / 44100.0);
      app.audio.play((Sfx)i, 1.0f);
    } else {
      logLine("[audio] %-9s MISSING", names[i]);
    }
    double t0 = app.plat->now();
    while(app.plat->now() - t0 < 0.85){
      RawInput in; app.plat->pump(in);
      app.plat->sleepMs(10);
    }
  }
  const SoundClip* amb = app.audio.ambience();
  logLine("[audio] ambience %s", amb ? "loaded" : "MISSING");
  app.audio.startAmbience(0.5f);
  double t0 = app.plat->now();
  while(app.plat->now() - t0 < 1.5){ RawInput in; app.plat->pump(in); app.plat->sleepMs(10); }
  logLine("[audio] mixer produced %ld frames, %d voice(s) active", app.audio.framesMixed(),
          app.audio.activeVoices());
  app.plat->shutdown();
  return app.audio.loadedCount() > 0 ? 0 : 1;
}

// ---------------------------------------------------------------- bench

static int runBench(App& app, Args& a){
  loadSettings(a.cfgPath.c_str(), app.cfg);
  if(!bootGraphics(app, a)) return 2;
  buildMenus(app);
  app.startRun(a.seed);
  const float step = 1.0f / 120.0f;
  int frames = a.bench > 0 ? a.bench : 240;
  double worst = 0.0, total = 0.0;
  double prev = app.plat->now();
  for(int i = 0; i < frames; ++i){
    RawInput in;
    app.plat->pump(in);
    bool bp, br, bh; botDecide(app, bp, br, bh); app.updatePlay(step, bp, br, bh);
    uploadChunks(app);
    renderWorld(app, step, false);
    renderHud(app);
    app.plat->swap();
    double now = app.plat->now();
    double d = now - prev;
    prev = now;
    total += d;
    if(d > worst) worst = d;
  }
  logLine("[bench] %d frames, average %.2f ms (%.1f fps), worst %.2f ms, height %d m, %d chunk(s), %d trap(s)",
          frames, 1000.0 * total / frames, frames / total, 1000.0 * worst, (int)app.player.maxY,
          app.shaft.chunkCount(), app.shaft.trapCount());
  logLine("[bench] note: this machine renders with Mesa llvmpipe in software; the numbers are not a GT 210 measurement");
  app.plat->shutdown();
  return 0;
}

// ---------------------------------------------------------------- entry

int runApp(int argc, char** argv){
  Args a;
  for(int i = 1; i < argc; ++i){
    if(!strcmp(argv[i], "--selftest")) a.selftest = true;
    else if(!strcmp(argv[i], "--audiotest")) a.audiotest = true;
    else if(!strcmp(argv[i], "--bot")) a.bot = true;
    else if(!strcmp(argv[i], "--fullscreen")) a.fullscreen = true;
    else if(!strcmp(argv[i], "--res") && i + 1 < argc) sscanf(argv[++i], "%dx%d", &a.width, &a.height);
    else if(!strcmp(argv[i], "--shots") && i + 1 < argc) a.shots = (float)atof(argv[++i]);
    else if(!strcmp(argv[i], "--shottarget") && i + 1 < argc) a.shotTarget = atoi(argv[++i]);
    else if(!strcmp(argv[i], "--inputtest") && i + 1 < argc) a.inputtest = (float)atof(argv[++i]);
    else if(!strcmp(argv[i], "--bench") && i + 1 < argc) a.bench = atoi(argv[++i]);
    else if(!strcmp(argv[i], "--seed") && i + 1 < argc) a.seed = (unsigned)strtoul(argv[++i], nullptr, 10);
    else if(!strcmp(argv[i], "--shotdir") && i + 1 < argc) a.shotDir = argv[++i];
    else if(!strcmp(argv[i], "--log") && i + 1 < argc) a.logPath = argv[++i];
    else if(!strcmp(argv[i], "--cfg") && i + 1 < argc) a.cfgPath = argv[++i];
  }
  logInit(a.logPath.c_str());
  logLine("SKYWELL - wall kick climbing game, built %s %s", __DATE__, __TIME__);

  App app;
  app.cfgPath = a.cfgPath;
  app.shotDir = a.shotDir;
  app.logPath = a.logPath;

  if(a.selftest){
    int rc = runSelftest(app, a.cfgPath.c_str());
    logShutdown();
    return rc;
  }
  int rc = 0;
  if(a.shots > 0.0f)        rc = runShots(app, a);
  else if(a.inputtest > 0.0f) rc = runInputTest(app, a);
  else if(a.audiotest)      rc = runAudioTest(app, a);
  else if(a.bench > 0)      rc = runBench(app, a);
  else                      rc = runInteractive(app, a);
  logShutdown();
  return rc;
}

} // namespace sky

int main(int argc, char** argv){ return sky::runApp(argc, argv); }
