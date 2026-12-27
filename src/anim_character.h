#pragma once
// Mode 1 Board 2: mesin animasi halus (Idle/Blink, Fokus, Spider-Sense, Annoyed, Sleep)
#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "gfx.h"
#if __has_include("character_skin.h")
#include "character_skin.h"
#else
#include "skin_default.h"
#endif

namespace mode1 {

static int target = 0;  // 0 Idle, 1 Fokus, 2 Spider-Sense, 3 Annoyed, 4 Sleep
static int state  = 0;
static uint32_t popStart = 0, lastT = 0, lastActivity = 0, wakeAt = 0;
static bool autoSlept = false;

static uint32_t blinkStart = 0, blink2 = 0, nextBlink = 2200;
static bool blinkActive = false, blink2Active = false;
static float curOpen = 1.0f, curSquint = 0.0f, curAnnoyed = 0.0f;
static float breathPhase = 0.0f;

// Gaze halus 8 arah
static float gx = 0.0f, gy = 0.0f, gfx0 = 0.0f, gfy0 = 0.0f, gtx = 0.0f, gty = 0.0f;
static uint32_t gazeStart = 0, gazeNext = 1400;

static constexpr uint32_t POP_MS       = 380;
static constexpr uint32_t BLINK_MS     = 210;
static constexpr uint32_t BLINK_GAP_MS = 135;
static constexpr uint32_t WAKE_MS      = 1350;
static constexpr float    BREATH_MS    = 2800.0f;
static constexpr float    SLEEP_BR_MS  = 4500.0f;

static inline float dampf(float cur, float tgt, float speed, float dt) {
  return cur + (tgt - cur) * (1.0f - expf(-speed * dt));
}

static inline float blinkCurve(float t) {
  if (t <= 0.0f || t >= 1.0f) return 1.0f;
  if (t < 0.44f) return cosf((t / 0.44f) * 1.5707963f);
  return outBack((t - 0.44f) / 0.56f);
}

inline void goTo(int n, uint32_t now) {
  if (n < 0 || n > 4) return;
  if (n == target) return;
  autoSlept = false;
  wakeAt    = 0;
  nextBlink = now + 1600 + random(1200);
  target    = n;
  popStart  = now;
}

inline void click(uint32_t now) {
  if (target == 4 && autoSlept) {
    goTo(2, now);
    wakeAt = now + WAKE_MS;
  } else {
    goTo((target + 1) % 5, now);
  }
}

static void update(uint32_t now);
static skin::Expr curExpr;
static uint32_t lastKey = 0xFFFFFFFFu;

#if !defined(SKIN_SPIDER_MASK)
static uint32_t viewKey(uint32_t now) {
  const bool sense = state == 2 && now - popStart < 900;
  return (uint32_t)state | ((uint32_t)(curExpr.eyeOpen * 16 + 0.5f) << 3) |
         ((uint32_t)(curExpr.squint * 8 + 0.5f) << 9) | ((uint32_t)((int)curExpr.headOffY + 8) << 13) |
         ((uint32_t)(state == 4 ? (now / 600) % 3 + 1 : 0) << 18) |
         ((uint32_t)(sense ? (now - popStart) / 50 + 1 : 0) << 20);
}
#endif

inline bool isStatic(uint32_t now) {
#if defined(SKIN_SPIDER_MASK)
  (void)now;
  return false;
#else
  if (now - lastT < 40) return true;  // cek maksimal 25x per detik
  update(now);
  return viewKey(now) == lastKey;
#endif
}

static void update(uint32_t now) {
  const float dt = (lastT == 0) ? 0.04f : clamp01((float)(now - lastT) / 1000.0f);
  const float safeDt = (dt > 0.08f) ? 0.08f : dt;
  lastT = now;

  if (wakeAt && (int32_t)(now - wakeAt) >= 0) {
    wakeAt = 0;
    if (target == 2) goTo(0, now);
  }
#if AUTO_SLEEP
  if (target != 4 && !wakeAt && now - lastActivity > SLEEP_IDLE_MS) {
    goTo(4, now);
    autoSlept = true;
  }
#endif

  const bool asleep = (target == 4);
#if AUTO_BLINK
  if (!asleep && (int32_t)(now - nextBlink) >= 0) {
    blinkStart   = now;
    blinkActive  = true;
    const bool dbl = (random(100) < 22);
    blink2Active = dbl;
    blink2       = dbl ? (now + BLINK_MS + BLINK_GAP_MS) : 0;
    nextBlink    = now + 2100 + random(2300) + (dbl ? BLINK_MS * 2 : 0);
  }
#endif

  const float tgtOpen = (target == 1) ? 0.68f :
                        (target == 2) ? 1.24f :
                        (target == 3) ? 0.90f :
                        (target == 4) ? 0.00f : 1.00f;
  const float tgtSq   = (target == 1) ? 1.00f :
                        (target == 3) ? 0.15f : 0.00f;
  const float tgtAnn  = (target == 3) ? 1.00f : 0.00f;

  curOpen    = dampf(curOpen,    tgtOpen, 12.0f, safeDt);
  curSquint  = dampf(curSquint,  tgtSq,   12.0f, safeDt);
  curAnnoyed = dampf(curAnnoyed, tgtAnn,  12.0f, safeDt);

  const float p = clamp01((float)(now - popStart) / (float)POP_MS);
  const float popSpring = 1.0f - outBack(p);
  if (p >= 0.35f) state = target;

  float blinkF = 1.0f;
  if (!asleep) {
    if (blinkActive) {
      const float u = (float)(now - blinkStart) / (float)BLINK_MS;
      if (u >= 1.0f) blinkActive = false;
      else blinkF = fminf(blinkF, blinkCurve(u));
    }
    if (blink2Active && (int32_t)(now - blink2) >= 0) {
      const float u = (float)(now - blink2) / (float)BLINK_MS;
      if (u >= 1.0f) blink2Active = false;
      else blinkF = fminf(blinkF, blinkCurve(u));
    }
  }

  if (!asleep) {
    if ((int32_t)(now - gazeNext) >= 0) {
      gfx0 = gx; gfy0 = gy; gazeStart = now;
      const bool centered = (gtx == 0.0f && gty == 0.0f);
      if (!centered && random(100) < 40) {
        gtx = 0.0f; gty = 0.0f;
      } else {
        const float a = (float)random(8) * 0.78539816f;
        gtx = cosf(a); gty = sinf(a);
      }
      gazeNext = now + 1100 + random(1500);
    }
    const float gt = easeS(clamp01((float)(now - gazeStart) / 280.0f));
    gx = lerpf(gfx0, gtx, gt);
    gy = lerpf(gfy0, gty, gt);
  }

  breathPhase += (safeDt * 1000.0f) / (asleep ? SLEEP_BR_MS : BREATH_MS) * 6.2831853f;
  if (breathPhase > 628.31853f) breathPhase -= 628.31853f;
  const float breathY = roundf(sinf(breathPhase) * (asleep ? 1.8f : 2.1f));

  skin::Expr& e = curExpr;
  e.eyeOpen  = curOpen * blinkF;
  e.squint   = curSquint;
  e.happy    = (target == 3) ? 1.0f : 0.0f;
  e.headOffY = breathY;

#if defined(SKIN_SPIDER_MASK)
  e.annoyed = curAnnoyed;
#endif
}

inline void frame(uint32_t now) {
  update(now);
  skin::Expr& e = curExpr;
#if defined(SKIN_SPIDER_MASK)
  const bool asleep = (target == 4);
  const float popSpring = 1.0f - outBack(clamp01((float)(now - popStart) / (float)POP_MS));
  const float tilt = asleep ? -0.055f :
                     (state == 3) ? (-0.05f + sinf((float)now / 650.0f) * 0.015f) :
                     (sinf(breathPhase * 0.5f) * 0.032f + gx * 0.025f);
  const float jitterX = (state == 2) ? (sinf((float)now * 0.055f) * 0.9f) : 0.0f;
  const float zoom    = (state == 1) ? 1.045f : (state == 2 ? 1.03f : 1.0f);
  const int   baseY   = 80 + (asleep ? 3 : (state == 3 ? 2 : 0));

  canvas.fillScreen(skin::SP_BG);
  skin::drawCharacter(canvas, CX + (int)lroundf(jitterX), baseY, e, false, zoom,
                      tilt, asleep ? 0.0f : gx, asleep ? 0.0f : gy,
                      1.0f + 0.038f * popSpring, 1.0f - 0.038f * popSpring);
  if (state == 2)      skin::drawSpiderSense(canvas, CX, 80, now, 1.0f, 48.0f);
  else if (state == 3) skin::drawAnnoyedFx(canvas, now);
  else if (state == 4) skin::drawZzz(canvas, now);
#else
  lastKey = viewKey(now);
  canvas.fillScreen(C::BG);
  skin::drawCharacter(canvas, CX, 78, e, true, 1.0f);
  if (state == 2 && now - popStart < 900)
    skin::drawSense(canvas, CX, 78, (float)(now - popStart) / 900.0f, C::BG);
  if (state == 4) {
    const int zzz = (int)((now / 600) % 3) + 1;
    for (int i = 0; i < zzz; i++)
      stext("Z", 98 + i * 9, 30 - i * 9, &fonts::DejaVu9, C::ZZZ);
  }
#endif
}

}  // namespace mode1