#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include <string.h>
#include "character_skin.h"

namespace mode3_spider {

static constexpr uint32_t QUOTE_OPEN_MS = 2350;
static constexpr uint32_t QUOTE_ACT_MS  = 3800;
static constexpr int      TODO_PER_PAGE = 5;

struct Puff { float dx, dy, r; };

// 15 gumpalan asap (teruji menutup 100% layar 128x160 saat ms = 1340)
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

// ===== Helper Web / Smoke =====
inline void drawWebPackage(lgfx::LGFX_Sprite& spr, float cx, float cy, float r, bool flash) {
  skin::fillCircleAlpha(spr, cx, cy, r + 1.2f, skin::C::NAVY, 255);
  skin::fillCircleAlpha(spr, cx, cy, r,        skin::C::CREAM, 255);
  skin::drawLineT(spr, cx - r * 0.72f, cy - r * 0.65f, cx + r * 0.72f, cy + r * 0.65f, 1.0f, skin::C::SMOKE_DARK);
  skin::drawLineT(spr, cx + r * 0.72f, cy - r * 0.65f, cx - r * 0.72f, cy + r * 0.65f, 1.0f, skin::C::SMOKE_DARK);
  skin::drawLineT(spr, cx - r * 0.92f, cy,             cx + r * 0.92f, cy,             1.0f, skin::C::SMOKE_MID);
  skin::fillCircleAlpha(spr, cx, cy - r - 1.5f, 2.5f, skin::C::NAVY, 255);
  skin::fillCircleAlpha(spr, cx, cy - r - 1.5f, 1.5f, flash ? skin::C::SENSE : skin::C::RED_HI, 255);
  skin::drawLineT(spr, cx - 2, cy - r - 3, cx + 2, cy - r - 3, 1.0f, skin::C::WHITE);
}

inline void drawSmokeBurst(lgfx::LGFX_Sprite& spr, float expand, float drift, float alpha) {
  if (alpha <= 0.01f) return;
  float ex = skin::clampf(expand, 0.0f, 1.35f);
  float scaleR = 0.25f + 0.85f * ex + drift * 0.14f;
  uint8_t aOuter = (uint8_t)(alpha * 0.95f * 255.0f);
  uint8_t aCore  = (uint8_t)(alpha * 0.90f * 255.0f);

  for (int i = 0; i < 15; ++i) {
    const Puff& p = SMOKE_PUFFS[i];
    skin::fillCircleAlpha(spr,
      skin::CX + p.dx * (ex + drift * 0.16f),
      skin::CY + p.dy * (ex + drift * 0.16f),
      p.r * scaleR, skin::C::SMOKE_DARK, aOuter);
  }
  for (int i = 0; i < 15; ++i) {
    const Puff& p = SMOKE_PUFFS[i];
    skin::fillCircleAlpha(spr,
      skin::CX + p.dx * (ex * 0.92f + drift * 0.12f),
      skin::CY + p.dy * (ex * 0.92f + drift * 0.12f),
      p.r * scaleR * 0.82f, skin::C::SMOKE_MID, aOuter);
  }
  for (int i = 0; i < 9; ++i) {
    const Puff& p = SMOKE_PUFFS[i];
    skin::fillCircleAlpha(spr,
      skin::CX + p.dx * (ex * 0.68f),
      skin::CY + p.dy * (ex * 0.68f),
      p.r * scaleR * 0.56f, skin::C::SMOKE_HI, aCore);
  }
}

inline void drawFullScreenWeb(lgfx::LGFX_Sprite& spr, float cx, float cy, float reach, float alpha) {
  if (alpha <= 0.01f || reach <= 0.01f) return;
  static constexpr int   SPOKES = 10;
  static constexpr float RFS[4] = { 0.22f, 0.44f, 0.68f, 0.90f };
  uint8_t aSpoke = (uint8_t)(alpha * 255.0f);
  uint8_t aRing  = (uint8_t)(alpha * 0.92f * 255.0f);
  float maxR = 112.0f * reach;

  for (int i = 0; i < SPOKES; ++i) {
    float a = (i / (float)SPOKES) * skin::PI_F * 2.0f + 0.2f;
    skin::drawLineT(spr, cx, cy, cx + cosf(a) * maxR, cy + sinf(a) * maxR, 1.0f, skin::C::WHITE, aSpoke);
  }
  for (int ri = 0; ri < 4; ++ri) {
    float r = 108.0f * RFS[ri] * reach;
    if (r < 6.0f) continue;
    for (int i = 0; i < SPOKES; ++i) {
      float a0 = (i / (float)SPOKES) * skin::PI_F * 2.0f + 0.2f;
      float a1 = ((i + 1) / (float)SPOKES) * skin::PI_F * 2.0f + 0.2f;
      float x0 = cx + cosf(a0) * r, y0 = cy + sinf(a0) * r;
      float x2 = cx + cosf(a1) * r, y2 = cy + sinf(a1) * r;
      float mx = cx + ((x0 + x2) * 0.5f - cx) * 0.82f;
      float my = cy + ((y0 + y2) * 0.5f - cy) * 0.82f;
      skin::Pt seg[5];
      for (int s = 0; s <= 4; ++s) {
        float t = s / 4.0f, u = 1.0f - t;
        seg[s] = { u * u * x0 + 2 * u * t * mx + t * t * x2,
                   u * u * y0 + 2 * u * t * my + t * t * y2 };
      }
      skin::drawPolylineT(spr, seg, 5, 1.0f, skin::C::EYE_HI, aRing);
    }
  }
}

inline void drawCornerWebOverlay(lgfx::LGFX_Sprite& spr, float ox, float oy,
                                 float baseAng, float spreadAng, float reach, float alpha) {
  if (alpha <= 0.01f || reach <= 0.01f) return;
  static constexpr int   RAYS = 5;
  static constexpr float RFS[3] = { 0.32f, 0.58f, 0.84f };
  uint8_t aRay  = (uint8_t)(alpha * 0.90f * 255.0f);
  uint8_t aRing = (uint8_t)(alpha * 0.85f * 255.0f);
  float maxR = 64.0f * reach;

  for (int i = 0; i < RAYS; ++i) {
    float a = baseAng + (i / (float)(RAYS - 1)) * spreadAng;
    skin::drawLineT(spr, ox, oy, ox + cosf(a) * maxR, oy + sinf(a) * maxR, 1.0f, skin::C::WHITE, aRay);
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
      skin::Pt seg[5];
      for (int s = 0; s <= 4; ++s) {
        float t = s / 4.0f, u = 1.0f - t;
        seg[s] = { u * u * x0 + 2 * u * t * mx + t * t * x2,
                   u * u * y0 + 2 * u * t * my + t * t * y2 };
      }
      skin::drawPolylineT(spr, seg, 5, 1.0f, skin::C::EYE_HI, aRing);
    }
  }
}

