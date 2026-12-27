#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "character_skin.h"

namespace mode3_spider {

static constexpr uint32_t QUOTE_OPEN_MS = 2350;
static constexpr uint32_t QUOTE_ACT_MS  = 3800;
static constexpr int      TODO_PER_PAGE = 5;

static constexpr int   SCR_W = 128;
static constexpr int   SCR_H = 160;
static constexpr float CX    = 64.0f;
static constexpr float CY    = 80.0f;
static constexpr float PI_F  = 3.14159265f;

struct Puff { float dx, dy, r; };

// 15 gumpalan asap (menutup 100% layar 128x160 saat expand >= 0.988)
static constexpr Puff SMOKE_PUFFS[15] = {
  {  0,   0, 52}, {-38, -22, 42}, { 38, -22, 42}, {-36,  28, 42}, { 36,  28, 42},
  {-48, -62, 48}, { 48, -62, 48}, {  0, -68, 44},
  {-48,  62, 48}, { 48,  62, 48}, {  0,  68, 44},
  {-56,   2, 38}, { 56,   2, 38}, {  0, -24, 42}, {  0,  24, 42}
};

struct TodoItemView {
  const char* text;
  bool done;
};

// ===== Helper matematika & blend lokal (selaras API character_skin.h) =====
static inline float clamp01(float v) {
  return skin::clampf(v, 0.0f, 1.0f);
}

static inline float lerpf(float a, float b, float t) {
  return a + (b - a) * t;
}

static inline float easef(float t) {
  t = clamp01(t);
  return t * t * (3.0f - 2.0f * t);
}

static inline float outCubic(float t) {
  t = clamp01(t);
  float u = 1.0f - t;
  return 1.0f - u * u * u;
}

static inline float easeInBack(float t, float c1 = 1.70158f) {
  t = clamp01(t);
  return (c1 + 1.0f) * t * t * t - c1 * t * t;
}

static inline float outBackSoft(float t, float c1 = 1.1f) {
  t = clamp01(t);
  float u = t - 1.0f;
  return 1.0f + (c1 + 1.0f) * u * u * u + c1 * u * u;
}

static inline uint16_t blendCol(uint16_t bg, uint16_t fg, float alpha) {
  const int a32 = (int)(clamp01(alpha) * 32.0f + 0.5f);
  return skin::mix565(fg, bg, a32);
}

static inline void fillRectA(lgfx::LGFX_Sprite& spr, int x, int y, int w, int h,
                             uint16_t col, float alpha) {
  const int a32 = (int)(clamp01(alpha) * 32.0f + 0.5f);
  if (a32 <= 0 || w <= 0 || h <= 0) return;
  if (a32 >= 32) { spr.fillRect(x, y, w, h, col); return; }
  for (int row = 0; row < h; ++row) {
    skin::spanA(spr, x, y + row, w, col, a32);
  }
}

static inline skin::Expr makeExpr(float eyeOpen, float squint = 0.25f) {
  skin::Expr e;
  e.eyeOpen = eyeOpen;
  e.squint  = squint;
  return e;
}

// ===== Helper Web / Smoke =====
inline void drawWebPackage(lgfx::LGFX_Sprite& spr, float cx, float cy, float r, bool flash) {
  skin::fillCircleA(spr, cx, cy, r + 1.2f, skin::SP_NAVY, 1.0f);
  skin::fillCircleA(spr, cx, cy, r,        skin::SP_CREAM, 1.0f);
  skin::lineA(spr, cx - r * 0.72f, cy - r * 0.65f, cx + r * 0.72f, cy + r * 0.65f, skin::SP_SMOKE_DARK);
  skin::lineA(spr, cx + r * 0.72f, cy - r * 0.65f, cx - r * 0.72f, cy + r * 0.65f, skin::SP_SMOKE_DARK);
  skin::lineA(spr, cx - r * 0.92f, cy,             cx + r * 0.92f, cy,             skin::SP_SMOKE_MID);
  skin::fillCircleA(spr, cx, cy - r - 1.5f, 2.5f, skin::SP_NAVY, 1.0f);
  skin::fillCircleA(spr, cx, cy - r - 1.5f, 1.5f, flash ? skin::SP_SENSE : skin::SP_RED_HI, 1.0f);
  skin::lineA(spr, cx - 2.0f, cy - r - 3.0f, cx + 2.0f, cy - r - 3.0f, skin::SP_WHITE);
}

// Diringankan & fade dikompensasi agar bagian tengah asap tidak menggumpal solid di alpha rendah
inline void drawSmokeBurst(lgfx::LGFX_Sprite& spr, float expand, float drift, float alpha) {
  alpha = clamp01(alpha);
  if (alpha <= 0.01f) return;

  float ex = skin::clampf(expand, 0.0f, 1.35f);
  float scaleR = 0.25f + 0.85f * ex + drift * 0.14f;
  bool opaquePeak = (alpha >= 0.98f);

  float aOuter = opaquePeak ? 1.0f : clamp01(alpha * (0.45f + 0.55f * alpha));
  for (int i = 0; i < 15; ++i) {
    const Puff& p = SMOKE_PUFFS[i];
    skin::fillCircleA(spr,
      CX + p.dx * (ex + drift * 0.16f),
      CY + p.dy * (ex + drift * 0.16f),
      p.r * scaleR, skin::SP_SMOKE_DARK, aOuter);
  }

  float midFactor = clamp01((alpha - 0.18f) / 0.82f);
  if (midFactor > 0.02f) {
    float aMid = midFactor * midFactor * (225.0f / 255.0f);
    for (int i = 0; i < 9; ++i) {
      const Puff& p = SMOKE_PUFFS[i];
      skin::fillCircleA(spr,
        CX + p.dx * (ex * 0.90f + drift * 0.12f),
        CY + p.dy * (ex * 0.90f + drift * 0.12f),
        p.r * scaleR * 0.80f, skin::SP_SMOKE_MID, aMid);
    }
  }

  float coreFactor = clamp01((alpha - 0.32f) / 0.68f);
  if (coreFactor > 0.02f) {
    float aCore = coreFactor * coreFactor * (205.0f / 255.0f);
    for (int i = 0; i < 6; ++i) {
      const Puff& p = SMOKE_PUFFS[i];
      skin::fillCircleA(spr,
        CX + p.dx * (ex * 0.65f),
        CY + p.dy * (ex * 0.65f),
        p.r * scaleR * 0.55f, skin::SP_SMOKE_HI, aCore);
    }
  }
}

inline void drawFullScreenWeb(lgfx::LGFX_Sprite& spr, float cx, float cy, float reach, float alpha) {
  alpha = clamp01(alpha);
  if (alpha <= 0.01f || reach <= 0.01f) return;
  static constexpr int   SPOKES = 10;
  static constexpr float RFS[4] = { 0.22f, 0.44f, 0.68f, 0.90f };
  float aRing = alpha * 0.92f;
  float maxR = 112.0f * reach;

  for (int i = 0; i < SPOKES; ++i) {
    float a = (i / (float)SPOKES) * PI_F * 2.0f + 0.2f;
    skin::lineA(spr, cx, cy, cx + cosf(a) * maxR, cy + sinf(a) * maxR, skin::SP_WHITE, alpha);
  }
  for (int ri = 0; ri < 4; ++ri) {
    float r = 108.0f * RFS[ri] * reach;
    if (r < 6.0f) continue;
    for (int i = 0; i < SPOKES; ++i) {
      float a0 = (i / (float)SPOKES) * PI_F * 2.0f + 0.2f;
      float a1 = ((i + 1) / (float)SPOKES) * PI_F * 2.0f + 0.2f;
      float x0 = cx + cosf(a0) * r, y0 = cy + sinf(a0) * r;
      float x2 = cx + cosf(a1) * r, y2 = cy + sinf(a1) * r;
      float mx = cx + ((x0 + x2) * 0.5f - cx) * 0.82f;
      float my = cy + ((y0 + y2) * 0.5f - cy) * 0.82f;
      float px = x0, py = y0;
      for (int s = 1; s <= 4; ++s) {
        float t = s * 0.25f, u = 1.0f - t;
        float qx = u * u * x0 + 2.0f * u * t * mx + t * t * x2;
        float qy = u * u * y0 + 2.0f * u * t * my + t * t * y2;
        skin::lineA(spr, px, py, qx, qy, skin::SP_EYE_HI, aRing);
        px = qx; py = qy;
      }
    }
  }
}

inline void drawCornerWebOverlay(lgfx::LGFX_Sprite& spr, float ox, float oy,
                                 float baseAng, float spreadAng, float reach, float alpha) {
  alpha = clamp01(alpha);
  if (alpha <= 0.01f || reach <= 0.01f) return;
  static constexpr int   RAYS = 5;
  static constexpr float RFS[3] = { 0.32f, 0.58f, 0.84f };
  float aRay  = alpha * 0.90f;
  float aRing = alpha * 0.85f;
  float maxR = 64.0f * reach;

  for (int i = 0; i < RAYS; ++i) {
    float a = baseAng + (i / (float)(RAYS - 1)) * spreadAng;
    skin::lineA(spr, ox, oy, ox + cosf(a) * maxR, oy + sinf(a) * maxR, skin::SP_WHITE, aRay);
  }
  for (int ri = 0; ri < 3; ++ri) {
    float r = maxR * RFS[ri];
    if (r < 6.0f) continue;
    for (int i = 0; i < RAYS - 1; ++i) {
      float a0 = baseAng + (i / (float)(RAYS - 1)) * spreadAng;
      float a1 = baseAng + ((i + 1) / (float)(RAYS - 1)) * spreadAng;
      float x0 = ox + cosf(a0) * r, y0 = oy + sinf(a0) * r;
      float x2 = ox + cosf(a1) * r, y2 = oy + sinf(a1) * r;
      float mx = ox + ((x0 + x2) * 0.5f - ox) * 0.82f;
      float my = oy + ((y0 + y2) * 0.5f - oy) * 0.82f;
      float px = x0, py = y0;
      for (int s = 1; s <= 4; ++s) {
        float t = s * 0.25f, u = 1.0f - t;
        float qx = u * u * x0 + 2.0f * u * t * mx + t * t * x2;
        float qy = u * u * y0 + 2.0f * u * t * my + t * t * y2;
        skin::lineA(spr, px, py, qx, qy, skin::SP_EYE_HI, aRing);
        px = qx; py = qy;
      }
    }
  }
}

inline void drawWrappedCentered(lgfx::LGFX_Sprite& spr, const char* text,
                                int cx, int startY, int maxW, int lineH, int maxLines) {
  if (!text || !*text) return;
  char line[64] = "";
  char word[32];
  int lineIdx = 0;
  const char* p = text;

  while (*p && lineIdx < maxLines) {
    while (*p == ' ' || *p == '\t') ++p;
    if (*p == '\n') {
      if (line[0]) { spr.drawString(line, cx, startY + lineIdx * lineH); line[0] = '\0'; ++lineIdx; }
      ++p;
      continue;
    }
    int wl = 0;
    while (*p && *p != ' ' && *p != '\t' && *p != '\n' && wl < 30) word[wl++] = *p++;
    word[wl] = '\0';
    if (wl == 0) break;

    char trial[64];
    if (line[0]) snprintf(trial, sizeof(trial), "%s %s", line, word);
    else         snprintf(trial, sizeof(trial), "%s", word);

    if (line[0] && spr.textWidth(trial) > maxW) {
      spr.drawString(line, cx, startY + lineIdx * lineH);
      ++lineIdx;
      snprintf(line, sizeof(line), "%s", word);
    } else {
      snprintf(line, sizeof(line), "%s", trial);
    }
  }
  if (line[0] && lineIdx < maxLines) {
    spr.drawString(line, cx, startY + lineIdx * lineH);
  }
}

inline void drawQuoteClosed(lgfx::LGFX_Sprite& spr, uint32_t nowMs, const char* title) {
  spr.fillScreen(skin::SP_Q_OUTER);
  float sway = sinf(nowMs / 1050.0f) * 6.5f;
  float hx = CX + sway;
  float hy = 78.0f + fabsf(sway) * 0.12f;

  skin::lineA(spr, CX, 0.0f, hx, hy - 22.0f, skin::SP_CREAM, 200.0f / 255.0f);
  skin::drawCharacter(spr, (int)lroundf(hx), (int)lroundf(hy),
                      makeExpr(1.0f, 0.25f), false, 0.56f, sway * 0.02f);

  spr.setFont(&fonts::Font0);
  spr.setTextSize(1);
  spr.setTextDatum(textdatum_t::middle_center);
  spr.setTextColor(skin::SP_CREAM);
  spr.drawString((title && *title) ? title : "Daily Quote", 64, 134);
  spr.setTextColor(skin::SP_MUTED);
  spr.drawString("klik untuk buka", 64, 148);
}

inline void drawQuoteCardBase(lgfx::LGFX_Sprite& spr, const char* body, const char* from) {
  spr.fillScreen(skin::SP_Q_OUTER);
  spr.fillRoundRect(4, 4, 120, 152, 9, skin::SP_Q_BORDER);
  spr.fillRoundRect(6, 6, 116, 148, 7, skin::SP_Q_CARD);

  spr.fillRoundRect(14, 18, 8, 9, 2, skin::SP_RED_HI);
  spr.fillTriangle(14, 27, 19, 27, 14, 33, skin::SP_RED_HI);
  spr.fillRoundRect(25, 18, 8, 9, 2, skin::SP_RED_HI);
  spr.fillTriangle(25, 27, 30, 27, 25, 33, skin::SP_RED_HI);

  spr.setFont(&fonts::Font0);
  spr.setTextSize(1);
  spr.setTextDatum(textdatum_t::middle_center);
  spr.setTextColor(skin::SP_EYE_WHITE);
  drawWrappedCentered(spr, body, 64, 62, 98, 13, 5);

  if (from && *from) {
    char buf[48];
    snprintf(buf, sizeof(buf), "- %s", from);
    spr.setTextColor(skin::SP_Q_FROM);
    spr.drawString(buf, 64, 132);
  }
}

inline void drawQuoteOpening(lgfx::LGFX_Sprite& spr, uint32_t ms,
                             const char* title, const char* body, const char* from) {
  if (ms >= 1360) drawQuoteCardBase(spr, body, from);
  else            spr.fillScreen(skin::SP_Q_OUTER);

  if (ms < 420) {
    float hy = (ms < 110)
      ? lerpf(78.0f, 86.0f, easef(clamp01(ms / 110.0f)))
      : lerpf(86.0f, -42.0f, easeInBack(clamp01((ms - 110.0f) / 310.0f)));
    if (hy > -24.0f) {
      skin::lineA(spr, CX, 0.0f, CX, hy - 22.0f, skin::SP_CREAM, 204.0f / 255.0f);
    }
    skin::drawCharacter(spr, (int)lroundf(CX), (int)lroundf(hy),
                        makeExpr((ms < 110) ? 0.82f : 1.12f, 0.25f), false, 0.56f, 0.0f);

    if (ms < 260) {
      float a = 1.0f - easef(clamp01(ms / 260.0f));
      uint16_t fadeCol = blendCol(skin::SP_Q_OUTER, skin::SP_CREAM, a);
      spr.setFont(&fonts::Font0);
      spr.setTextDatum(textdatum_t::middle_center);
      spr.setTextColor(fadeCol);
      spr.drawString((title && *title) ? title : "Daily Quote", 64, 134);
    }
  } else if (ms < 1040) {
    float dropT = clamp01((ms - 420.0f) / 480.0f);
    float by = lerpf(-24.0f, CY, outBackSoft(dropT, 1.05f));
    float jitAmp = easef(clamp01((ms - 820.0f) / 160.0f));
    float jitter = sinf(ms * 0.048f) * 1.8f * jitAmp;
    float bx = CX + jitter;
    skin::lineA(spr, CX, 0.0f, bx, by - 10.0f, skin::SP_WHITE, 230.0f / 255.0f);
    bool flash = (ms > 820) && (((ms / 60) & 1) == 0);
    float br = 10.0f + sinf(ms * 0.042f) * 0.9f * jitAmp;
    drawWebPackage(spr, bx, by, br, flash);
  } else if (ms < 1580) {
    float u = clamp01((ms - 1040.0f) / 540.0f);
    float expand = outCubic(clamp01(u / 0.62f));
    drawSmokeBurst(spr, expand, 0.0f, 1.0f);
    drawFullScreenWeb(spr, CX, CY,
                      outCubic(clamp01((u - 0.04f) / 0.72f)),
                      easef(clamp01(u * 2.8f)) * 0.94f);
    if (ms < 1180) {
      float fl = 1.0f - clamp01((ms - 1040.0f) / 140.0f);
      fillRectA(spr, 0, 0, SCR_W, SCR_H, skin::SP_WHITE, fl * fl * 0.45f);
    }
  } else {
    float fadeT = clamp01((ms - 1580.0f) / (float)(QUOTE_OPEN_MS - 1580));
    float alpha = 1.0f - easef(fadeT);
    drawSmokeBurst(spr, 1.0f, easef(fadeT), alpha);
    drawFullScreenWeb(spr, CX, CY, 1.0f + easef(fadeT) * 0.08f, alpha * 0.94f);
  }
}

inline void drawQuoteAction(lgfx::LGFX_Sprite& spr, uint32_t elapsedMs) {
  if (elapsedMs >= QUOTE_ACT_MS) return;

  if (elapsedMs > 360) {
    float wIn  = outCubic(clamp01((elapsedMs - 360.0f) / 480.0f));
    float wInA = easef(clamp01((elapsedMs - 360.0f) / 260.0f));
    float wOut = (elapsedMs < 2850)
      ? 1.0f
      : (1.0f - easef(clamp01((elapsedMs - 2850.0f) / 700.0f)));
    float wA = wInA * wOut;
    drawCornerWebOverlay(spr,   3,   3,  0.0f,        PI_F * 0.5f, wIn * 0.88f, wA * 0.82f);
    drawCornerWebOverlay(spr, 125,   3,  PI_F * 0.5f, PI_F * 0.5f, wIn * 0.94f, wA * 0.86f);
    drawCornerWebOverlay(spr,   3, 157, -PI_F * 0.5f, PI_F * 0.5f, wIn * 0.62f, wA * 0.65f);
    drawCornerWebOverlay(spr, 125, 157,  PI_F,        PI_F * 0.5f, wIn * 0.66f, wA * 0.68f);
  }

  static constexpr uint32_t DROP_MS = 680;
  static constexpr uint32_t EXIT_AT = 3100;
  auto bobAt = [](uint32_t t) -> float {
    float env = easef(clamp01((t - DROP_MS) / 260.0f));
    return sinf((t - DROP_MS) / 290.0f) * 1.6f * env;
  };

  float py;
  if (elapsedMs < DROP_MS)      py = lerpf(-34.0f, 34.0f, outBackSoft(elapsedMs / (float)DROP_MS, 1.1f));
  else if (elapsedMs < EXIT_AT) py = 34.0f + bobAt(elapsedMs);
  else {
    float startY = 34.0f + bobAt(EXIT_AT);
    py = lerpf(startY, -36.0f, easeInBack(clamp01((elapsedMs - EXIT_AT) / (float)(QUOTE_ACT_MS - EXIT_AT))));
  }

  float sway = sinf(elapsedMs / 420.0f) * 3.8f * easef(clamp01(elapsedMs / 260.0f));
  float blink = 1.0f;
  if (elapsedMs >= 1440 && elapsedMs <= 1700) {
    float bt = (elapsedMs - 1440.0f) / 260.0f;
    blink = 0.08f + 0.92f * (0.5f * (1.0f + cosf(bt * 6.2831853f)));
  }

  skin::lineA(spr, CX, 0.0f, CX + sway, py - 15.0f, skin::SP_WHITE, 224.0f / 255.0f);
  skin::drawCharacter(spr, (int)lroundf(CX + sway), (int)lroundf(py),
                      makeExpr(blink, 0.25f), false, 0.48f, PI_F + sway * 0.015f);
}

inline void drawTodoCard(lgfx::LGFX_Sprite& spr, const TodoItemView* items, int totalCount, int page) {
  spr.fillScreen(skin::SP_BG);
  spr.fillRoundRect(4, 4, 120, 152, 8, skin::SP_CARD_BD);
  spr.fillRoundRect(6, 6, 116, 148, 6, skin::SP_CARD);

  int doneCnt = 0;
  for (int i = 0; i < totalCount; ++i) if (items[i].done) ++doneCnt;
  int totalPages = (totalCount > 0) ? ((totalCount + TODO_PER_PAGE - 1) / TODO_PER_PAGE) : 1;
  if (page >= totalPages) page = 0;

  spr.setFont(&fonts::Font0);
  spr.setTextSize(1);
  spr.setTextDatum(textdatum_t::middle_left);
  spr.setTextColor(skin::SP_MINT);
  spr.drawString("TO-DO", 12, 18);

  char hdr[24];
  snprintf(hdr, sizeof(hdr), "%d/%d %d/%d", doneCnt, totalCount, page + 1, totalPages);
  spr.setTextDatum(textdatum_t::middle_right);
  spr.setTextColor(skin::SP_MUTED);
  spr.drawString(hdr, 115, 18);
  spr.fillRect(11, 28, 106, 1, skin::SP_CARD_BD);

  if (totalCount == 0) {
    spr.setTextDatum(textdatum_t::middle_center);
    spr.setTextColor(skin::SP_MUTED);
    spr.drawString("Tidak ada tugas.", 64, 82);
  } else {
    int start = page * TODO_PER_PAGE;
    int end   = start + TODO_PER_PAGE;
    if (end > totalCount) end = totalCount;
    spr.setTextDatum(textdatum_t::middle_left);
    for (int i = start; i < end; ++i) {
      int y = 44 + (i - start) * 21;
      bool done = items[i].done;
      if (done) {
        spr.fillRect(12, y - 4, 8, 8, skin::SP_MINT);
        spr.drawLine(13, y,     15, y + 2, skin::SP_BLACK);
        spr.drawLine(15, y + 2, 18, y - 2, skin::SP_BLACK);
      } else {
        spr.drawRect(12, y - 4, 8, 8, skin::SP_MUTED);
      }
      char label[20];
      const char* src = items[i].text ? items[i].text : "";
      size_t len = strlen(src);
      if (len > 14) { memcpy(label, src, 12); strcpy(label + 12, ".."); }
      else          { strcpy(label, src); }

      spr.setTextColor(done ? skin::SP_MUTED : skin::SP_CREAM);
      spr.drawString(label, 24, y);
      if (done) {
        int sw = (int)strlen(label) * 6;
        if (sw > 90) sw = 90;
        spr.drawFastHLine(24, y, sw, skin::SP_MUTED);
      }
    }
  }
  spr.setTextDatum(textdatum_t::middle_center);
  spr.setTextColor(skin::SP_MUTED);
  spr.drawString("klik: hal berikutnya", 64, 146);
}

template <typename MatrixFn>
inline void drawQrCardBox(lgfx::LGFX_Sprite& spr, int qrSize, int qrVer,
                          const char* label, bool showLabel, MatrixFn isDark) {
  spr.fillScreen(skin::SP_BG);
  int scale = 114 / qrSize;
  if (scale < 2) scale = 2;
  int qrPx = qrSize * scale;
  int pad  = (120 - qrPx) / 2;
  int bx = 4, by = showLabel ? 10 : 20;
  int bw = 120, bh = qrPx + pad * 2;
  spr.fillRect(bx, by, bw, bh, skin::SP_WHITE);
  int ox = bx + pad, oy = by + pad;
  for (int r = 0; r < qrSize; ++r) {
    for (int c = 0; c < qrSize; ++c) {
      if (isDark(c, r)) spr.fillRect(ox + c * scale, oy + r * scale, scale, scale, skin::SP_BLACK);
    }
  }
  if (showLabel) {
    spr.setFont(&fonts::Font0);
    spr.setTextSize(1);
    spr.setTextDatum(textdatum_t::middle_center);
    spr.setTextColor(skin::SP_CREAM);
    spr.drawString((label && *label) ? label : "QR Code", 64, min(144, by + bh + 11));
    char meta[24];
    snprintf(meta, sizeof(meta), "V%d %dx%d", qrVer, qrSize, qrSize);
    spr.setTextColor(skin::SP_MUTED);
    spr.drawString(meta, 64, min(154, by + bh + 21));
  }
}

} // namespace mode3_spider