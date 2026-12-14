#include "app.h"
#include "../core/log.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace sky {

void clampSettings(Settings& s){
  if(!(s.master >= 0.0f) || !(s.master <= 1.0f)) s.master = 0.85f;   // catches NaN too
  if(!(s.sfx >= 0.0f) || !(s.sfx <= 1.0f)) s.sfx = 0.90f;
  if(!(s.shake >= 0.0f) || !(s.shake <= 1.0f)) s.shake = 0.70f;
  if(s.best < 0) s.best = 0;
  if(s.best > 100000) s.best = 100000;
  if(s.runs < 0) s.runs = 0;
  if(s.coins < 0) s.coins = 0;
  if(s.coins > 1000000) s.coins = 1000000;
  if(s.fullscreen != 0 && s.fullscreen != 1) s.fullscreen = 0;
}

bool loadSettings(const char* path, Settings& s){
  FILE* f = fopen(path, "r");
  if(!f){
    logLine("[cfg] %s not found, writing defaults", path);
    clampSettings(s);
    return false;
  }
  char line[256];
  char key[64];
  float v = 0.0f;
  int seen = 0;
  while(fgets(line, sizeof(line), f)){
    if(line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
    if(sscanf(line, "%63s %f", key, &v) != 2) continue;
    ++seen;
    if(!strcmp(key, "masterVolume")) s.master = v;
    else if(!strcmp(key, "sfxVolume")) s.sfx = v;
    else if(!strcmp(key, "shake")) s.shake = v;
    else if(!strcmp(key, "best")) s.best = (int)v;
    else if(!strcmp(key, "runs")) s.runs = (int)v;
    else if(!strcmp(key, "coins")) s.coins = (int)v;
    else if(!strcmp(key, "fullscreen")) s.fullscreen = (int)v;
    else logLine("[cfg] unknown key '%s' ignored", key);
  }
  fclose(f);
  Settings before = s;
  clampSettings(s);
  if(before.best != s.best || before.master != s.master || before.sfx != s.sfx || before.shake != s.shake)
    logLine("[cfg] values out of range were clamped on load");
  logLine("[cfg] loaded %d key(s) from %s: master=%.2f sfx=%.2f shake=%.2f best=%d runs=%d coins=%d fullscreen=%d",
          seen, path, (double)s.master, (double)s.sfx, (double)s.shake, s.best, s.runs, s.coins, s.fullscreen);
  return true;
}

bool saveSettings(const char* path, const Settings& in){
  Settings s = in;
  clampSettings(s);
  FILE* f = fopen(path, "w");
  if(!f){
    logLine("[cfg] could not write %s", path);
    return false;
  }
  fprintf(f, "# SKYWELL settings\n");
  fprintf(f, "masterVolume %.3f\n", (double)s.master);
  fprintf(f, "sfxVolume %.3f\n", (double)s.sfx);
  fprintf(f, "shake %.3f\n", (double)s.shake);
  fprintf(f, "best %d\n", s.best);
  fprintf(f, "runs %d\n", s.runs);
  fprintf(f, "coins %d\n", s.coins);
  fprintf(f, "fullscreen %d\n", s.fullscreen);
  fclose(f);
  logLine("[cfg] saved %s", path);
  return true;
}

void applySettings(App& app){
  clampSettings(app.cfg);
  saveSettings(app.cfgPath.c_str(), app.cfg);
  app.audio.setMaster(app.cfg.master);
  if(app.plat) app.plat->setFullscreen(app.cfg.fullscreen != 0);
  app.audio.play(Sfx::UiClick, app.cfg.sfx);
  logLine("[cfg] applied: master=%.2f sfx=%.2f shake=%.2f fullscreen=%d",
          (double)app.cfg.master, (double)app.cfg.sfx, (double)app.cfg.shake, app.cfg.fullscreen);
}

} // namespace sky
