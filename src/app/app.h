#pragma once
// SKYWELL - a wall-kick climbing arcade game. Pure C++17 and OpenGL 3.3, no engine.
#include <string>
#include <vector>
#include "../core/math.h"
#include "../render/renderer.h"
#include "../audio/audio.h"
#include "../platform/platform.h"
#include "../ui/menu.h"
#include "../game/shaft.h"
#include "../game/player.h"

namespace sky {

enum State { ST_MENU = 0, ST_SETTINGS, ST_HELP, ST_PLAY, ST_OVER };

struct Settings {
  float master = 0.85f;
  float sfx = 0.90f;
  float shake = 0.70f;
  int   best = 0;
  int   runs = 0;
  int   coins = 0;
  int   fullscreen = 0;
};

void clampSettings(Settings& s);
bool loadSettings(const char* path, Settings& s);
bool saveSettings(const char* path, const Settings& s);

struct Particle {
  float x = 0, y = 0, vx = 0, vy = 0, life = 0, maxLife = 1, size = 0.08f;
  Vec3 color;
};

struct Bot {
  float hold = 0.0f;
  bool pressing = false;
};

struct App {
  Platform* plat = nullptr;
  Renderer renderer;
  Audio audio;
  Shaft shaft;
  Player player;
  Settings cfg;

  std::string cfgPath = "skywell.cfg";
  std::string shotDir = "shots";
  std::string logPath = "skywell.log";

  State state = ST_MENU;
  Menu menu;
  Menu settings;

  float camX = 0.0f, camY = 2.2f;
  float menuCamY = 6.0f;
  float shakeMag = 0.0f, shakeT = 0.0f;
  float flash = 0.0f;          // milestone banner timer
  int   flashMark = 0;
  float runTime = 0.0f;
  float overTime = 0.0f;
  bool  newBest = false;
  int   prevBest = 0;
  float hintTimer = 0.0f;
  bool  hintDone = false;   // the centre tutorial line is gone for good once it has been earned
  Bot   bot;

  Particle parts[80];
  Mesh baseMesh;
  bool baseUploaded = false;
  Mesh diagMesh;               // a throwaway mesh handle for the diagnostics page
  int  dragSlider = -1;
  float fps = 0.0f;
  int  framesDrawn = 0;
  float lastSwap = 0.0f;
  float shotTimer = 0.0f;
  int  shotsTaken = 0;
  float benchAccum = 0.0f;
  int  benchFrames = 0;
  double benchWorst = 0.0;

  void startRun(unsigned seed);
  void updatePlay(float dt, bool press, bool release, bool held);
  void updateMenu(float dt);
  void die();
  void emitParticles(float x, float y, int count, Vec3 color, float speed);
  void updateParticles(float dt);
};

// app/ui.cpp
void buildMenus(App& app);
int menuHitRow(const Menu& m, float mx, float my, float s);
void handleMenuInput(App& app, const RawInput& in, float scale);
void drawMenuScreen(App& app, const RawInput& in);
void drawSettingsScreen(App& app, const RawInput& in);
void drawHelpScreen(App& app, const RawInput& in);
void drawOverScreen(App& app, const RawInput& in);
void applySettings(App& app);

// app/render.cpp
void renderWorld(App& app, float dt, bool menuCamera);
void renderHud(App& app);
void uploadChunks(App& app);
Vec3 skyColorFor(float y, int theme = 0);

// app/main.cpp
int runApp(int argc, char** argv);

} // namespace sky
