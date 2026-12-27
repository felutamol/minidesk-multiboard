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
static uint32_t popStart = 0xFFF00000u, lastT = 0, lastActivity = 0, wakeAt = 0;
static bool autoSlept = false;
static bool popActive = false;
static bool stateDirty = true;

static uint32_t blinkStart = 0, blink2 = 0, nextBlink = 2200;
static bool blinkActive = false, blink2Active = false;
static float curOpen = 1.0f, curSquint = 0.0f, curAnnoyed = 0.0f, curHappy = 0.0f;
static float curTilt = 0.0f, curZoom = 1.0f, curBaseOffY = 0.0f, curJitterAmp = 0.0f;
static float breathPhase = 0.0f;

// Gaze halus 8 arah
static float gx = 0.0f, gy = 0.0f, gfx0 = 0.0f, gfy0 = 0.0f, gtx = 0.0f, gty = 0.0f;
static uint32_t gazeStart = 0, gazeNext = 1400;

static constexpr uint32_t POP_MS       = 420;
static constexpr uint32_t BLINK_MS     = 260;
static constexpr uint32_t BLINK_GAP_MS = 140;
static constexpr uint32_t WAKE_MS      = 1350;
static constexpr float    BREATH_MS    = 2800.0f;
static constexpr float    SLEEP_BR_MS  = 4500.0f;
static constexpr float    FOUR_PI      = 12.5663706f;

static inline float dampf(float cur, float tgt, float speed, float dt) {
  return cur + (tgt - cur) * (1.0f - expf(-speed * dt));
}

// Spring lembut (~4.5% overshoot) agar transisi lebih organik daripada outBack 10%
static inline float outBackSoft(float t, float c1 = 1.1f) {
  t = clamp01(t);
  const float u = t - 1.0f;
  return 1.0f + (c1 + 1.0f) * u * u * u + c1 * u * u;
}

// Kurva kedip halus: tutup cosine -> tahan sebentar -> buka lembut (~1.25% overshoot)
static inline float blinkCurve(float t) {
  if (t <= 0.0f || t >= 1.0f) return 1.0f;
  if (t < 0.40f) {
    const float u = t / 0.40f;
    return 0.5f * (1.0f + cosf(u * 3.14159265f));
  }
  if (t < 0.48f) return 0.0f;
  const float u = clamp01((t - 0.48f) / 0.52f);
  const float v = u - 1.0f;
  return 1.0f + 1.6f * v * v * v + 0.6f * v * v;
}

inline void goTo(int n, uint32_t now) {
  if (n < 0 || n > 4) return;
  if (n == target) return;
  autoSlept  = false;
  wakeAt     = 0;
  nextBlink  = now + 1600 + random(1200);
  target     = n;
  popStart   = now;
  popActive  = true;
  stateDirty = true;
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
  return (uint32_t)state |
         ((uint32_t)(curExpr.eyeOpen * 32 + 0.5f) << 3) |
         ((uint32_t)(curExpr.squint * 16 + 0.5f) << 10) |
         ((uint32_t)(int)lroundf(curExpr.headOffY * 4.0f + 32.0f) << 15) |
         ((uint32_t)(state == 4 ? (now / 50) & 0xFF : 0) << 21) |
         ((uint32_t)(sense ? ((now - popStart) / 33 + 1) & 0x3F : 0) << 26);
}
#endif

inline bool isStatic(uint32_t now) {
#if defined(SKIN_SPIDER_MASK)
  (void)now;
  return false;
#else
  if (!stateDirty && now - lastT < TARGET_FRAME_MS) return true;
  update(now);
  return viewKey(now) == lastKey;
#endif
}

static void update(uint32_t now) {
  if (lastT != 0 && now == lastT && !stateDirty) return;
  stateDirty = false;

  const float rawDt = (lastT == 0) ? (TARGET_FRAME_MS / 1000.0f) : clamp01((float)(now - lastT) / 1000.0f);
  const float safeDt = (rawDt > 0.08f) ? 0.08f : rawDt;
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
    nextBlink    = now + 2200 + random(2400) + (dbl ? BLINK_MS * 2 : 0);
  }
