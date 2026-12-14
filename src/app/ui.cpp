#include "app.h"
#include "../core/log.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>

namespace sky {

namespace {

const float kPanelX = 70.0f;
const float kPanelW = 560.0f;
const float kRowH = 40.0f;

float rowsTop(){ return 208.0f; }

}

int menuHitRow(const Menu& m, float mx, float my, float s){
  float x0 = kPanelX * s, y0 = rowsTop() * s;
  for(size_t i = 0; i < m.items.size(); ++i){
    float y = y0 + (float)i * kRowH * s;
    if(mx >= x0 && mx <= x0 + kPanelW * s && my >= y && my <= y + kRowH * s - 8.0f * s) return (int)i;
  }
  return -1;
}

namespace {

bool onSliderTrack(const MenuItem& it, float mx, float my, float x0, float s){
  if(!it.slider) return false;
  float tx = sliderTrackX0(x0, s) - 10.0f * s;
  float tw = sliderTrackW(s) + 20.0f * s;
  return mx >= tx && mx <= tx + tw;
}

void drawPanel(Renderer& r, float x, float y, float w, float h, float alpha){
  r.drawRect(x, y, w, h, Vec3{0.05f, 0.06f, 0.10f}, 0.72f * alpha);
  r.drawRect(x, y, w, 3.0f, Vec3{0.35f, 0.85f, 0.95f}, 0.85f * alpha);
  r.drawRect(x, y + h - 2.0f, w, 2.0f, Vec3{0.35f, 0.85f, 0.95f}, 0.55f * alpha);
}

void drawItem(Renderer& r, const MenuItem& it, float x, float y, float s, bool hover, float alpha){
  char buf[256];
  if(it.slider){
    snprintf(buf, sizeof(buf), "%s", it.label.c_str());
    r.drawText(x, y, 1.6f * s, hover ? Vec3{1, 1, 1} : Vec3{0.82f, 0.86f, 0.94f}, alpha, buf);
    float tx = sliderTrackX0(x, s), tw = sliderTrackW(s);
    r.drawRect(tx, y + 8.0f * s, tw, 5.0f * s, Vec3{0.22f, 0.26f, 0.34f}, 0.95f * alpha);
    float t = (it.hi > it.lo) ? (*(it.value) - it.lo) / (it.hi - it.lo) : 0.0f;
    if(t < 0.0f) t = 0.0f;
    if(t > 1.0f) t = 1.0f;
    r.drawRect(tx, y + 8.0f * s, tw * t, 5.0f * s, Vec3{0.35f, 0.85f, 0.95f}, 0.95f * alpha);
    float hx = sliderHandleX(*(it.value), x, s, it.lo, it.hi);
    r.drawRect(hx - 6.0f * s, y + 1.0f * s, 12.0f * s, 19.0f * s,
               hover ? Vec3{1.0f, 1.0f, 1.0f} : Vec3{0.80f, 0.86f, 0.94f}, alpha);
    snprintf(buf, sizeof(buf), it.fmt, (double)*(it.value));
    r.drawText(tx + tw + 18.0f * s, y, 1.4f * s, Vec3{0.70f, 0.95f, 0.85f}, alpha, buf);
  } else {
    snprintf(buf, sizeof(buf), "%s", it.label.c_str());
    Vec3 col = it.enabled ? (hover ? Vec3{1.0f, 1.0f, 1.0f} : Vec3{0.84f, 0.88f, 0.96f})
                          : Vec3{0.45f, 0.48f, 0.54f};
    r.drawText(x, y, 1.7f * s, col, alpha, buf);
    if(!it.note.empty()){
      float nw = r.textWidth(it.note.c_str(), 1.2f * s);
      r.drawText(x + kPanelW * s - 30.0f * s - nw, y + 4.0f * s, 1.2f * s,
                 Vec3{0.60f, 0.64f, 0.70f}, 0.9f * alpha, it.note.c_str());
    }
  }
}

void activate(App& app, int action){
  switch(action){
    case 1: app.audio.play(Sfx::UiClick, app.cfg.sfx);
            app.startRun((unsigned)(app.cfg.runs * 7919u + 13u)); break;
    case 2: app.audio.play(Sfx::UiClick, app.cfg.sfx); app.state = ST_MENU; break;
    case 3: app.audio.play(Sfx::UiClick, app.cfg.sfx); app.state = ST_HELP; break;
    case 4: app.audio.play(Sfx::UiClick, app.cfg.sfx); if(app.plat) app.plat->setTitle("SKYWELL - closing");
            app.state = ST_MENU; app.hintTimer = -1.0f; exit(0); break;
    case 5: app.audio.play(Sfx::UiClick, app.cfg.sfx); app.state = ST_SETTINGS; break;
    case 10: app.cfg.fullscreen = app.cfg.fullscreen ? 0 : 1;
             app.audio.play(Sfx::UiClick, app.cfg.sfx);
             if(app.plat) app.plat->setFullscreen(app.cfg.fullscreen != 0); break;
    case 11: applySettings(app); break;
    default: break;
  }
}

} // namespace

void buildMenus(App& app){
  app.menu.title = "SKYWELL";
  app.menu.subtitle = "A WALL-KICK CLIMB";
  app.menu.items.clear();
  { MenuItem it; it.label = "PLAY"; it.action = 1; app.menu.items.push_back(it); }
  { MenuItem it; it.label = "SETTINGS"; it.action = 5; app.menu.items.push_back(it); }
  { MenuItem it; it.label = "HOW TO PLAY"; it.action = 3; app.menu.items.push_back(it); }
  { MenuItem it; it.label = "QUIT"; it.action = 4; app.menu.items.push_back(it); }

  app.settings.title = "SETTINGS";
  app.settings.subtitle = "changes take effect when you press APPLY";
  app.settings.items.clear();
  { MenuItem it; it.label = "MASTER VOLUME"; it.slider = true; it.value = &app.cfg.master;
    it.lo = 0.0f; it.hi = 1.0f; it.fmt = "%.2f"; app.settings.items.push_back(it); }
  { MenuItem it; it.label = "EFFECTS VOLUME"; it.slider = true; it.value = &app.cfg.sfx;
    it.lo = 0.0f; it.hi = 1.0f; it.fmt = "%.2f"; app.settings.items.push_back(it); }
  { MenuItem it; it.label = "SCREEN SHAKE"; it.slider = true; it.value = &app.cfg.shake;
    it.lo = 0.0f; it.hi = 1.0f; it.fmt = "%.2f"; app.settings.items.push_back(it); }
  { MenuItem it; it.label = "FULLSCREEN"; it.action = 10; app.settings.items.push_back(it); }
  { MenuItem it; it.label = "APPLY"; it.action = 11; app.settings.items.push_back(it); }
  { MenuItem it; it.label = "BACK"; it.action = 2; app.settings.items.push_back(it); }
}

void handleMenuInput(App& app, const RawInput& in, float s){
  Menu& m = (app.state == ST_SETTINGS) ? app.settings : app.menu;
  int hover = menuHitRow(m, in.mouseX, in.mouseY, s);

  if(app.state == ST_HELP || app.state == ST_OVER){
    if(in.clicked || in.pressed[KEY_ESC] || in.pressed[KEY_ENTER]){
      if(app.state == ST_OVER && (in.pressed[KEY_SPACE] || in.clicked)){
        app.audio.play(Sfx::UiClick, app.cfg.sfx);
        app.startRun((unsigned)(app.cfg.runs * 7919u + 13u));
        return;
      }
      app.audio.play(Sfx::UiClick, app.cfg.sfx);
      app.state = ST_MENU;
    }
    return;
  }

  if(hover >= 0) m.selected = hover;

  // a click selects and fires; a drag on a slider keeps feeding it
  if(in.clicked && hover >= 0){
    m.selected = hover;
    MenuItem& it = m.items[(size_t)hover];
    if(it.slider){
      float x0 = kPanelX * s;
      if(onSliderTrack(it, in.mouseX, in.mouseY, x0, s)){
        *(it.value) = sliderValueAt(in.mouseX, x0, s, it.lo, it.hi);
        app.dragSlider = hover;
      }
    } else if(it.enabled){
      activate(app, it.action);
      return;
    }
  }
  if(!in.mouseDown) app.dragSlider = -1;
  if(in.mouseDown && app.dragSlider >= 0 && app.dragSlider < (int)m.items.size()){
    MenuItem& it = m.items[(size_t)app.dragSlider];
    if(it.slider){
      *(it.value) = sliderValueAt(in.mouseX, kPanelX * s, s, it.lo, it.hi);
    }
  }

  if(in.pressed[KEY_DOWN]) m.move(1);
  if(in.pressed[KEY_UP]) m.move(-1);
  if(in.pressed[KEY_ENTER]){
    if(m.selected >= 0 && m.selected < (int)m.items.size()){
      MenuItem& it = m.items[(size_t)m.selected];
      if(it.enabled && !it.slider) activate(app, it.action);
    }
  }
  if(in.pressed[KEY_LEFT] || in.pressed[KEY_RIGHT]){
    if(m.selected >= 0 && m.selected < (int)m.items.size()){
      MenuItem& it = m.items[(size_t)m.selected];
      if(it.slider){
        float d = (in.pressed[KEY_RIGHT] ? 0.05f : -0.05f);
        *(it.value) = clampf(*(it.value) + d, it.lo, it.hi);
      }
    }
  }
  if(in.pressed[KEY_ESC]){
    if(app.state == ST_SETTINGS){ app.state = ST_MENU; app.audio.play(Sfx::UiClick, app.cfg.sfx); }
  }
}

void drawMenuScreen(App& app, const RawInput& in){
  Renderer& r = app.renderer;
  float s = r.hudScale();
  char buf[160];
  r.beginHud();
  drawPanel(r, kPanelX * s, 120.0f * s, kPanelW * s, (rowsTop() - 120.0f + kRowH * (float)app.menu.items.size() + 60.0f) * s, 1.0f);
  r.drawText(kPanelX * s + 30.0f * s, 140.0f * s, 4.6f * s, Vec3{0.55f, 0.95f, 1.0f}, 1.0f, "SKYWELL");
  r.drawText(kPanelX * s + 34.0f * s, 186.0f * s, 1.3f * s, Vec3{0.75f, 0.80f, 0.90f}, 0.9f, app.menu.subtitle.c_str());

  int hover = menuHitRow(app.menu, in.mouseX, in.mouseY, s);
  for(size_t i = 0; i < app.menu.items.size(); ++i){
    float y = rowsTop() * s + (float)i * kRowH * s;
    bool hi = (int)i == (hover >= 0 ? hover : app.menu.selected);
    if(hi) r.drawRect(kPanelX * s + 16.0f * s, y - 4.0f * s, (kPanelW - 32.0f) * s, kRowH * s - 4.0f * s,
                      Vec3{0.30f, 0.85f, 0.95f}, 0.20f);
    drawItem(r, app.menu.items[i], kPanelX * s + 34.0f * s, y, s, hi, 1.0f);
  }
  snprintf(buf, sizeof(buf), "BEST %d M      RUNS %d", app.cfg.best, app.cfg.runs);
  r.drawText(kPanelX * s + 34.0f * s, (rowsTop() + kRowH * (float)app.menu.items.size() + 12.0f) * s,
             1.4f * s, Vec3{1.0f, 0.86f, 0.34f}, 0.95f, buf);
  r.drawText(24.0f * s, (float)r.height() - 26.0f * s, 1.2f * s, Vec3{0.70f, 0.76f, 0.86f}, 0.7f,
             "MOUSE OR ARROW KEYS    ENTER SELECT    ESC BACK");
  r.endHud();
}

void drawSettingsScreen(App& app, const RawInput& in){
  Renderer& r = app.renderer;
  float s = r.hudScale();
  r.beginHud();
  drawPanel(r, kPanelX * s, 120.0f * s, kPanelW * s, (rowsTop() - 120.0f + kRowH * (float)app.settings.items.size() + 40.0f) * s, 1.0f);
  r.drawText(kPanelX * s + 30.0f * s, 140.0f * s, 3.4f * s, Vec3{0.55f, 0.95f, 1.0f}, 1.0f, "SETTINGS");
  r.drawText(kPanelX * s + 34.0f * s, 184.0f * s, 1.2f * s, Vec3{0.75f, 0.80f, 0.90f}, 0.9f,
             app.settings.subtitle.c_str());
  int hover = menuHitRow(app.settings, in.mouseX, in.mouseY, s);
  for(size_t i = 0; i < app.settings.items.size(); ++i){
    float y = rowsTop() * s + (float)i * kRowH * s;
    bool hi = (int)i == (hover >= 0 ? hover : app.settings.selected);
    if(hi) r.drawRect(kPanelX * s + 16.0f * s, y - 4.0f * s, (kPanelW - 32.0f) * s, kRowH * s - 4.0f * s,
                      Vec3{0.30f, 0.85f, 0.95f}, 0.20f);
    drawItem(r, app.settings.items[i], kPanelX * s + 34.0f * s, y, s, hi, 1.0f);
  }
  r.endHud();
}

void drawHelpScreen(App& app, const RawInput& in){
  (void)in;
  Renderer& r = app.renderer;
  float s = r.hudScale();
  r.beginHud();
  drawPanel(r, kPanelX * s, 110.0f * s, kPanelW * s, 460.0f * s, 1.0f);
  r.drawText(kPanelX * s + 30.0f * s, 128.0f * s, 3.2f * s, Vec3{0.55f, 0.95f, 1.0f}, 1.0f, "HOW TO PLAY");
  const char* lines[] = {
    "Kick off a wall with SPACE or a click.",
    "",
    "Kick again while you are in the air to",
    "backflip: it throws you higher and spins you.",
    "",
    "Climb by alternating walls. Hesitate and you",
    "slide down. Fall far enough and the run ends.",
    "",
    "Red teeth, spinning blades and pink beams",
    "end the run on contact. The beam pulses:",
    "watch the emitters and time your kick.",
    "",
    "Height is the score. The gold line is the",
    "best you have ever climbed.",
  };
  float y = 172.0f * s;
  for(const char* l : lines){
    if(l[0]) r.drawText(kPanelX * s + 34.0f * s, y, 1.5f * s, Vec3{0.86f, 0.90f, 0.96f}, 0.95f, l);
    y += 26.0f * s;
  }
  r.drawText(kPanelX * s + 34.0f * s, y + 10.0f * s, 1.3f * s, Vec3{0.70f, 0.76f, 0.86f}, 0.8f,
             "ESC OR CLICK TO GO BACK");
  r.endHud();
}

void drawOverScreen(App& app, const RawInput& in){
  (void)in;
  Renderer& r = app.renderer;
  float s = r.hudScale();
  float w = (float)r.width();
  char buf[160];
  r.beginHud();
  float pw = 520.0f * s, ph = 300.0f * s;
  float px = w * 0.5f - pw * 0.5f, py = 120.0f * s;
  drawPanel(r, px, py, pw, ph, 1.0f);
  const char* title = app.newBest ? "NEW BEST" : "YOU FELL";
  Vec3 tc = app.newBest ? Vec3{0.55f, 1.0f, 0.70f} : Vec3{1.0f, 0.55f, 0.45f};
  float tw = r.textWidth(title, 3.4f * s);
  r.drawText(w * 0.5f - tw * 0.5f, py + 24.0f * s, 3.4f * s, tc, 1.0f, title);
  snprintf(buf, sizeof(buf), "%d M", (int)std::floor(app.player.maxY));
  float hw = r.textWidth(buf, 4.0f * s);
  r.drawText(w * 0.5f - hw * 0.5f, py + 90.0f * s, 4.0f * s, Vec3{1, 1, 1}, 1.0f, buf);
  snprintf(buf, sizeof(buf), "BEST %d M      FLIPS %d      KICKS %d", app.cfg.best,
           app.player.flipCount, app.player.kicks);
  float bw = r.textWidth(buf, 1.5f * s);
  r.drawText(w * 0.5f - bw * 0.5f, py + 168.0f * s, 1.5f * s, Vec3{1.0f, 0.86f, 0.34f}, 0.95f, buf);
  const char* hint = "SPACE OR CLICK TO CLIMB AGAIN      ESC FOR THE MENU";
  float hw2 = r.textWidth(hint, 1.4f * s);
  r.drawText(w * 0.5f - hw2 * 0.5f, py + 224.0f * s, 1.4f * s, Vec3{0.80f, 0.88f, 1.0f}, 0.9f, hint);
  r.endHud();
}

} // namespace sky
