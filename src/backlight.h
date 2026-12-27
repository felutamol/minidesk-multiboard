#pragma once
// Kecerahan backlight: nilai user (NVS), redup otomatis, mode baterai lemah, fade halus
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"

namespace bl {

static uint8_t  userLevel = BL_BRIGHTNESS;
static uint8_t  current = 0;
static bool     lowBat = false;
static uint32_t previewUntil = 0, stepAt = 0, batAt = 0;

inline uint8_t clampLevel(int v) { return (uint8_t)constrain(v, BL_MIN_USER, 255); }

inline void load() {
  Preferences p;
  if (p.begin("minidesk", false)) {
    userLevel = clampLevel(p.getUChar("bl", BL_BRIGHTNESS));
    p.end();
  }
}

inline void setUser(int v) {
  const uint8_t n = clampLevel(v);
  previewUntil = millis() + BL_PREVIEW_MS;  // tampilkan hasil slider walau sedang BLE ON
  if (n == userLevel) return;               // hemat tulis flash
  userLevel = n;
  Preferences p;
  if (p.begin("minidesk", false)) {
    p.putUChar("bl", userLevel);
    p.end();
  }
}

// pct < 0 = daya USB / tanpa baterai. Histeresis agar tidak kedip di sekitar batas
inline void setBattery(int pct) {
  if (pct < 0 || pct >= BAT_OK_PCT) lowBat = false;
  else if (pct < BAT_LOW_PCT)       lowBat = true;
}

inline bool batteryDue(uint32_t now) {
  if (now - batAt < BAT_CHECK_MS) return false;
  batAt = now;
  return true;
}

inline uint8_t target(bool dim, uint32_t now) {
  const bool preview = (int32_t)(previewUntil - now) > 0;
  uint8_t level = userLevel;
  if (lowBat && level > BL_LOWBAT)          level = BL_LOWBAT;
  if (dim && !preview && level > BL_DIM)    level = BL_DIM;
  return level;
}

template <class Gfx>
inline void update(Gfx& tft, bool dim, uint32_t now) {
  if (now - stepAt < 10) return;
  stepAt = now;
  const int t = target(dim, now);
  if (t == current) return;
  const int d = constrain(t - (int)current, -BL_FADE_STEP, BL_FADE_STEP);
  current = (uint8_t)(current + d);
  tft.setBrightness(current);
}

} // namespace bl