// ===== Word-wrap sederhana untuk font LovyanGFX aktif =====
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

// ===== Slot 0: Quotes (Midnight Navy) =====
inline void drawQuoteClosed(lgfx::LGFX_Sprite& spr, uint32_t nowMs, const char* title) {
  spr.fillScreen(skin::C::Q_OUTER);
  float sway = sinf(nowMs / 1050.0f) * 6.5f;
  float hx = skin::CX + sway;
  float hy = 78.0f + fabsf(sway) * 0.12f;

  skin::resetTransform();
  skin::drawLineT(spr, skin::CX, 0, hx, hy - 22.0f, 1.0f, skin::C::CREAM, 200);
  skin::setTransform(hx, hy, 0.0f, 1.0f, 1.0f, 0.56f, sway * 0.02f);
  skin::drawCharacter(spr, { 1.0f, 0.25f, 0.0f });
  skin::resetTransform();

  // Ganti ke &fonts::mont11 / mont12 jika ingin memakai VLW font di text.h
  spr.setFont(&fonts::Font0);
  spr.setTextSize(1);
  spr.setTextDatum(textdatum_t::middle_center);
  spr.setTextColor(skin::C::CREAM);
  spr.drawString((title && *title) ? title : "Daily Quote", 64, 134);
  spr.setTextColor(skin::C::MUTED);
  spr.drawString("klik untuk buka", 64, 148);
}

