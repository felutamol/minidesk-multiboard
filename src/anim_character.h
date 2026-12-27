#pragma once
// Mode 1 Board 2: mesin animasi netral terhadap skin. Hanya digambar ulang bila keadaan berubah.
#include <Arduino.h>
#include "gfx.h"
#if __has_include("character_skin.h")
#include "character_skin.h"
#else
#include "skin_default.h"
#endif

namespace mode1 {

static int target = 0;  // 0 normal, 1 fokus, 2 kaget, 3 senang, 4 tidur
static uint32_t popStart = 0, lastT = 0, lastActivity = 0, wakeAt = 0;
static bool autoSlept = false;
static uint32_t burstAt = 0, senseAt = 0, blinkAt = 3000;
static bool burstOn = false, senseOn = false;
static uint32_t lastKey = 0xFFFFFFFFu;
static constexpr int FACE_CY = 78;
static constexpr uint32_t BURST_MS = 700, SENSE_MS = 900, BLINK_MS = 160, POP_MS = 250;

struct Frame { skin::Expr e; float burst, sense; int zzz; uint32_t key; };

inline void goTo(int n, uint32_t now) {
  if (n == target) return;
  target = n;
  popStart = now;
  senseOn = (n == 2);
  if (senseOn) senseAt = now;
}

inline void click(uint32_t now) {
  goTo((target + 1) % 5, now);
  burstOn = true;
  burstAt = now;
}

static Frame compute(uint32_t now) {
  Frame f;
  f.e.eyeOpen = target == 2 ? 1.18f : (target == 4 ? 0.0f : 1.0f);
  f.e.squint  = target == 1 ? 1.0f : 0.0f;
  f.e.happy   = target == 3 ? 1.0f : 0.0f;

  if (target <= 1) {  // kedip
    if ((int32_t)(now - blinkAt) > (int32_t)BLINK_MS) blinkAt = now + 2500 + random(3000);
    const int32_t t = (int32_t)(now - blinkAt);
    if (t >= 0 && t <= (int32_t)BLINK_MS) f.e.eyeOpen *= fabsf(1.0f - 2.0f * t / BLINK_MS);
  }
  const uint32_t period = target == 4 ? 5000 : 3200;  // napas
  float off = roundf(sinf((now % period) * 6.2831853f / period) * 1.5f);
  if (now - popStart < POP_MS) off -= roundf(4 * sinf(3.14159f * (now - popStart) / POP_MS));
  f.e.headOffY = off;

  if (burstOn && now - burstAt >= BURST_MS) burstOn = false;
  if (senseOn && now - senseAt >= SENSE_MS) senseOn = false;
  f.burst = burstOn ? (now - burstAt) / (float)BURST_MS : 1.0f;
  f.sense = senseOn ? (now - senseAt) / (float)SENSE_MS : 1.0f;
  f.zzz = target == 4 ? (int)((now / 600) % 3) + 1 : 0;

  f.key = (uint32_t)target | ((uint32_t)(f.e.eyeOpen * 16) << 3) | ((uint32_t)(int)(off + 8) << 8) |
          ((uint32_t)f.zzz << 13) | ((uint32_t)(f.burst * 20) << 16) | ((uint32_t)(f.sense * 24) << 21);
  return f;
}

inline bool isStatic(uint32_t now) { return compute(now).key == lastKey; }

inline void frame(uint32_t now) {
  const Frame f = compute(now);
  lastKey = f.key;
  canvas.fillScreen(C::BG);
  skin::drawCharacter(canvas, CX, FACE_CY, f.e, true, 1.0f);
  if (f.sense < 1) skin::drawSense(canvas, CX, FACE_CY, f.sense, C::BG);
  if (f.burst < 1) skin::drawBurst(canvas, CX, FACE_CY, f.burst, C::WHITE, C::BG);
  for (int i = 0; i < f.zzz; i++)
    stext("Z", 98 + i * 9, 30 - i * 9, &fonts::DejaVu9, C::ZZZ);
}

}  // namespace mode1
