#pragma once
// Skin orisinal "Neko Ronin". Ganti dengan character_skin.h milikmu (kontrak yang sama).
#include <LovyanGFX.hpp>
#include <math.h>

namespace skin {

struct Expr {
  float eyeOpen  = 1.0f;
  float squint   = 0.0f;
  float happy    = 0.0f;
  float headOffY = 0.0f;
};

inline void drawCharacter(lgfx::LGFX_Sprite& d, int cx, int baseCy,
                          const Expr& e, bool drawBody = true, float scale = 1.0f) {
  const int cy = baseCy + (int)lroundf(e.headOffY);
  auto S = [&](float v) { return (int)lroundf(v * scale); };
  const uint16_t LINE = 0x1005, HOOD = 0x49B1, HOOD_HI = 0x6A55, INNER = 0x2109,
                 VISOR = 0xFE60, MOON = 0xFFDC, SCARF = 0x1C92;
  if (drawBody) {
    d.fillRoundRect(cx - S(34), cy + S(40), S(68), S(40), S(18), LINE);
    d.fillRoundRect(cx - S(31), cy + S(42), S(62), S(40), S(16), HOOD);
    d.fillTriangle(cx - S(20), cy + S(42), cx + S(20), cy + S(42), cx, cy + S(64), SCARF);
  }
  for (int s = -1; s <= 1; s += 2) {  // telinga
    d.fillTriangle(cx + s * S(16), cy - S(36), cx + s * S(44), cy - S(52), cx + s * S(40), cy - S(14), LINE);
    d.fillTriangle(cx + s * S(21), cy - S(35), cx + s * S(41), cy - S(47), cx + s * S(37), cy - S(18), HOOD);
    d.fillTriangle(cx + s * S(27), cy - S(34), cx + s * S(37), cy - S(41), cx + s * S(35), cy - S(23), 0xF513);
  }
  d.fillEllipse(cx, cy, S(44), S(42), LINE);
  d.fillEllipse(cx, cy, S(41), S(39), HOOD);
  d.fillEllipse(cx - S(14), cy - S(28), S(13), S(4), HOOD_HI);
  d.fillCircle(cx, cy - S(23), S(7), MOON);                // lambang bulan sabit
  d.fillCircle(cx + S(3), cy - S(25), S(6), HOOD);
  d.fillRoundRect(cx - S(36), cy - S(12), S(72), S(32), S(14), LINE);
  d.fillRoundRect(cx - S(33), cy - S(9), S(66), S(26), S(12), INNER);

  const float open = e.eyeOpen < 0 ? 0 : (e.eyeOpen > 1.25f ? 1.25f : e.eyeOpen);
  int h = S(14 * open * (1.0f - 0.55f * e.squint));
  if (h < 2) h = 2;
  d.fillRoundRect(cx - S(28), cy + S(4) - h / 2, S(56), h, h / 2, VISOR);
  if (e.happy > 0.5f) d.fillEllipse(cx, cy + S(4) + h / 2 + S(3), S(30), S(8), INNER);
  else if (h > S(6)) d.drawFastHLine(cx - S(20), cy + S(4) - h / 2 + 2, S(14), 0xFFFF);
}

// Asap "pof" + shuriken
inline void drawBurst(lgfx::LGFX_Sprite& d, int cx, int cy, float progress,
                      uint16_t col = 0xFFFF, uint16_t bgCol = 0x0841) {
  (void)bgCol;
  if (progress < 0 || progress >= 1) return;
  const float e = 1 - (1 - progress) * (1 - progress);
  for (int i = 0; i < 6; i++) {
    const float a = i * 1.0472f + 0.4f;
    const int r = (int)(7 * (1 - progress));
    if (r > 0) d.fillCircle(cx + (int)(cosf(a) * 48 * e), cy + (int)(sinf(a) * 48 * e), r, 0xC618);
  }
  for (int i = 0; i < 4; i++) {
    const float a = i * 1.5708f + 0.8f, spin = progress * 14;
    const int x = cx + (int)(cosf(a) * 80 * e), y = cy + (int)(sinf(a) * 80 * e);
    for (int k = 0; k < 4; k++) {
      const float t = spin + k * 1.5708f;
      d.fillTriangle(x + (int)(cosf(t) * 6), y + (int)(sinf(t) * 6),
                     x + (int)(cosf(t + 1.57f) * 2), y + (int)(sinf(t + 1.57f) * 2), x, y, col);
    }
  }
}

// Gelombang radar saat kaget
inline void drawSense(lgfx::LGFX_Sprite& d, int cx, int cy, float progress, uint16_t bgCol = 0x0841) {
  (void)bgCol;
  if (progress < 0 || progress >= 1) return;
  const int wave = (int)(progress * 30) % 10;
  for (int s = -1; s <= 1; s += 2)
    for (int k = 0; k < 2; k++) {
      const int r = 47 + k * 7 + wave / 2;
      for (int deg = -30; deg <= 30; deg += 5) {
        const float a = deg * 0.0174533f;
        d.fillRect(cx + s * (int)(cosf(a) * r), cy - 8 + (int)(sinf(a) * r), 2, 2, 0x07FF);
      }
    }
}

}  // namespace skin