inline void drawQuoteCardBase(lgfx::LGFX_Sprite& spr, const char* body, const char* from) {
  spr.fillScreen(skin::C::Q_OUTER);
  spr.fillRoundRect(4, 4, 120, 152, 9, skin::C::Q_BORDER);
  spr.fillRoundRect(6, 6, 116, 148, 7, skin::C::Q_CARD);

  // Ikon tanda kutip ganda vektor merah (aman tanpa glyph Unicode di Font0)
  spr.fillRoundRect(14, 18, 8, 9, 2, skin::C::RED_HI);
  spr.fillTriangle(14, 27, 19, 27, 14, 33, skin::C::RED_HI);
  spr.fillRoundRect(25, 18, 8, 9, 2, skin::C::RED_HI);
  spr.fillTriangle(25, 27, 30, 27, 25, 33, skin::C::RED_HI);

  spr.setFont(&fonts::Font0);
  spr.setTextSize(1);
  spr.setTextDatum(textdatum_t::middle_center);
  spr.setTextColor(skin::C::EYE_WHITE);
  drawWrappedCentered(spr, body, 64, 62, 98, 13, 5);

  if (from && *from) {
    char buf[48];
    snprintf(buf, sizeof(buf), "- %s", from);
    spr.setTextColor(skin::C::Q_FROM);
    spr.drawString(buf, 64, 132);
  }
}

inline void drawQuoteOpening(lgfx::LGFX_Sprite& spr, uint32_t ms,
                             const char* title, const char* body, const char* from) {
  if (ms >= 1340) drawQuoteCardBase(spr, body, from);
  else            spr.fillScreen(skin::C::Q_OUTER);

  skin::resetTransform();
  if (ms < 420) {
    float hy = (ms < 110)
      ? skin::lerpf(78.0f, 87.0f, skin::easef(ms / 110.0f))
      : skin::lerpf(87.0f, -42.0f, skin::easeInBack((ms - 110.0f) / 310.0f));
    if (hy > -24.0f) skin::drawLineT(spr, skin::CX, 0, skin::CX, hy - 22.0f, 1.0f, skin::C::CREAM, 204);
    skin::setTransform(skin::CX, hy, 0.0f, 1.0f, 1.0f, 0.56f, 0.0f);
    skin::drawCharacter(spr, { (ms < 110) ? 0.82f : 1.15f, 0.25f, 0.0f });
    skin::resetTransform();

    if (ms < 260) {
      float a = 1.0f - ms / 260.0f;
      uint16_t fadeCol = skin::blend565(skin::C::Q_OUTER, skin::C::CREAM, (uint8_t)(a * 255));
      spr.setFont(&fonts::Font0);
      spr.setTextDatum(textdatum_t::middle_center);
      spr.setTextColor(fadeCol);
      spr.drawString((title && *title) ? title : "Daily Quote", 64, 134);
    }
  } else if (ms < 1040) {
    float dropT = skin::clampf((ms - 420.0f) / 480.0f);
    float by = skin::lerpf(-24.0f, skin::CY, skin::outBack(dropT));
    float jitter = (ms > 880) ? sinf(ms * 0.14f) * 2.2f : 0.0f;
    float bx = skin::CX + jitter;
    skin::drawLineT(spr, skin::CX, 0, bx, by - 10.0f, 1.0f, skin::C::WHITE, 230);
    bool flash = (ms > 820) && (((ms / 55) & 1) == 0);
    float br = 10.0f + ((ms > 880) ? sinf(ms * 0.08f) * 1.1f : 0.0f);
    drawWebPackage(spr, bx, by, br, flash);
  } else if (ms < 1580) {
    float u = (ms - 1040.0f) / 540.0f;
    float expand = skin::outCubic(skin::clampf(u / 0.72f));
    drawSmokeBurst(spr, expand, 0.0f, 1.0f);
    drawFullScreenWeb(spr, skin::CX, skin::CY,
                      skin::outCubic(skin::clampf((u - 0.05f) / 0.75f)),
                      skin::clampf(u * 3.0f));
    if (ms < 1160) {
      float fl = 1.0f - (ms - 1040.0f) / 120.0f;
      skin::fillRectAlpha(spr, 0, 0, skin::W, skin::H, skin::C::WHITE, (uint8_t)(fl * 0.55f * 255));
    }
  } else {
    float fadeT = skin::clampf((ms - 1580.0f) / (float)(QUOTE_OPEN_MS - 1580));
    float alpha = 1.0f - skin::easef(fadeT);
    drawSmokeBurst(spr, 1.0f, fadeT, alpha);
    drawFullScreenWeb(spr, skin::CX, skin::CY, 1.0f + fadeT * 0.08f, alpha * 0.92f);
  }
}

