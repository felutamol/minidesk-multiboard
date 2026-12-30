#pragma once
// Mode 3 (Board 2, opsional di Board 1): Quotes (web-bomb + Spidey terbalik), To-Do berhalaman, dan QR / Spotify Code (eksklusif).
// Format data kartu {t, b, f} tetap 100% kompatibel dengan ble.h & tools/ble_dashboard.html.
// Slot 2:
//   - QR Biasa    : b = teks/URL (maks 134 B), f = ""
//   - Spotify Code: b = "sp1:" + 23 digit '0'..'7' (1 display bersih tanpa teks & mode scan;
//                   single-click memicu animasi strum & soundwave burst)
#include <Arduino.h>
#include <cstdint>
#include <cstdio>
#include <math.h>
#include <string>
#include <vector>
#include "gfx.h"
#include "text.h"
#include "skin.h"

namespace cardsB {

struct Card { std::string title, body, from; };
static const Card DEFAULT_CARDS[3] = {
  {"Daily Quote", "With great power comes great responsibility.|Uncle Ben\nPelan-pelan juga maju.\nIstirahat itu bagian dari kerja.", ""},
  {"To-Do", "1|Cek wiring GPIO3 MOSFET\n1|Flash firmware mini_full_bb\n0|Test deep sleep adaptif\n0|Rapiin dashboard HTML\n0|Test bunga 3D 2 board\n0|Cetak casing V4.1\n0|Beli pull-up 100k\n0|Latihan Kanji N3", ""},
  {"github/felutamol", "https://github.com/felutamol", ""},
};
static Card cards[3] = {DEFAULT_CARDS[0], DEFAULT_CARDS[1], DEFAULT_CARDS[2]};
static int slot = 0, quoteIdx = 0, page = 0, pages = 1;
static int cachedQuoteKey = -1;
static uint32_t openAt = 0, actAt = 0, lastKey = 0xFFFFFFFFu;
static uint32_t spBurstAt = 0;
static bool actOn = false, qrLabel = true, spBurstOn = false;
static uint8_t spStrumCount = 0;
enum Phase { CLOSED, OPENING, OPEN };
static Phase phase = CLOSED;

#if defined(SKIN_SPIDER_MASK)
static constexpr uint32_t QUOTE_OPEN_MS = 2350;
static constexpr uint32_t QUOTE_ACT_MS  = 3800;
#else
static constexpr uint32_t QUOTE_OPEN_MS = 900;
static constexpr uint32_t QUOTE_ACT_MS  = 1200;
#endif
static constexpr int      PER_PAGE      = 5;
static constexpr uint32_t SP_BURST_MS   = 1600u;
static constexpr int      SP_PILL_Y     = 106;
static constexpr uint16_t SP_PURE_BLK   = 0x0000;
static constexpr uint16_t SP_PURE_WHT   = 0xFFFF;

#if defined(SKIN_SPIDER_MASK)
static constexpr uint16_t K_BG      = skin::SP_BG;
static constexpr uint16_t K_Q_OUTER = skin::SP_Q_OUTER;
static constexpr uint16_t K_Q_CARD  = skin::SP_Q_CARD;
static constexpr uint16_t K_Q_BD    = skin::SP_Q_BORDER;
static constexpr uint16_t K_Q_FROM  = skin::SP_Q_FROM;
static constexpr uint16_t K_Q_MARK  = skin::SP_RED_HI;
static constexpr uint16_t K_CARD    = skin::SP_CARD;
static constexpr uint16_t K_CARD_BD = skin::SP_CARD_BD;
static constexpr uint16_t K_MINT    = skin::SP_MINT;
static constexpr uint16_t K_CREAM   = skin::SP_CREAM;
static constexpr uint16_t K_MUTED   = skin::SP_MUTED;
static constexpr uint16_t K_WHITE   = skin::SP_WHITE;
static constexpr uint16_t K_BLACK   = skin::SP_BLACK;
#else
static constexpr uint16_t K_BG      = C::BG;
static constexpr uint16_t K_Q_OUTER = C::Q_BG;
static constexpr uint16_t K_Q_CARD  = C::Q_BG;
static constexpr uint16_t K_Q_BD    = C::Q_FRAME;
static constexpr uint16_t K_Q_FROM  = C::SAGE;
static constexpr uint16_t K_Q_MARK  = C::SAGE;
static constexpr uint16_t K_CARD    = C::BG;
static constexpr uint16_t K_CARD_BD = C::Q_FRAME;
static constexpr uint16_t K_MINT    = C::SAGE;
static constexpr uint16_t K_CREAM   = C::CREAM;
static constexpr uint16_t K_MUTED   = C::ZZZ;
static constexpr uint16_t K_WHITE   = C::WHITE;
static constexpr uint16_t K_BLACK   = C::BG;
#endif

// Bitmap alpha 4-bit (2 piksel/byte) logo Spotify 22x22 dari path asli spotifycodes.com
static constexpr uint8_t SP_LOGO_22[242] = {
  0x00, 0x00, 0x00, 0x16, 0xBD, 0xFF, 0xEA, 0x61, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x18, 0xEF, 0xFF, 0xFF, 0xFF, 0xFE, 0x81, 0x00, 0x00,
  0x00, 0x02, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFD, 0x20, 0x00,
  0x00, 0x2E, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE2, 0x00,
  0x01, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFD, 0x10,
  0x08, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x80,
  0x1E, 0xFE, 0x75, 0x32, 0x12, 0x34, 0x7A, 0xEF, 0xFF, 0xFF, 0xE1,
  0x6F, 0xF7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x9E, 0xFF, 0xF7,
  0xBF, 0xFD, 0x68, 0xAB, 0xBB, 0xA8, 0x62, 0x00, 0x01, 0x7F, 0xFB,
  0xEF, 0xFF, 0xFF, 0xFE, 0xDE, 0xFF, 0xFF, 0xD8, 0x20, 0x0B, 0xFE,
  0xFF, 0xFF, 0x73, 0x00, 0x00, 0x02, 0x59, 0xEF, 0xFA, 0x8F, 0xFF,
  0xFF, 0xFF, 0x31, 0x35, 0x55, 0x42, 0x00, 0x04, 0xBF, 0xFF, 0xFF,
  0xEF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xD9, 0x40, 0x07, 0xFF, 0xFE,
  0xBF, 0xFF, 0xFA, 0x75, 0x55, 0x69, 0xCF, 0xFD, 0x6A, 0xFF, 0xFB,
  0x7F, 0xFF, 0xB0, 0x24, 0x55, 0x31, 0x02, 0x8E, 0xFF, 0xFF, 0xF6,
  0x1E, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xC6, 0x11, 0xDF, 0xFF, 0xE1,
  0x08, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE9, 0xFF, 0xFF, 0x80,
  0x01, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFD, 0x10,
  0x00, 0x2E, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE2, 0x00,
  0x00, 0x02, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFD, 0x20, 0x00,
  0x00, 0x00, 0x18, 0xEF, 0xFF, 0xFF, 0xFF, 0xFE, 0x81, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x16, 0xAE, 0xFF, 0xDB, 0x61, 0x00, 0x00, 0x00,
};

static inline float outBackSoft(float t, float c1 = 1.15f) {
  t = clamp01(t);
  const float u = t - 1.0f;
  return 1.0f + (c1 + 1.0f) * u * u * u + c1 * u * u;
}

static inline void invalidateCache() {
  cachedQuoteKey = -1;
  lastKey = 0xFFFFFFFFu;
}

static bool parseSpotifyBars(const std::string& raw, uint8_t outBars[23]) {
  size_t end = raw.find_first_of("\r\n");
  const size_t len = (end == std::string::npos) ? raw.size() : end;
  if (len != 27 || raw.compare(0, 4, "sp1:") != 0) return false;
  for (int i = 0; i < 23; i++) {
    const char ch = raw[4 + i];
    if (ch < '0' || ch > '7') return false;
    outBars[i] = (uint8_t)(ch - '0');
  }
  return true;
}

static std::vector<std::string> splitLines(const std::string& s) {
  std::vector<std::string> out;
  size_t a = 0;
  while (a <= s.size()) {
    size_t b = s.find('\n', a);
    if (b == std::string::npos) b = s.size();
    if (b > a) out.push_back(s.substr(a, b - a));
    a = b + 1;
  }
  return out;
}

static int countLines(const std::string& s) {
  int cnt = 0;
  size_t a = 0;
  while (a <= s.size()) {
    size_t b = s.find('\n', a);
    if (b == std::string::npos) b = s.size();
    if (b > a) cnt++;
    a = b + 1;
  }
  return cnt;
}

static void text(const std::string& s, int x, int y, const lgfx::IFont* f, uint16_t col, bool center) {
  if (s.empty()) return;
  if (center) x -= txt::width(gBuf, s, f) / 2;
  txt::run(gBuf, s, x, y, f, col, true);  // y = baseline
}

inline void closeAll() {
  page = 0; actOn = false; phase = CLOSED; qrLabel = true; spBurstOn = false;
  invalidateCache();
}
inline void nextCard() { slot = (slot + 1) % 3; closeAll(); }
inline void releasePeek() { actOn = false; lastKey = 0xFFFFFFFFu; }

inline bool getCard(int i, std::string& t, std::string& b, std::string& f) {
  if (i < 0 || i >= 3) return false;
  t = cards[i].title; b = cards[i].body; f = cards[i].from;
  return true;
}

inline void setCard(int i, const std::string& title, const std::string& body, const std::string& from) {
  if (i < 0 || i >= 3) return;
  cards[i] = {title, body, from};
  if (i == 0) { quoteIdx = 0; phase = CLOSED; actOn = false; }
  if (i == 2) { qrLabel = true; spBurstOn = false; }
  page = 0;
  invalidateCache();
}

inline void resetCards() {
  for (int i = 0; i < 3; i++) cards[i] = DEFAULT_CARDS[i];
  quoteIdx = 0;
  closeAll();
}

inline void click(uint32_t now) {
  if (slot == 0) {
    if (phase == CLOSED) {
      phase = OPENING;
      openAt = now;
      actOn = false;
    } else if (phase == OPEN) {
      const int n = countLines(cards[0].body);
      if (n > 1) quoteIdx = (quoteIdx + 1) % n;
      cachedQuoteKey = -1;
      actOn = true;
      actAt = now;
    }
  } else if (slot == 1) {
    page = (page + 1) % (pages > 0 ? pages : 1);
  } else {
    uint8_t bars[23];
    if (parseSpotifyBars(cards[2].body, bars)) {
      spBurstAt = now;
      spBurstOn = true;
      spStrumCount++;
    } else {
      qrLabel = !qrLabel;
    }
  }
  lastKey = 0xFFFFFFFFu;
}

inline bool isStatic(uint32_t now) {
  if (slot == 0) {
    if (phase == OPENING && now - openAt >= QUOTE_OPEN_MS) phase = OPEN;
    if (actOn && now - actAt >= QUOTE_ACT_MS) actOn = false;
#if defined(SKIN_SPIDER_MASK)
    if (phase == CLOSED) return false;
#else
    if (phase == CLOSED) return lastKey == 101u;
#endif
    if (phase == OPENING || actOn) return false;
    return lastKey == 100u;
  }
  if (slot == 2) {
    uint8_t bars[23];
    if (parseSpotifyBars(cards[2].body, bars)) {
      return false;  // 1 tampilan aktif (animasi not & burst single-click)
    }
    return lastKey == 3u;
  }
  return lastKey == (uint32_t)(slot + 1);
}

static void drawQuoteClosed(uint32_t now) {
  gBuf->fillScreen(K_Q_OUTER);
#if defined(SKIN_SPIDER_MASK)
  const float sway = sinf((float)now / 1050.0f) * 6.5f;
  const int hx = (int)lroundf((float)CX + sway);
  const int hy = (int)lroundf(78.0f + fabsf(sway) * 0.12f);
  skin::lineA(canvas, (float)CX, 0.0f, (float)hx, (float)(hy - 22), K_CREAM, 0.78f);
  skin::Expr e;
  e.eyeOpen = 1.0f; e.squint = 0.25f; e.annoyed = 0.0f;
  skin::drawCharacter(canvas, hx, hy, e, false, 0.56f, sway * 0.02f);
#else
  (void)now;
  skin::Expr e;
  skin::drawCharacter(canvas, CX, 74, e, false, 0.6f);
#endif
  text(txt::fit(gBuf, cards[0].title, 120, &txt::mont12), CX, 134, &txt::mont12, K_CREAM, true);
  stext("klik untuk buka", CX, 148, &fonts::Font0, K_MUTED);
}

static void drawQuoteCardBase() {
  gBuf->fillScreen(K_Q_OUTER);
  box(4, 4, 120, 152, 9, 1.5f, K_Q_BD, K_Q_CARD);
  // Tanda kutip pembuka geometris (aman untuk semua font VLW)
  for (int i = 0; i < 2; i++) {
    const int x = 17 + i * 11;
    gBuf->fillCircle(x, 24, 4, K_Q_MARK);
    gBuf->fillTriangle(x - 4, 23, x + 1, 13, x + 1, 21, K_Q_MARK);
  }
  const auto q = splitLines(cards[0].body);
  std::string body, from = cards[0].from;
  if (!q.empty()) {
    body = q[quoteIdx % q.size()];
    const size_t bar = body.rfind('|');
    if (bar != std::string::npos) {
      from = body.substr(bar + 1);
      body.erase(bar);
    }
  }
  const auto l = txt::wrap(gBuf, body, 98, &txt::mont12);
  const int n = (int)(l.size() < 4 ? l.size() : 4);
  const int y0 = 66 - (n - 3) * 7;
  for (int i = 0; i < n; i++) {
    text(l[i], CX, y0 + i * 15, &txt::mont12,
         #if defined(SKIN_SPIDER_MASK)
         skin::SP_EYE_WHITE
         #else
         K_CREAM
         #endif
         , true);
  }
  if (!from.empty())
    text(txt::fit(gBuf, "- " + from, 108, &txt::mont11), CX, 136, &txt::mont11, K_Q_FROM, true);
}

// Cache kartu quote ke sprite aux supaya animasi asap & bounce bebas biaya wrap/VLW tiap frame
static void drawQuoteCardBaseCached() {
  const int key = 2000 + (quoteIdx & 0xFF);
  if (aux.getBuffer()) {
    if (auxOwner != AUX_MODE3_CARD || cachedQuoteKey != key) {
      resetXform();
      withTarget(&aux, W, H, [&] { drawQuoteCardBase(); });
      auxOwner = AUX_MODE3_CARD;
      cachedQuoteKey = key;
    }
    blitAux();
  } else {
    drawQuoteCardBase();
  }
}

static void drawQuoteOpening(uint32_t ms) {
  if (ms >= 1360) drawQuoteCardBaseCached();
  else            gBuf->fillScreen(K_Q_OUTER);

#if defined(SKIN_SPIDER_MASK)
  if (ms < 420) {
    float hy;
    if (ms < 110) hy = lerpf(78.0f, 86.0f, easeS(clamp01((float)ms / 110.0f)));
    else          hy = lerpf(86.0f, -42.0f, easeIn(clamp01((float)(ms - 110) / 310.0f)));
    const int ihy = (int)lroundf(hy);
    if (ihy > -24) skin::lineA(canvas, (float)CX, 0.0f, (float)CX, (float)(ihy - 22), K_CREAM, 0.8f);
    skin::Expr e;
    e.eyeOpen = (ms < 110) ? 0.82f : 1.12f;
    e.squint  = 0.25f;
    skin::drawCharacter(canvas, CX, ihy, e, false, 0.56f);
    if (ms < 260) {
      GA = 1.0f - easeS(clamp01((float)ms / 260.0f));
      text(txt::fit(gBuf, cards[0].title, 120, &txt::mont12), CX, 134, &txt::mont12, K_CREAM, true);
      GA = 1.0f;
    }
  } else if (ms < 1040) {
    const float dropT = clamp01((float)(ms - 420) / 480.0f);
    const float by = lerpf(-24.0f, 80.0f, outBackSoft(dropT, 1.05f));
    const float jitAmp = easeS(clamp01((float)(ms - 820) / 160.0f));
    const float jitter = sinf((float)ms * 0.048f) * 1.8f * jitAmp;
    const float bx = (float)CX + jitter;
    skin::lineA(canvas, (float)CX, 0.0f, bx, by - 10.0f, K_WHITE, 0.9f);
    const bool flash = (ms > 820) && (((ms / 60u) & 1u) == 0);
    const float r = 10.0f + sinf((float)ms * 0.042f) * 0.9f * jitAmp;
    skin::drawWebPackage(canvas, bx, by, r, flash);
  } else if (ms < 1580) {
    const float u = clamp01((float)(ms - 1040) / 540.0f);
    const float smokeEx = outCubic(clamp01(u / 0.62f));
    const float webEx   = outCubic(clamp01((u - 0.04f) / 0.72f));
    const float webA    = easeS(clamp01(u * 2.8f)) * 0.94f;
    skin::drawSmokeBurst(canvas, CX, 80, smokeEx, 0.0f, 1.0f);
    skin::drawFullScreenWeb(canvas, (float)CX, 80.0f, webEx, webA);
    if (ms < 1180) {
      const float fl = 1.0f - clamp01((float)(ms - 1040) / 140.0f);
      rectA(0, 0, W, H, K_WHITE, fl * fl * 0.45f);
    }
  } else {
    const float fadeT = clamp01((float)(ms - 1580) / (float)(QUOTE_OPEN_MS - 1580));
    const float alpha = 1.0f - easeS(fadeT);
    skin::drawSmokeBurst(canvas, CX, 80, 1.0f, easeS(fadeT), alpha);
    skin::drawFullScreenWeb(canvas, (float)CX, 80.0f, 1.0f + easeS(fadeT) * 0.08f, alpha * 0.94f);
  }
#else
  static const int8_t P[9][2] = {{-42,-52},{22,-56},{-10,-24},{40,-16},{-44,8},{12,14},{42,44},{-28,52},{8,62}};
  const int half = QUOTE_OPEN_MS / 2;
  const bool reveal = (int)ms >= half;
  if (reveal) drawQuoteCardBaseCached();
  const int r = 44 * (reveal ? (int)QUOTE_OPEN_MS - (int)ms : (int)ms) / half;
  if (r > 1)
    for (int i = 0; i < 9; i++) gBuf->fillCircle(CX + P[i][0], 80 + P[i][1], r, 0xC69C);
#endif
}

static void drawQuoteAction(uint32_t elapsed) {
#if defined(SKIN_SPIDER_MASK)
  if (elapsed > 360) {
    const float wIn  = outCubic(clamp01((float)(elapsed - 360) / 480.0f));
    const float wInA = easeS(clamp01((float)(elapsed - 360) / 260.0f));
    const float wOut = (elapsed < 2850)
      ? 1.0f
      : (1.0f - easeS(clamp01((float)(elapsed - 2850) / 700.0f)));
    const float wA = wInA * wOut;
    skin::drawCornerWebOverlay(canvas,   3.0f,   3.0f,  0.0f,       1.5707963f, wIn * 0.88f, wA * 0.82f);
    skin::drawCornerWebOverlay(canvas, 125.0f,   3.0f,  1.5707963f, 1.5707963f, wIn * 0.94f, wA * 0.86f);
    skin::drawCornerWebOverlay(canvas,   3.0f, 157.0f, -1.5707963f, 1.5707963f, wIn * 0.62f, wA * 0.65f);
    skin::drawCornerWebOverlay(canvas, 125.0f, 157.0f,  3.1415926f, 1.5707963f, wIn * 0.66f, wA * 0.68f);
  }

  static constexpr uint32_t DROP_MS = 680;
  static constexpr uint32_t EXIT_AT = 3100;
  auto bobAt = [](uint32_t t) -> float {
    const float env = easeS(clamp01((float)(t - DROP_MS) / 260.0f));
    return sinf((float)(t - DROP_MS) / 290.0f) * 1.6f * env;
  };

  float py;
  if (elapsed < DROP_MS) {
    py = lerpf(-34.0f, 34.0f, outBackSoft((float)elapsed / (float)DROP_MS, 1.1f));
  } else if (elapsed < EXIT_AT) {
    py = 34.0f + bobAt(elapsed);
  } else {
    const float startY = 34.0f + bobAt(EXIT_AT);
    py = lerpf(startY, -36.0f, easeIn(clamp01((float)(elapsed - EXIT_AT) / (float)(QUOTE_ACT_MS - EXIT_AT))));
  }

  const float swayEnv = easeS(clamp01((float)elapsed / 260.0f));
  const float sway    = sinf((float)elapsed / 420.0f) * 3.8f * swayEnv;
  const int   ix      = (int)lroundf((float)CX + sway);
  const int   iy      = (int)lroundf(py);

  float blink = 1.0f;
  if (elapsed >= 1440 && elapsed <= 1700) {
    const float bt = (float)(elapsed - 1440) / 260.0f;
    blink = 0.08f + 0.92f * (0.5f * (1.0f + cosf(bt * 6.2831853f)));
  }

  skin::lineA(canvas, (float)CX, 0.0f, (float)ix, (float)(iy - 15), K_WHITE, 0.88f);
  skin::Expr e;
  e.eyeOpen = blink; e.squint = 0.25f;
  skin::drawCharacter(canvas, ix, iy, e, false, 0.48f, 3.14159265f + sway * 0.015f);
#else
  skin::Expr e;
  e.happy = 1;
  skin::drawCharacter(canvas, CX, 128, e, false, 0.45f);
  if (elapsed < 600) skin::drawBurst(canvas, CX, 128, elapsed / 600.0f, C::WHITE, C::Q_BG);
#endif
}

static void drawQuote(uint32_t now) {
  if (phase == OPENING && now - openAt >= QUOTE_OPEN_MS) phase = OPEN;
  if (actOn && now - actAt >= QUOTE_ACT_MS) actOn = false;

  if (phase == CLOSED) {
    drawQuoteClosed(now);
#if defined(SKIN_SPIDER_MASK)
    lastKey = 0;
#else
    lastKey = 101u;
#endif
    return;
  }
  if (phase == OPENING) {
    drawQuoteOpening(now - openAt);
    lastKey = 0;
    return;
  }
  drawQuoteCardBaseCached();
  if (actOn) {
    drawQuoteAction(now - actAt);
    lastKey = 0;
  } else {
    lastKey = 100u;
  }
}

static void drawTodo() {
  struct Item { std::string s; bool done; };
  std::vector<Item> items;
  int done = 0;
  for (const auto& line : splitLines(cards[1].body)) {
    const bool tagged = (line.size() > 1 && line[1] == '|');
    const bool d = tagged && (line[0] == '1');
    items.push_back({tagged ? line.substr(2) : line, d});
    if (d) done++;
  }
  pages = items.empty() ? 1 : ((int)items.size() + PER_PAGE - 1) / PER_PAGE;
  if (page >= pages) page = 0;

  gBuf->fillScreen(K_BG);
  box(4, 4, 120, 152, 8, 1.5f, K_CARD_BD, K_CARD);
  text("TO-DO", 12, 20, &txt::mont12, K_MINT, false);
  char buf[20];
  snprintf(buf, sizeof(buf), "%d/%d - %d/%d", done, (int)items.size(), page + 1, pages);
  stext(buf, 115, 18, &fonts::Font0, K_MUTED, textdatum_t::middle_right);
  gBuf->drawFastHLine(11, 28, 106, K_CARD_BD);
  if (items.empty()) stext("Tidak ada tugas", CX, 82, &fonts::Font0, K_MUTED);

  for (int i = 0; i < PER_PAGE && page * PER_PAGE + i < (int)items.size(); i++) {
    const Item& it = items[page * PER_PAGE + i];
    const int y = 44 + i * 21;
    if (it.done) {
      gBuf->fillRect(11, y - 5, 10, 10, K_MINT);
      gBuf->drawLine(13, y,     15, y + 2, K_BLACK);
      gBuf->drawLine(15, y + 2, 19, y - 2, K_BLACK);
    } else {
      gBuf->drawRect(11, y - 5, 10, 10, K_MUTED);
    }
    auto l = txt::wrap(gBuf, it.s, 94, &txt::mont9);
    if (l.size() > 2) { l.resize(2); l[1] = txt::fit(gBuf, l[1] + "..", 94, &txt::mont9); }
    for (size_t k = 0; k < l.size(); k++) {
      // Huruf Jepang/Korea tetap 12 px, jadi jarak dua barisnya lebih lebar
      bool wide = false;
      for (unsigned char c : it.s) wide |= c >= 0x80;
      const int ty = (l.size() == 1) ? (y + 3) : (y - 1 + (int)k * (wide ? 11 : 9));
      text(l[k], 25, ty, &txt::mont9, it.done ? K_MUTED : K_CREAM, false);
      if (it.done) gBuf->drawFastHLine(25, ty - 3, txt::width(gBuf, l[k], &txt::mont9), K_MINT);
    }
  }
  lastKey = 2u;
}

// ===================== SPOTIFY CODE (1 LAYAR BERSIH) + GITAR TANPA BORDER =====================
static void drawSpotifyLogo22(int lx0, int ly0, uint16_t fg, uint16_t bg) {
  for (int r = 0; r < 22; r++) {
    for (int c = 0; c < 22; c++) {
      const uint8_t pair = SP_LOGO_22[r * 11 + (c >> 1)];
      const uint8_t a4 = (c & 1) ? (pair & 0x0F) : (pair >> 4);
      if (a4 == 0) continue;
      const uint16_t col = (a4 >= 15) ? fg : blend565(fg, bg, (int)((a4 * 32 + 7) / 15));
      gBuf->drawPixel(lx0 + c, ly0 + r, col);
    }
  }
}

static void drawSpotifyPill(int yTop, const uint8_t bars[23]) {
  static constexpr uint8_t BAR_H[8] = {4, 7, 10, 13, 16, 18, 21, 24};

  // Kontras tinggi hitam-putih agar kamera Spotify konsisten membaca bar & logo
  gBuf->fillRoundRect(1, yTop, 126, 38, 6, SP_PURE_BLK);
  gBuf->drawRoundRect(1, yTop, 126, 38, 6, K_CARD_BD);

  drawSpotifyLogo22(5, yTop + 8, SP_PURE_WHT, SP_PURE_BLK);

  const int cy = yTop + 19;
  for (int i = 0; i < 23; i++) {
    const int bh = BAR_H[bars[i] & 7u];
    const int bx = 32 + i * 4;
    const int by = cy - bh / 2;
    gBuf->fillRect(bx, by, 2, bh, SP_PURE_WHT);
  }
}

static void drawMusicNote(int nx, int ny, bool isDouble, uint16_t col) {
  if (ny < 7 || ny > SP_PILL_Y - 4 || nx < 3 || nx > W - 11) return;
  gBuf->fillEllipse(nx, ny, 2, 1, col);
  gBuf->drawLine(nx + 2, ny, nx + 2, ny - 6, col);
  if (isDouble) {
    gBuf->fillEllipse(nx + 6, ny - 1, 2, 1, col);
    gBuf->drawLine(nx + 8, ny - 1, nx + 8, ny - 7, col);
    gBuf->drawLine(nx + 2, ny - 6, nx + 8, ny - 7, col);
    gBuf->drawLine(nx + 2, ny - 5, nx + 8, ny - 6, col);
  } else {
    gBuf->drawLine(nx + 2, ny - 6, nx + 5, ny - 4, col);
  }
}

static void drawGuitarStage(uint32_t now, uint32_t burstElapsed, bool burstActive) {
  static constexpr uint16_t WOOD_HI  = 0xE56E;
  static constexpr uint16_t WOOD_MID = 0xBC09;
  static constexpr uint16_t WOOD_DK  = 0x7A45;
  static constexpr uint16_t BINDING  = 0xEF16;
  static constexpr uint16_t HOLE_BG  = 0x18A2;
  static constexpr uint16_t NECK_COL = 0x4143;
  static constexpr uint16_t FRET_COL = 0xBD92;
  static constexpr uint16_t BRIDGE_C = 0x4943;
  static constexpr uint16_t STR_BASE = 0xB531;

  const float tSec     = (float)burstElapsed * 0.001f;
  const float strumDir = (spStrumCount & 1u) ? 1.0f : -1.0f;

  // Warna aksen bergantian tiap single click (putih -> krem -> mint)
  uint16_t accentCol = K_WHITE;
  uint16_t secondCol = K_CREAM;
  switch (spStrumCount % 3u) {
    case 1u: accentCol = K_CREAM; secondCol = K_MINT;  break;
    case 2u: accentCol = K_MINT;  secondCol = K_CREAM; break;
    default: accentCol = K_WHITE; secondCol = K_CREAM; break;
  }

  // Idle diam total (hanya not melayang); micro-kick hanya saat single-click strum
  float kick = 0.0f;
  if (burstActive && burstElapsed < 320u) {
    kick = sinf(tSec * 28.0f) * expf(-tSec * 14.0f) * 1.1f * strumDir;
  }
  const float ang = -0.20f + kick * 0.012f;
  const float ca = cosf(ang), sa = sinf(ang);
  const float px = 46.8f + kick * 0.4f;
  const float py = 68.0f + kick * 0.9f;

  auto tx = [&](float lx, float ly) -> int { return (int)lroundf(px + lx * ca - ly * sa); };
  auto ty = [&](float lx, float ly) -> int { return (int)lroundf(py + lx * sa + ly * ca); };
  auto rotQuad = [&](float x0, float y0, float x1, float y1, uint16_t col) {
    const int ax = tx(x0, y0), ay = ty(x0, y0);
    const int bx = tx(x1, y0), by = ty(x1, y0);
    const int cx = tx(x1, y1), cy = ty(x1, y1);
    const int dx = tx(x0, y1), dy = ty(x0, y1);
    gBuf->fillTriangle(ax, ay, bx, by, cx, cy, col);
    gBuf->fillTriangle(ax, ay, cx, cy, dx, dy, col);
  };

  const int holeX = tx(4.0f, 0.0f);
  const int holeY = ty(4.0f, 0.0f);

  // Ripple gelombang akustik (hanya muncul saat single-click)
  if (burstActive) {
    static constexpr uint32_t RIP_START[2] = {50u, 220u};
    static constexpr uint32_t RIP_DUR[2]   = {820u, 860u};
    for (int ri = 0; ri < 2; ri++) {
      if (burstElapsed < RIP_START[ri] || burstElapsed >= RIP_START[ri] + RIP_DUR[ri]) continue;
      const float rt = (float)(burstElapsed - RIP_START[ri]) / (float)RIP_DUR[ri];
      const int ripR = (int)lroundf(9.0f + outCubic(rt) * 24.0f);
      const float inv = 1.0f - rt;
      const int ripA = (int)lroundf(inv * inv * ((ri == 0) ? 26.0f : 18.0f));
      if (ripA > 1 && holeY + ripR < SP_PILL_Y - 2 && holeY - ripR >= 2) {
        const uint16_t rBase = (ri == 0) ? accentCol : K_WHITE;
        gBuf->drawCircle(holeX, holeY, ripR, blend565(rBase, SP_PURE_BLK, ripA));
      }
    }
  }

  // Neck, fret, nut, headstock & tuning pegs
  rotQuad(18.0f, -4.2f, 57.5f, 3.6f, NECK_COL);
  static constexpr float FRETS[7] = {25.0f, 31.0f, 36.5f, 41.5f, 46.0f, 50.0f, 54.0f};
  for (int i = 0; i < 7; i++) {
    gBuf->drawLine(tx(FRETS[i], -3.9f), ty(FRETS[i], -3.9f),
                   tx(FRETS[i],  3.3f), ty(FRETS[i],  3.3f), FRET_COL);
  }
  rotQuad(56.8f, -4.2f, 58.3f, 3.7f, BINDING);
  rotQuad(58.0f, -5.2f, 68.5f, 4.9f, WOOD_DK);
  static constexpr float PEGS[3] = {60.0f, 63.3f, 66.6f};
  for (int i = 0; i < 3; i++) {
    gBuf->fillCircle(tx(PEGS[i], -6.6f), ty(PEGS[i], -6.6f), 1, BINDING);
    gBuf->fillCircle(tx(PEGS[i],  6.2f), ty(PEGS[i],  6.2f), 1, BINDING);
  }

  // Bodi gitar akustik: pinggiran gelap -> binding cream -> kayu spruce
  gBuf->fillCircle(tx(-16.0f, 0.0f), ty(-16.0f, 0.0f), 18, WOOD_DK);
  gBuf->fillCircle(tx(  8.0f, 0.0f), ty(  8.0f, 0.0f), 13, WOOD_DK);
  rotQuad(-14.0f, -11.5f, 8.0f, 11.5f, WOOD_DK);

  gBuf->fillCircle(tx(-16.0f, 0.0f), ty(-16.0f, 0.0f), 17, BINDING);
  gBuf->fillCircle(tx(  8.0f, 0.0f), ty(  8.0f, 0.0f), 12, BINDING);
  rotQuad(-14.0f, -10.5f, 8.0f, 10.5f, BINDING);

  gBuf->fillCircle(tx(-16.0f, 0.0f), ty(-16.0f, 0.0f), 15, WOOD_MID);
  gBuf->fillCircle(tx(  8.0f, 0.0f), ty(  8.0f, 0.0f), 11, WOOD_MID);
  rotQuad(-14.0f, -9.2f, 8.0f, 9.2f, WOOD_MID);

  // Highlight halus di sisi atas bodi
  gBuf->fillCircle(tx(-20.0f, -5.0f), ty(-20.0f, -5.0f), 6, WOOD_HI);

  // Rosette & lubang suara
  gBuf->fillCircle(holeX, holeY, 9, BINDING);
  gBuf->fillCircle(holeX, holeY, 7, HOLE_BG);

  // Bridge & saddle
  rotQuad(-21.0f, -7.2f, -15.5f, 7.2f, BRIDGE_C);
  gBuf->drawLine(tx(-17.8f, -6.0f), ty(-17.8f, -6.0f),
                 tx(-17.8f,  6.0f), ty(-17.8f,  6.0f), BINDING);

  // 6 senar: diam saat idle, bergetar berurutan saat single-click strum
  for (int si = 0; si < 6; si++) {
    const float syB = -5.0f + si * 2.0f;
    const float syN = -3.0f + si * 1.2f;
    float vib = 0.0f;
    uint16_t sCol = STR_BASE;
    bool spark = false;
    int sr = 0;

    if (burstActive) {
      const int orderIdx = (strumDir > 0.0f) ? si : (5 - si);
      const float strAge = tSec - (float)orderIdx * 0.022f;
      if (strAge >= 0.0f && strAge < 0.92f) {
        const float amp  = 2.6f * expf(-strAge * 4.6f);
        const int   glow = (int)lroundf(expf(-strAge * 3.8f) * 32.0f);
        vib  = sinf(strAge * (175.0f + si * 28.0f)) * amp;
        sCol = blend565(accentCol, STR_BASE, glow);
        if (strAge < 0.11f) {
          sr = (int)lroundf(2.0f * (1.0f - strAge / 0.11f));
          spark = (sr > 0);
        }
      }
    }

    const int x0 = tx(-17.8f, syB), y0 = ty(-17.8f, syB);
    const int xm = tx(  4.0f, (syB + syN) * 0.5f + vib);
    const int ym = ty(  4.0f, (syB + syN) * 0.5f + vib);
    const int x1 = tx( 57.5f, syN), y1 = ty( 57.5f, syN);
    gBuf->drawLine(x0, y0, xm, ym, sCol);
    gBuf->drawLine(xm, ym, x1, y1, sCol);

    if (spark) {
      gBuf->fillCircle(tx(4.0f, (syB + syN) * 0.5f), ty(4.0f, (syB + syN) * 0.5f), sr, SP_PURE_WHT);
    }
  }

  // Kilap sapuan strum melintasi lubang suara (0..220 ms)
  if (burstActive && burstElapsed < 220u) {
    const float st = (float)burstElapsed / 220.0f;
    const float lyStart = (strumDir > 0.0f) ? -7.0f : 7.0f;
    const float lyEnd   = -lyStart;
    const float lyHead  = lerpf(lyStart, lyEnd, easeS(st));
    const float lyTail  = lerpf(lyStart, lyEnd, easeS(clamp01(st - 0.35f)));
    const int sAlpha = (int)lroundf((1.0f - st) * 32.0f);
    gBuf->drawLine(tx(4.0f, lyTail), ty(4.0f, lyTail),
                   tx(4.0f, lyHead), ty(4.0f, lyHead),
                   blend565(accentCol, HOLE_BG, sAlpha));
    if (sAlpha > 10) {
      gBuf->fillCircle(tx(4.0f, lyHead), ty(4.0f, lyHead), 1, SP_PURE_WHT);
    }
  }

  // 3 not musik idle melayang halus (meredup sementara saat note burst aktif)
  float idleScale = 1.0f;
  if (burstActive) {
    if (burstElapsed < 140u) {
      idleScale = 1.0f - easeS((float)burstElapsed / 140.0f);
    } else if (burstElapsed < 1100u) {
      idleScale = 0.0f;
    } else {
      idleScale = easeS(clamp01((float)(burstElapsed - 1100u) / 500.0f));
    }
  }
  if (idleScale > 0.04f) {
    for (int ni = 0; ni < 3; ni++) {
      static constexpr uint32_t CYC = 2400u;
      const float nt = (float)((now + (uint32_t)ni * 800u) % CYC) / (float)CYC;
      const int nx = (int)lroundf((float)holeX - 8.0f + ni * 10.0f + sinf(nt * 6.2831853f + ni * 1.7f) * 4.5f);
      const int ny = (int)lroundf((float)holeY - 11.0f - nt * 28.0f);
      const int na = (int)lroundf(sinf(nt * 3.1415926f) * 32.0f * idleScale);
      if (na > 3) {
        const uint16_t nCol = blend565((ni & 1) ? K_MINT : K_CREAM, SP_PURE_BLK, na);
        drawMusicNote(nx, ny, ni == 1, nCol);
      }
    }
  }

  // 5 not musik burst menyebar saat tombol single-click ditekan
  if (burstActive) {
    struct BurstNote { uint16_t delayMs, durMs; float dx, dy, sway; bool dbl; };
    static constexpr BurstNote BURST_NOTES[5] = {
      { 60u, 1250u, -30.0f, 38.0f, 3.5f, false},
      {110u, 1320u, -13.0f, 44.0f, 3.5f, true },
      {150u, 1380u,   8.0f, 46.0f, 4.0f, false},
      {200u, 1300u,  31.0f, 40.0f, 3.5f, true },
      {250u, 1280u,  50.0f, 33.0f, 3.0f, false},
    };
    for (int bi = 0; bi < 5; bi++) {
      const BurstNote& bn = BURST_NOTES[bi];
      if (burstElapsed < bn.delayMs || burstElapsed >= (uint32_t)bn.delayMs + bn.durMs) continue;
      const float u  = (float)(burstElapsed - bn.delayMs) / (float)bn.durMs;
      const float eu = outCubic(u);
      const int nx = (int)lroundf((float)holeX + bn.dx * eu + sinf(u * 6.2831853f + bi * 1.3f) * bn.sway * u);
      const int ny = (int)lroundf(((float)holeY - 8.0f) - bn.dy * eu);
      const float fadeIn  = easeS(clamp01(u / 0.14f));
      const float fadeOut = 1.0f - easeS(clamp01((u - 0.55f) / 0.45f));
      const int na = (int)lroundf(fadeIn * fadeOut * 32.0f);
      if (na > 3) {
        const uint16_t nCol = blend565((bi & 1) ? secondCol : accentCol, SP_PURE_BLK, na);
        drawMusicNote(nx, ny, bn.dbl, nCol);
      }
    }
  }
}

static void drawSpotify(uint32_t now, const uint8_t bars[23]) {
  const uint32_t burstElapsed = spBurstOn ? (now - spBurstAt) : 0u;
  if (spBurstOn && burstElapsed >= SP_BURST_MS) spBurstOn = false;

  gBuf->fillScreen(SP_PURE_BLK);
  drawGuitarStage(now, burstElapsed, spBurstOn);
  drawSpotifyPill(SP_PILL_Y, bars);
  lastKey = 0;
}

static void drawQr() {
  gBuf->fillScreen(K_BG);
  std::string s = cards[2].body.substr(0, cards[2].body.find('\n'));
  while (s.size() > 134) txt::popChar(s);  // batas versi 6 di dashboard
  if (s.empty()) {
    stext("Isi dari dashboard", CX, 80, &fonts::Font0, K_MUTED);
    lastKey = 3u;
    return;
  }
  const int y = qrLabel ? 8 : 20;
  gBuf->fillRect(4, y, 120, 120, K_WHITE);
  const uint8_t ver = (s.size() > 78) ? 6 : 4;
  gBuf->qrcode(s.c_str(), 4, y, 120, ver, false);
  if (qrLabel)
    text(txt::fit(gBuf, cards[2].title, 120, &txt::mont12), CX, 147, &txt::mont12, K_CREAM, true);
  lastKey = 3u;
}

static void drawSlot2(uint32_t now) {
  uint8_t bars[23];
  if (parseSpotifyBars(cards[2].body, bars)) drawSpotify(now, bars);
  else                                       drawQr();
}

inline void frame(uint32_t now) {
  txt::begin();
  if (slot == 0)      drawQuote(now);
  else if (slot == 1) drawTodo();
  else                drawSlot2(now);
}

}  // namespace cardsB