#endif

  const float tgtOpen = (target == 1) ? 0.68f :
                        (target == 2) ? 1.24f :
                        (target == 3) ? 0.90f :
                        (target == 4) ? 0.00f : 1.00f;
  const float tgtSq   = (target == 1) ? 1.00f :
                        (target == 3) ? 0.15f : 0.00f;
  const float tgtAnn  = (target == 3) ? 1.00f : 0.00f;

  curOpen    = dampf(curOpen,    tgtOpen, 11.0f, safeDt);
  curSquint  = dampf(curSquint,  tgtSq,   10.5f, safeDt);
  curAnnoyed = dampf(curAnnoyed, tgtAnn,  10.0f, safeDt);
  curHappy   = dampf(curHappy,   tgtAnn,  10.0f, safeDt);

  if (popActive) {
    const float p = clamp01((float)(now - popStart) / (float)POP_MS);
    if (p >= 0.35f) state = target;
    if (p >= 1.0f)  popActive = false;
  } else {
    state = target;
  }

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

  // Gaze: saat tidur kembali halus ke tengah, saat bangun mulai dari tengah
  if (!asleep) {
    if ((int32_t)(now - gazeNext) >= 0) {
      gfx0 = gx; gfy0 = gy; gazeStart = now;
      const bool centered = (fabsf(gtx) < 0.01f && fabsf(gty) < 0.01f);
      if (!centered && random(100) < 40) {
        gtx = 0.0f; gty = 0.0f;
      } else {
        const float a = (float)random(8) * 0.78539816f;
        gtx = cosf(a); gty = sinf(a);
      }
      gazeNext = now + 1200 + random(1500);
    }
    const float gt = easeS(clamp01((float)(now - gazeStart) / 340.0f));
    gx = lerpf(gfx0, gtx, gt);
    gy = lerpf(gfy0, gty, gt);
  } else {
    gtx = 0.0f; gty = 0.0f;
    gx  = dampf(gx, 0.0f, 6.5f, safeDt);
    gy  = dampf(gy, 0.0f, 6.5f, safeDt);
    gfx0 = gx; gfy0 = gy;
    gazeStart = now;
    gazeNext  = now + 800;
  }

  // Napas kontinu (float tanpa roundf agar tidak melompat kasar)
  breathPhase += (safeDt * 1000.0f) / (asleep ? SLEEP_BR_MS : BREATH_MS) * 6.2831853f;
  while (breathPhase >= FOUR_PI) breathPhase -= FOUR_PI;
  const float breathY = sinf(breathPhase) * (asleep ? 1.6f : 2.1f);

  // Damping semua transform pose supaya tidak ada snap saat pindah ekspresi
  const float tgtTilt = asleep ? -0.055f :
                        (target == 3) ? (-0.05f + sinf((float)now * 0.0015f) * 0.015f) :
                        (sinf(breathPhase * 0.5f) * 0.032f + gx * 0.025f);
  const float tgtZoom = (target == 1) ? 1.045f : (target == 2 ? 1.030f : 1.0f);
  const float tgtBaseOffY  = asleep ? 3.0f : (target == 3 ? 2.0f : 0.0f);
  const float tgtJitterAmp = (target == 2) ? 0.85f : 0.0f;

  curTilt      = dampf(curTilt,      tgtTilt,      8.5f,  safeDt);
  curZoom      = dampf(curZoom,      tgtZoom,      9.5f,  safeDt);
  curBaseOffY  = dampf(curBaseOffY,  tgtBaseOffY,  9.0f,  safeDt);
  curJitterAmp = dampf(curJitterAmp, tgtJitterAmp, 11.0f, safeDt);

  skin::Expr& e = curExpr;
  e.eyeOpen  = curOpen * blinkF;
  e.squint   = curSquint;
  e.happy    = curHappy;
  e.headOffY = breathY;

#if defined(SKIN_SPIDER_MASK)
  e.annoyed = curAnnoyed;
#endif
}

#if !defined(SKIN_SPIDER_MASK)
static void drawSmoothZzz(uint32_t now) {
  for (int i = 0; i < 3; i++) {
    const float t = fmodf(now / 3200.0f + i / 3.0f, 1.0f);
    const float r = 2.0f + i * 0.55f + t * 1.1f;
    const float x = 104.0f + t * 10.0f + sinf(t * 6.2831853f + i) * 1.8f;
    const float y = 44.0f - t * 30.0f;
    GA = sinf(3.14159265f * t);
    line(x - r, y - r, x + r, y - r, 0.75f, C::ZZZ);
    line(x + r, y - r, x - r, y + r, 0.75f, C::ZZZ);
    line(x - r, y + r, x + r, y + r, 0.75f, C::ZZZ);
  }
  GA = 1.0f;
}
#endif

inline void frame(uint32_t now) {
  update(now);
  skin::Expr& e = curExpr;
#if defined(SKIN_SPIDER_MASK)
  const float popP      = popActive ? clamp01((float)(now - popStart) / (float)POP_MS) : 1.0f;
  const float popSpring = popActive ? (1.0f - outBackSoft(popP, 1.25f)) : 0.0f;
  const float jitterX   = sinf((float)now * 0.045f) * curJitterAmp;
  const int   baseY     = 80 + (int)lroundf(curBaseOffY);

  canvas.fillScreen(skin::SP_BG);
  skin::drawCharacter(canvas, CX + (int)lroundf(jitterX), baseY, e, false, curZoom,
                      curTilt, gx, gy,
                      1.0f + 0.032f * popSpring, 1.0f - 0.032f * popSpring);
  if (state == 2)      skin::drawSpiderSense(canvas, CX, 80, now, 1.0f, 48.0f);
  else if (state == 3) skin::drawAnnoyedFx(canvas, now);
  else if (state == 4) skin::drawZzz(canvas, now);
#else
  lastKey = viewKey(now);
  canvas.fillScreen(C::BG);
  skin::drawCharacter(canvas, CX, 78, e, true, curZoom);
  if (state == 2 && now - popStart < 900)
    skin::drawSense(canvas, CX, 78, (float)(now - popStart) / 900.0f, C::BG);
  if (state == 4) drawSmoothZzz(now);
#endif
}

}  // namespace mode1