// Efek klik kartu Quote terbuka: Spidey muncul terbalik + 4 jaring sudut
inline void drawQuoteAction(lgfx::LGFX_Sprite& spr, uint32_t elapsedMs) {
  if (elapsedMs >= QUOTE_ACT_MS) return;

  skin::resetTransform();
  if (elapsedMs > 360) {
    float wIn  = skin::outCubic(skin::clampf((elapsedMs - 360.0f) / 480.0f));
    float wOut = (elapsedMs < 2850) ? 1.0f : skin::clampf(1.0f - skin::easef((elapsedMs - 2850.0f) / 700.0f));
    drawCornerWebOverlay(spr,   3,   3,  0.0f,           skin::PI_F * 0.5f, wIn * 0.88f, wOut * 0.82f);
    drawCornerWebOverlay(spr, 125,   3,  skin::PI_F * 0.5f, skin::PI_F * 0.5f, wIn * 0.94f, wOut * 0.86f);
    drawCornerWebOverlay(spr,   3, 157, -skin::PI_F * 0.5f, skin::PI_F * 0.5f, wIn * 0.62f, wOut * 0.65f);
    drawCornerWebOverlay(spr, 125, 157,  skin::PI_F,     skin::PI_F * 0.5f, wIn * 0.66f, wOut * 0.68f);
  }

  float py;
  if (elapsedMs < 620)       py = skin::lerpf(-34.0f, 34.0f, skin::outBack(elapsedMs / 620.0f));
  else if (elapsedMs < 3100) py = 34.0f + sinf(elapsedMs / 290.0f) * 1.6f;
  else                       py = skin::lerpf(34.0f, -36.0f, skin::easeInBack((elapsedMs - 3100.0f) / 700.0f));

  float sway  = sinf(elapsedMs / 420.0f) * 3.8f;
  float blink = (elapsedMs > 1480 && elapsedMs < 1660) ? 0.08f : 1.0f;

  skin::drawLineT(spr, skin::CX, 0, skin::CX + sway, py - 15.0f, 1.0f, skin::C::WHITE, 224);
  skin::setTransform(skin::CX + sway, py, 0.0f, 1.0f, 1.0f, 0.48f, skin::PI_F + sway * 0.015f);
  skin::drawCharacter(spr, { blink, 0.25f, 0.0f });
  skin::resetTransform();
}

