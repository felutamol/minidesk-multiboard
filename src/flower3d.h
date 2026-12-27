#pragma once
// Buket 3D berputar: awan titik + LUT sin Q14, tanpa buffer tambahan
#include <LovyanGFX.hpp>
#include <math.h>

namespace flower {

struct P { int8_t x, y, z; uint8_t c; };  // c: 0-2 kelopak, 3 putik, 4 tangkai
static constexpr int MAXP = 440, STARS = 28;
static P pts[MAXP];
static int np = 0;
static int16_t lut[256];
static bool built = false;

static const uint16_t PAL[4][3] = {
  {0xFB6D, 0xFE60, 0x5C9F},   // merah muda - kuning - biru
  {0x7E5E, 0xB59F, 0xFFFF},   // es
  {0xFD20, 0xF800, 0xFFE0},   // senja
  {0x7F6F, 0xF81F, 0x07FF},   // neon
};

static void add(float x, float y, float z, uint8_t c) {
  if (np < MAXP) pts[np++] = {(int8_t)lroundf(x), (int8_t)lroundf(y), (int8_t)lroundf(z), c};
}

static void build() {
  for (int i = 0; i < 256; i++) lut[i] = (int16_t)lroundf(sinf(i * 6.2831853f / 256) * 16384);
  static const int8_t HEAD[6][3] = {
    {0, -52, 0}, {34, -34, 8}, {12, -30, 34}, {-30, -36, 20}, {-28, -28, -24}, {14, -40, -30}};
  const float bx = 0, by = 52, bz = 0;
  for (int h = 0; h < 6; h++) {
    const float hx = HEAD[h][0], hy = HEAD[h][1], hz = HEAD[h][2];
    float nx = hx, ny = -20, nz = hz;  // hadap keluar, sedikit ke atas
    if (h == 0) nz = 26;
    float l = sqrtf(nx * nx + ny * ny + nz * nz);
    nx /= l; ny /= l; nz /= l;
    float ux = -nz, uy = 0, uz = nx;                 // basis bidang kelopak
    l = sqrtf(ux * ux + uz * uz);
    if (l < 0.01f) { ux = 1; uz = 0; l = 1; }
    ux /= l; uz /= l;
    const float vx = ny * uz - nz * uy, vy = nz * ux - nx * uz, vz = nx * uy - ny * ux;
    auto ring = [&](int n, float r, float petal, uint8_t c) {
      for (int i = 0; i < n; i++) {
        const float a = i * 6.2831853f / n;
        const float rr = r * (1 - petal + petal * fabsf(cosf(a * 2.5f)));
        const float cu = cosf(a) * rr, sv = sinf(a) * rr;
        add(hx + ux * cu + vx * sv, hy + uy * cu + vy * sv, hz + uz * cu + vz * sv, c);
      }
    };
    ring(25, 16, 0.45f, h % 3);
    ring(18, 11, 0.4f, h % 3);
    ring(10, 7, 0.2f, h % 3);
    ring(6, 3, 0, 3);
    for (int k = 2; k <= 14; k++) {
      const float t = k / 16.0f;
      add(bx + (hx - bx) * t, by + (hy - by) * t, bz + (hz - bz) * t, 4);
    }
  }
  built = true;
}

inline void draw(LGFX_Sprite& g, uint32_t ms, uint8_t palette) {
  if (!built) build();
  g.fillScreen((uint16_t)0x0021);
  for (int i = 0; i < STARS; i++) {
    const uint32_t h = (i + 7) * 2654435761u;
    const bool blink = ((ms / 400 + i) % 7) == 0;
    g.drawPixel((h >> 8) % 128, (h >> 20) % 160, blink ? 0xFFFF : 0x6B4D);
  }
  const uint8_t a = (ms / 24) & 255;  // ~6 detik per putaran
  const int32_t s = lut[a], c = lut[(uint8_t)(a + 64)];
  for (int pass = 0; pass < 2; pass++) {  // belakang dulu, lalu depan
    for (int i = 0; i < np; i++) {
      const P& p = pts[i];
      const int zr = (p.x * s + p.z * c) >> 14;
      if ((zr >= 0) != (pass == 1)) continue;
      const int xr = (p.x * c - p.z * s) >> 14;
      const int k = 320 + zr;  // perspektif ringan
      const int px = 64 + xr * k / 270;
      const int py = 86 + p.y * k / 320 + zr / 4;
      uint16_t col = p.c < 3 ? PAL[palette & 3][p.c] : (p.c == 3 ? 0xFFE0 : 0x3DC7);
      if (pass == 0) col = (col & 0xF7DE) >> 1;
      const int sz = p.c == 4 ? 2 : (pass ? 3 : 2);
      g.fillRect(px - 1, py - 1, sz, sz, col);
    }
  }
}

}  // namespace flower
