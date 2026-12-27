#pragma once
// Mode 3 Board 2: Quotes (web-bomb + Spidey terbalik), To-Do berhalaman, QR.
// Format data kartu {t, b, f} tetap 100% sama dengan ble.h & tools/ble_dashboard.html.
#include <Arduino.h>
#include <math.h>
#include <string>
#include <vector>
#include "gfx.h"
#include "text.h"
#include "anim_character.h"

namespace mode3 {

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
static bool actOn = false, qrLabel = true;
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

static inline float outBackSoft(float t, float c1 = 1.15f) {
  t = clamp01(t);
  const float u = t - 1.0f;
  return 1.0f + (c1 + 1.0f) * u * u * u + c1 * u * u;
}

static inline void invalidateCache() {
  cachedQuoteKey = -1;
  lastKey = 0xFFFFFFFFu;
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
  page = 0; actOn = false; phase = CLOSED; qrLabel = true;
  invalidateCache();
}
inline void nextCard() { slot = (slot + 1) % 3; closeAll(); }
inline void releasePeek() { actOn = false; lastKey = 0xFFFFFFFFu; }

inline void setCard(int i, const std::string& title, const std::string& body, const std::string& from) {
  if (i < 0 || i >= 3) return;
  cards[i] = {title, body, from};
  if (i == 0) { quoteIdx = 0; phase = CLOSED; actOn = false; }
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
    qrLabel = !qrLabel;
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
    // Frekuensi 0.048 rad/ms agar tidak aliasing di 25-30 FPS, amplitudo naik halus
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
    // Tepat di ms=1580, webA bernilai 0.94f pada kedua fase (tidak melompat)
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
    // Clamp input sebelum easeS() agar jaring sudut tidak muncul balik di >3550 ms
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

  // Kedip halus cosine selama 260 ms (bukan snap biner 1 frame)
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
    auto l = txt::wrap(gBuf, it.s, 94, &txt::mont11);
    if (l.size() > 2) { l.resize(2); l[1] = txt::fit(gBuf, l[1] + "..", 94, &txt::mont11); }
    for (size_t k = 0; k < l.size(); k++) {
      const int ty = (l.size() == 1) ? (y + 4) : (y - 1 + (int)k * 10);
      text(l[k], 25, ty, &txt::mont11, it.done ? K_MUTED : K_CREAM, false);
      if (it.done) gBuf->drawFastHLine(25, ty - 4, txt::width(gBuf, l[k], &txt::mont11), K_MINT);
    }
  }
  if (pages > 1) stext("klik: lanjut", CX, 148, &fonts::Font0, K_MUTED);
  lastKey = 2u;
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
  // Perhatian: versi dikunci ke 4 (teks >78 B bisa gagal bila tidak dinaikkan ke 6)
  gBuf->qrcode(s.c_str(), 4, y, 120, 4, false);
  if (qrLabel)
    text(txt::fit(gBuf, cards[2].title, 120, &txt::mont12), CX, 147, &txt::mont12, K_CREAM, true);
  lastKey = 3u;
}

inline void frame(uint32_t now) {
  txt::begin();
  if (slot == 0)      drawQuote(now);
  else if (slot == 1) drawTodo();
  else                drawQr();
}

}  // namespace mode3