// ===== Slot 1: To-Do List =====
inline void drawTodoCard(lgfx::LGFX_Sprite& spr, const TodoItemView* items, int totalCount, int page) {
  spr.fillScreen(skin::C::BG);
  spr.fillRoundRect(4, 4, 120, 152, 8, skin::C::CARD_BD);
  spr.fillRoundRect(6, 6, 116, 148, 6, skin::C::CARD);

  int doneCnt = 0;
  for (int i = 0; i < totalCount; ++i) if (items[i].done) ++doneCnt;
  int totalPages = (totalCount > 0) ? ((totalCount + TODO_PER_PAGE - 1) / TODO_PER_PAGE) : 1;
  if (page >= totalPages) page = 0;

  spr.setFont(&fonts::Font0);
  spr.setTextSize(1);
  spr.setTextDatum(textdatum_t::middle_left);
  spr.setTextColor(skin::C::MINT);
  spr.drawString("TO-DO", 12, 18);

  char hdr[24];
  snprintf(hdr, sizeof(hdr), "%d/%d %d/%d", doneCnt, totalCount, page + 1, totalPages);
  spr.setTextDatum(textdatum_t::middle_right);
  spr.setTextColor(skin::C::MUTED);
  spr.drawString(hdr, 115, 18);
  spr.fillRect(11, 28, 106, 1, skin::C::CARD_BD);

  if (totalCount == 0) {
    spr.setTextDatum(textdatum_t::middle_center);
    spr.setTextColor(skin::C::MUTED);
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
        spr.fillRect(12, y - 4, 8, 8, skin::C::MINT);
        spr.drawLine(13, y,     15, y + 2, skin::C::BLACK);
        spr.drawLine(15, y + 2, 18, y - 2, skin::C::BLACK);
      } else {
        spr.drawRect(12, y - 4, 8, 8, skin::C::MUTED);
      }
      char label[20];
      const char* src = items[i].text ? items[i].text : "";
      size_t len = strlen(src);
      if (len > 14) { memcpy(label, src, 12); strcpy(label + 12, ".."); }
      else          { strcpy(label, src); }

      spr.setTextColor(done ? skin::C::MUTED : skin::C::CREAM);
      spr.drawString(label, 24, y);
      if (done) {
        int sw = (int)strlen(label) * 6;
        if (sw > 90) sw = 90;
        spr.drawFastHLine(24, y, sw, skin::C::MUTED);
      }
    }
  }
  spr.setTextDatum(textdatum_t::middle_center);
  spr.setTextColor(skin::C::MUTED);
  spr.drawString("klik: hal berikutnya", 64, 146);
}

// ===== Slot 2: Kotak QR (modul QR tetap dari encoder qrcode yang sudah kamu pakai) =====
template <typename MatrixFn>
inline void drawQrCardBox(lgfx::LGFX_Sprite& spr, int qrSize, int qrVer,
                          const char* label, bool showLabel, MatrixFn isDark) {
  spr.fillScreen(skin::C::BG);
  int scale = 114 / qrSize;
  if (scale < 2) scale = 2;
  int qrPx = qrSize * scale;
  int pad  = (120 - qrPx) / 2;
  int bx = 4, by = showLabel ? 10 : 20;
  int bw = 120, bh = qrPx + pad * 2;
  spr.fillRect(bx, by, bw, bh, skin::C::WHITE);
  int ox = bx + pad, oy = by + pad;
  for (int r = 0; r < qrSize; ++r) {
    for (int c = 0; c < qrSize; ++c) {
      if (isDark(c, r)) spr.fillRect(ox + c * scale, oy + r * scale, scale, scale, skin::C::BLACK);
    }
  }
  if (showLabel) {
    spr.setFont(&fonts::Font0);
    spr.setTextSize(1);
    spr.setTextDatum(textdatum_t::middle_center);
    spr.setTextColor(skin::C::CREAM);
    spr.drawString((label && *label) ? label : "QR Code", 64, min(144, by + bh + 11));
    char meta[24];
    snprintf(meta, sizeof(meta), "V%d %dx%d", qrVer, qrSize, qrSize);
    spr.setTextColor(skin::C::MUTED);
    spr.drawString(meta, 64, min(154, by + bh + 21));
  }
}

} // namespace mode3_spider