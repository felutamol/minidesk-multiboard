#pragma once
#include <LovyanGFX.hpp>
#include <cmath>
#include <cstdint>

namespace skin {

// Palet RGB565 disesuaikan dengan referensi topeng
static constexpr uint16_t C_NAVY      = 0x00C6; // rgb(7, 26, 48)    outline & bingkai mata
static constexpr uint16_t C_RED       = 0xC883; // rgb(201, 18, 26)  dasar topeng
static constexpr uint16_t C_RED_HI    = 0xEA67; // rgb(239, 76, 57)  highlight dahi merah-oranye
static constexpr uint16_t C_WEB       = 0x2842; // rgb(42, 8, 16)    pola garis jaring
static constexpr uint16_t C_EYE_WHITE = 0xFFFF; // rgb(250, 252, 255) lensa mata
static constexpr uint16_t C_EYE_HI    = 0xB6FD; // rgb(181, 220, 235) highlight atas mata
static constexpr uint16_t C_BODY_BLUE = 0x11D0; // rgb(18, 56, 128)  bahu/kostum chibi
static constexpr uint16_t C_SENSE     = 0xFFE0; // kuning aksen spider-sense

struct Expr {
  float eyeOpen  = 1.0f; // 0.0 = pejam/tidur, 1.0 = normal, 1.18 = kaget melebar
  float squint   = 0.0f; // 0.0 = normal, 1.0 = menyipit fokus
  float happy    = 0.0f; // 0.0 = normal, 1.0 = melengkung senang dari bawah
  float headOffY = 0.0f; // offset napas / pantulan vertikal (px)
};

// Cache koordinat 12 jari-jari jaring (dihitung 1x saja agar hemat CPU tanpa FPU)
static constexpr int SPOKE_COUNT = 12;
static bool  webCached = false;
static float spokeEndX[SPOKE_COUNT];
static float spokeEndY[SPOKE_COUNT];

static constexpr float BASE_RX = 42.0f;
static constexpr float BASE_RY = 48.0f;
static constexpr float HUB_DY  = 4.0f;

static inline float clampf(float v, float lo, float hi) {
  return (v < lo) ? lo : (v > hi) ? hi : v;
}

static inline uint16_t mix565(uint16_t fg, uint16_t bg, uint8_t alpha) {
  if (alpha == 0)   return bg;
  if (alpha == 255) return fg;
  const int32_t r1 = (fg >> 11) & 0x1F, g1 = (fg >> 5) & 0x3F, b1 = fg & 0x1F;
  const int32_t r0 = (bg >> 11) & 0x1F, g0 = (bg >> 5) & 0x3F, b0 = bg & 0x1F;
  const uint16_t r = (uint16_t)(r0 + (((r1 - r0) * alpha) >> 8));
  const uint16_t g = (uint16_t)(g0 + (((g1 - g0) * alpha) >> 8));
  const uint16_t b = (uint16_t)(b0 + (((b1 - b0) * alpha) >> 8));
  return (uint16_t)((r << 11) | (g << 5) | b);
}

// Oval membulat sedikit menyempit ke arah dagu
static inline float maskHalfW(float dy, float rx, float ry) {
  const float t = dy / ry;
  if (t <= -1.0f || t >= 1.0f) return 0.0f;
  const float base  = sqrtf(fmaxf(0.0f, 1.0f - t * t));
  const float tp    = (t > 0.0f) ? t : 0.0f;
  const float taper = 1.0f - 0.14f * t - 0.09f * tp * tp;
  return rx * base * taper;
}

static void ensureWebCache() {
  if (webCached) return;
  static constexpr float DEG[SPOKE_COUNT] = {
    0, 28, 60, 96, 128, 155, 180, -155, -128, -96, -60, -28
  };
  const float rx = BASE_RX - 0.5f;
  const float ry = BASE_RY - 0.5f;
  for (int i = 0; i < SPOKE_COUNT; i++) {
    const float rad = DEG[i] * 0.0174532925f;
    const float sx = sinf(rad);
    const float sy = -cosf(rad);
    float lo = 0.0f, hi = 62.0f;
    for (int it = 0; it < 14; it++) {
      const float mid = 0.5f * (lo + hi);
      const float px = sx * mid;
      const float py = HUB_DY + sy * mid;
      if (fabsf(py) < ry && fabsf(px) < maskHalfW(py, rx, ry)) lo = mid;
      else hi = mid;
    }
    spokeEndX[i] = sx * lo;
    spokeEndY[i] = HUB_DY + sy * lo;
  }
  webCached = true;
}

static inline void eyeCurveY(float u, const Expr& e, float& yTop, float& yBot) {
  const float squint = clampf(e.squint, 0.0f, 1.0f);
  const float happy  = clampf(e.happy, 0.0f, 1.0f);
  const float open   = clampf(e.eyeOpen, 0.0f, 1.25f);
  const float sinU   = sinf(3.14159265f * u);
  const float yIn    = 7.0f;
  const float yOut   = -10.5f + squint * 3.0f;
  const float ytBase = yIn + (yOut - yIn) * powf(u, 0.85f)
                       - 5.2f * sinU * (1.0f - 0.5f * squint);
  const float ybBase = yIn + (yOut - yIn) * u
                       + 15.0f * sinf(3.14159265f * powf(u, 0.78f));
  const float mid = 0.5f * (ytBase + ybBase);
  const float hh  = 0.5f * (ybBase - ytBase) * open;
  yTop = mid - hh + squint * 3.5f * sinU;
  yBot = mid + hh - happy * 8.0f * sinU;
}

// Kontrak utama: dipakai Mode 1 (scale=1.0, drawBody=true) & Mode 3 Quotes (scale=0.55, drawBody=false)
inline void drawCharacter(lgfx::LGFX_Sprite& dst, int cx, int baseCy,
                          const Expr& e, bool drawBody = true, float scale = 1.0f) {
  ensureWebCache();
  const int cy = baseCy + (int)lroundf(e.headOffY);
  const float rx = BASE_RX * scale;
  const float ry = BASE_RY * scale;
  const float outPad = fmaxf(1.5f, 3.0f * scale);

  // 1. Bahu/badan chibi (opsional)
  if (drawBody) {
    const int dy0 = (int)lroundf(38.0f * scale);
    const int dy1 = (int)lroundf(76.0f * scale);
    const float bodyR = 36.0f * scale;
    const float bodyW = 32.0f * scale;
    for (int dy = dy0; dy <= dy1; dy++) {
      const float t = (dy - (float)dy1) / bodyR;
      if (t < -1.0f || t > 1.0f) continue;
      const float hw = bodyW * sqrtf(fmaxf(0.0f, 1.0f - t * t));
      const int wOut = (int)lroundf((hw + 2.0f * scale) * 2.0f);
      if (wOut > 0) dst.drawFastHLine(cx - wOut / 2, cy + dy, wOut, C_NAVY);
    }
    for (int dy = dy0 + 2; dy <= dy1; dy++) {
      const float t = (dy - (float)dy1) / bodyR;
      if (t < -1.0f || t > 1.0f) continue;
      const float hw = (bodyW - 2.0f * scale) * sqrtf(fmaxf(0.0f, 1.0f - t * t));
      const int wB = (int)lroundf(hw * 2.0f);
      if (wB > 0) dst.drawFastHLine(cx - wB / 2, cy + dy, wB, C_BODY_BLUE);
      const float cwRaw = (15.0f - ((float)dy / scale - 46.0f) * 0.25f) * scale;
      const float cw = fminf(fmaxf(0.0f, cwRaw), hw);
      const int wR = (int)lroundf(cw * 2.0f);
      if (wR > 0) dst.drawFastHLine(cx - wR / 2, cy + dy, wR, C_RED);
    }
  }

  // 2. Outline luar topeng (navy tebal) + isi merah
  const int oMin = -(int)ceilf(ry + outPad);
  const int oMax =  (int)ceilf(ry + outPad);
  for (int dy = oMin; dy <= oMax; dy++) {
    const float hw = maskHalfW((float)dy, rx + outPad, ry + outPad);
    if (hw > 0.2f) {
      const int x0 = cx - (int)lroundf(hw);
      const int w  = (int)lroundf(hw * 2.0f) + 1;
      dst.drawFastHLine(x0, cy + dy, w, C_NAVY);
    }
  }
  const int fMin = -(int)ceilf(ry);
  const int fMax =  (int)ceilf(ry);
  for (int dy = fMin; dy <= fMax; dy++) {
    const float hw = maskHalfW((float)dy, rx, ry);
    if (hw > 0.2f) {
      const int x0 = cx - (int)lroundf(hw);
      const int w  = (int)lroundf(hw * 2.0f) + 1;
      dst.drawFastHLine(x0, cy + dy, w, C_RED);
    }
  }

  // 3. Highlight lengkung tipis merah-oranye di dahi atas kiri & kanan
  for (int side = -1; side <= 1; side += 2) {
    for (int a = 18; a <= 60; a += 3) {
      const float rad = a * 0.0174532925f;
      const int px = cx + (int)lroundf(side * sinf(rad) * 35.0f * scale);
      const int py = cy - (int)lroundf(cosf(rad) * 41.0f * scale);
      dst.drawPixel(px, py, C_RED_HI);
      if (scale >= 0.8f) dst.drawPixel(px, py + 1, C_RED_HI);
    }
  }

  // 4. Jaring topeng (12 jari-jari + 4 cincin cekung memusat di antara mata)
  const float hubX = (float)cx;
  const float hubY = (float)cy + HUB_DY * scale;
  for (int i = 0; i < SPOKE_COUNT; i++) {
    dst.drawLine((int)lroundf(hubX), (int)lroundf(hubY),
                 cx + (int)lroundf(spokeEndX[i] * scale),
                 cy + (int)lroundf(spokeEndY[i] * scale), C_WEB);
  }
  static constexpr float RINGS[4] = { 0.14f, 0.34f, 0.58f, 0.82f };
  for (int r = 0; r < 4; r++) {
    const float f = RINGS[r];
    for (int i = 0; i < SPOKE_COUNT; i++) {
      const int j = (i + 1) % SPOKE_COUNT;
      const float p1x = spokeEndX[i] * f * scale;
      const float p1y = (HUB_DY + (spokeEndY[i] - HUB_DY) * f) * scale;
      const float p2x = spokeEndX[j] * f * scale;
      const float p2y = (HUB_DY + (spokeEndY[j] - HUB_DY) * f) * scale;
      const float mx  = 0.5f * (p1x + p2x) * 0.86f;
      const float my  = HUB_DY * scale + (0.5f * (p1y + p2y) - HUB_DY * scale) * 0.86f;
      float lx = p1x, ly = p1y;
      const int segs = (scale >= 0.75f) ? 4 : 2;
      for (int s = 1; s <= segs; s++) {
        const float t  = (float)s / segs;
        const float it = 1.0f - t;
        const float qx = it * it * p1x + 2.0f * it * t * mx + t * t * p2x;
        const float qy = it * it * p1y + 2.0f * it * t * my + t * t * p2y;
        dst.drawLine(cx + (int)lroundf(lx), cy + (int)lroundf(ly),
                     cx + (int)lroundf(qx), cy + (int)lroundf(qy), C_WEB);
        lx = qx; ly = qy;
      }
    }
  }

  // 5. Kedua mata besar miring (2 pass: bingkai navy tebal dulu -> putih -> highlight biru muda)
  const int ey = cy + (int)lroundf(2.0f * scale);
  const int dx0 = (int)lroundf(6.0f * scale);
  const int dx1 = (int)lroundf(36.0f * scale);
  if (dx1 <= dx0) return;
  const float invSpan = 1.0f / (float)(dx1 - dx0);
  const bool closed = (e.eyeOpen < 0.14f);
  const int borderR = closed ? (int)fmaxf(1.0f, lroundf(2.0f * scale))
                             : (int)fmaxf(1.0f, lroundf(3.0f * scale));

  for (int side = -1; side <= 1; side += 2) {
    // Pass 1: Bingkai navy tebal
    for (int dx = dx0; dx <= dx1; dx++) {
      const float u = (float)(dx - dx0) * invSpan;
      float yt, yb;
      eyeCurveY(u, e, yt, yb);
      const int x = cx + side * dx;
      if (closed) {
        const int ym = ey + (int)lroundf(0.5f * (yt + yb) * scale);
        dst.fillCircle(x, ym, borderR, C_NAVY);
      } else {
        dst.fillCircle(x, ey + (int)lroundf(yt * scale), borderR, C_NAVY);
        dst.fillCircle(x, ey + (int)lroundf(yb * scale), borderR, C_NAVY);
      }
    }
    if (closed) continue;

    // Pass 2: Lensa putih + highlight lengkung biru muda pucat di bagian atas
    for (int dx = dx0; dx <= dx1; dx++) {
      const float u = (float)(dx - dx0) * invSpan;
      float yt, yb;
      eyeCurveY(u, e, yt, yb);
      const int x  = cx + side * dx;
      const int y0 = ey + (int)lroundf(yt * scale);
      const int y1 = ey + (int)lroundf(yb * scale);
      if (y1 > y0) {
        dst.drawFastVLine(x, y0, y1 - y0 + 1, C_EYE_WHITE);
        if (e.eyeOpen >= 0.45f && u >= 0.08f && u <= 0.86f) {
          const int hiH = (int)lroundf((2.5f * sinf(3.14159265f * u) + 0.5f) * scale);
          if (hiH > 0) dst.drawFastVLine(x, y0, (hiH < (y1 - y0)) ? hiH : (y1 - y0), C_EYE_HI);
        }
      }
    }
  }
}

// Efek partikel pancaran jaring (progress 0.0 -> 1.0, selesai diam agar hemat daya)
inline void drawBurst(lgfx::LGFX_Sprite& dst, int cx, int cy, float progress,
                      uint16_t webCol = 0xFFFF, uint16_t bgCol = 0x0841) {
  const float p = clampf(progress, 0.0f, 1.0f);
  if (p >= 1.0f) return;

  const float ease  = 1.0f - (1.0f - p) * (1.0f - p);
  const float maxR  = 78.0f * ease;
  const uint8_t alp = (p < 0.65f) ? 255 : (uint8_t)lroundf(255.0f * (1.0f - (p - 0.65f) / 0.35f));
  const uint16_t col = mix565(webCol, bgCol, alp);

  static constexpr int RAYS = 8;
  float rx[RAYS], ry[RAYS];
  for (int i = 0; i < RAYS; i++) {
    const float ang = i * (6.2831853f / RAYS) + 0.25f;
    rx[i] = cx + cosf(ang) * maxR;
    ry[i] = cy + sinf(ang) * maxR;
    dst.drawLine(cx, cy, (int)lroundf(rx[i]), (int)lroundf(ry[i]), col);
  }
  for (int ring = 1; ring <= 3; ring++) {
    const float f = ring * 0.28f;
    for (int i = 0; i < RAYS; i++) {
      const int j = (i + 1) % RAYS;
      const int x1 = cx + (int)lroundf((rx[i] - cx) * f);
      const int y1 = cy + (int)lroundf((ry[i] - cy) * f);
      const int x2 = cx + (int)lroundf((rx[j] - cx) * f);
      const int y2 = cy + (int)lroundf((ry[j] - cy) * f);
      dst.drawLine(x1, y1, x2, y2, col);
    }
  }
  if (p < 0.22f) {
    dst.fillCircle(cx, cy, (int)lroundf(6.0f * (1.0f - p / 0.22f)), col);
  }
}

// Efek garis zigzag di sekitar kepala saat kaget (progress 0.0 -> 1.0)
inline void drawSense(lgfx::LGFX_Sprite& dst, int cx, int cy, float progress, uint16_t bgCol = 0x0841) {
  const float p = clampf(progress, 0.0f, 1.0f);
  if (p >= 1.0f) return;
  const uint8_t alp = (p < 0.6f) ? 255 : (uint8_t)lroundf(255.0f * (1.0f - (p - 0.6f) / 0.4f));
  const uint16_t col = mix565(C_SENSE, bgCol, alp);
  const int j = ((int)(p * 24.0f) & 1) ? 2 : -2;
  for (int side = -1; side <= 1; side += 2) {
    for (int k = 0; k < 3; k++) {
      const int bx = cx + side * (46 + k * 2);
      const int by = cy - 28 + k * 14 + (k & 1 ? j : -j);
      dst.drawLine(bx, by, bx + side * 8, by - 4, col);
      dst.drawLine(bx + side * 8, by - 4, bx + side * 12, by + 2, col);
    }
  }
}

} // namespace skin