#pragma once
// Mode 3 Board 2: Quotes, To-Do berhalaman, QR. Data = kartu {t, b, f} yang sama dengan Board 1.
#include <Arduino.h>
#include <string>
#include <vector>
#include "gfx.h"
#include "text.h"
#include "anim_character.h"

namespace mode3 {

struct Card { std::string title, body, from; };
static const Card DEFAULT_CARDS[3] = {
  {"Daily Quote", "Pelan-pelan juga maju.\nSatu langkah dulu.\nIstirahat itu bagian dari kerja.", ""},
  {"To-Do", "0|Tulis tugasmu di dashboard\n1|Contoh tugas selesai", ""},
  {"Scan aku", "https://github.com/felutamol", ""},
};
static Card cards[3] = {DEFAULT_CARDS[0], DEFAULT_CARDS[1], DEFAULT_CARDS[2]};
static int slot = 0, quoteIdx = 0, page = 0, pages = 1;
static uint32_t popAt = 0, openAt = 0, lastKey = 0xFFFFFFFFu;
static bool popOn = false, qrLabel = true;
enum Phase { CLOSED, OPENING, OPEN };
static Phase phase = CLOSED;
static constexpr uint32_t OPEN_MS = 1400;
static constexpr uint32_t POP_MS = 2500, BURST_MS = 700;
static constexpr int PER_PAGE = 5;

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

static void text(const std::string& s, int x, int y, const lgfx::IFont* f, uint16_t col, bool center) {
  if (s.empty()) return;
  if (center) x -= txt::width(gBuf, s, f) / 2;
  txt::run(gBuf, s, x, y, f, col, true);  // y = baseline
}

inline void closeAll() { page = 0; popOn = false; phase = CLOSED; qrLabel = true; lastKey = 0xFFFFFFFFu; }
inline void nextCard() { slot = (slot + 1) % 3; closeAll(); }
inline void releasePeek() { popOn = false; }

inline void setCard(int i, const std::string& title, const std::string& body, const std::string& from) {
  if (i < 0 || i >= 3) return;
  cards[i] = {title, body, from};
  if (i == 0) { quoteIdx = 0; phase = CLOSED; popOn = false; }
  page = 0;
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
    } else if (phase == OPEN) {
      const int n = (int)splitLines(cards[0].body).size();
      if (n > 0) quoteIdx = (quoteIdx + 1) % n;
      popOn = true;
      popAt = now;
    }
  } else if (slot == 1) {
    page = (page + 1) % (pages > 0 ? pages : 1);
  } else {
    qrLabel = !qrLabel;
  }
}

// Nilai berubah = perlu digambar ulang; diam = 0 / 1
static uint32_t key(uint32_t now) {
  if (phase == OPENING && now - openAt >= OPEN_MS) phase = OPEN;
  if (popOn && now - popAt >= POP_MS) popOn = false;
  if (slot != 0) return 0;
  if (phase == CLOSED) return 1;
  if (phase == OPENING) return 100 + (now - openAt) / 40;
  if (!popOn) return 0;
  const uint32_t t = now - popAt;
  return 2 + (t < BURST_MS ? t / 40 : 90);
}

inline bool isStatic(uint32_t now) { return key(now) == lastKey; }

static void miniFace(int y, float scale, float happy) {
  skin::Expr e;
  e.happy = happy;
  skin::drawCharacter(canvas, CX, y, e, false, scale);
}

static void drawClosed(int faceY) {
  gBuf->fillScreen(C::Q_BG);
  miniFace(faceY, 0.6f, 0);
  text(txt::fit(gBuf, cards[0].title, 120, &txt::mont12), CX, 134, &txt::mont12, C::CREAM, true);
  stext("klik untuk buka", CX, 148, &fonts::Font0, C::ZZZ);
}

static void drawOpenCard(uint32_t now) {
  gBuf->fillScreen(C::Q_BG);
  box(4, 4, 120, 152, 9, 1.5f, C::Q_FRAME, C::Q_BG);
  for (int i = 0; i < 2; i++) {  // tanda kutip besar
    const int x = 17 + i * 13;
    gBuf->fillCircle(x, 24, 4, C::SAGE);
    gBuf->fillTriangle(x - 4, 23, x + 1, 13, x + 1, 21, C::SAGE);
  }
  const auto q = splitLines(cards[0].body);
  std::string body, from = cards[0].from;
  if (!q.empty()) {
    body = q[quoteIdx % q.size()];
    const size_t bar = body.rfind('|');  // "kutipan | sumber"
    if (bar != std::string::npos) {
      from = body.substr(bar + 1);
      body.erase(bar);
    }
  }
  const auto l = txt::wrap(gBuf, body, 104, &txt::mont12);
  const int n = (int)(l.size() < 5 ? l.size() : 5);
  const int y0 = 66 - (n - 3) * 7;
  for (int i = 0; i < n; i++) text(l[i], CX, y0 + i * 15, &txt::mont12, C::CREAM, true);
  if (popOn) {
    miniFace(128, 0.5f, 1);
    const uint32_t t = now - popAt;
    if (t < BURST_MS) skin::drawBurst(canvas, CX, 128, t / (float)BURST_MS, C::WHITE, C::Q_BG);
  } else if (!from.empty()) {
    text(txt::fit(gBuf, "- " + from, 108, &txt::mont11), CX, 140, &txt::mont11, C::SAGE, true);
  }
}

// Asap: menutup layar, lalu menyusut membuka kartu
static void smoke(float size) {
  static const int8_t P[15][3] = {
    {0,0,52},{-38,-22,42},{38,-22,42},{-36,28,42},{36,28,42},{-48,-62,48},{48,-62,48},{0,-68,44},
    {-48,62,48},{48,62,48},{0,68,44},{-56,2,38},{56,2,38},{0,-24,42},{0,24,42}};
  static const uint16_t COL[3] = {0x8CF6, 0xC69C, 0xEF9F};
  for (int k = 0; k < 3; k++)
    for (int i = 0; i < 15; i++) {
      const int r = (int)((P[i][2] - k * 9) * size);
      if (r > 0) gBuf->fillCircle(CX + P[i][0] * size - k * 3, 80 + P[i][1] * size - k * 4, r, COL[k]);
    }
}

static void drawQuote(uint32_t now) {
  if (phase == CLOSED) { drawClosed(74); return; }
  if (phase == OPEN) { drawOpenCard(now); return; }
  const uint32_t t = now - openAt;
  if (t < 350) {                        // karakter menunduk lalu melesat ke atas
    const float u = t / 350.0f;
    drawClosed(74 + (int)(40 * u - 190 * u * u));
  } else if (t < 750) {                 // asap mengembang
    drawClosed(-60);
    smoke((t - 350) / 400.0f * 1.05f);
  } else {                              // asap menyusut
    drawOpenCard(now);
    smoke(1.05f * (1.0f - (t - 750) / (float)(OPEN_MS - 750)));
  }
}

static void drawTodo() {
  struct Item { std::string s; bool done; };
  std::vector<Item> items;
  int done = 0;
  for (const auto& line : splitLines(cards[1].body)) {
    const bool tagged = line.size() > 1 && line[1] == '|';
    const bool d = tagged && line[0] == '1';
    items.push_back({tagged ? line.substr(2) : line, d});
    if (d) done++;
  }
  pages = items.empty() ? 1 : ((int)items.size() + PER_PAGE - 1) / PER_PAGE;
  if (page >= pages) page = 0;

  gBuf->fillScreen(C::BG);
  box(4, 4, 120, 152, 8, 1.5f, C::Q_FRAME, C::BG);
  text("TO-DO", 12, 20, &txt::mont12, C::SAGE, false);
  char buf[20];
  snprintf(buf, sizeof(buf), "%d/%d - %d/%d", done, (int)items.size(), page + 1, pages);
  stext(buf, 93, 16, &fonts::Font0, C::ZZZ);
  gBuf->drawFastHLine(11, 28, 106, C::Q_FRAME);
  if (items.empty()) stext("Tidak ada tugas", CX, 82, &fonts::Font0, C::ZZZ);

  for (int i = 0; i < PER_PAGE && page * PER_PAGE + i < (int)items.size(); i++) {
    const Item& it = items[page * PER_PAGE + i];
    const int y = 44 + i * 21;
    if (it.done) {
      gBuf->fillRect(11, y - 5, 10, 10, C::SAGE);
      gBuf->drawLine(13, y, 15, y + 2, C::BG);
      gBuf->drawLine(15, y + 2, 19, y - 2, C::BG);
    } else {
      gBuf->drawRect(11, y - 5, 10, 10, C::ZZZ);
    }
    auto l = txt::wrap(gBuf, it.s, 94, &txt::mont11);  // maksimal 2 baris
    if (l.size() > 2) { l.resize(2); l[1] = txt::fit(gBuf, l[1] + "..", 94, &txt::mont11); }
    for (size_t k = 0; k < l.size(); k++) {
      const int ty = l.size() == 1 ? y + 4 : y - 1 + (int)k * 10;
      text(l[k], 25, ty, &txt::mont11, it.done ? C::Q_FRAME : C::CREAM, false);
      if (it.done) gBuf->drawFastHLine(25, ty - 4, txt::width(gBuf, l[k], &txt::mont11), C::SAGE);
    }
  }
  if (pages > 1) stext("klik: lanjut", CX, 148, &fonts::Font0, C::ZZZ);
}

static void drawQr() {
  gBuf->fillScreen(C::BG);
  std::string s = cards[2].body.substr(0, cards[2].body.find('\n'));
  while (s.size() > 134) txt::popChar(s);  // batas versi 6
  if (s.empty()) { stext("Isi dari dashboard", CX, 80, &fonts::Font0, C::ZZZ); return; }
  const int y = qrLabel ? 8 : 20;
  gBuf->fillRect(4, y, 120, 120, C::WHITE);
  gBuf->qrcode(s.c_str(), 4, y, 120, 4, false);  // <=78 byte = modul 3 px
  if (qrLabel)
    text(txt::fit(gBuf, cards[2].title, 120, &txt::mont12), CX, 147, &txt::mont12, C::CREAM, true);
}

inline void frame(uint32_t now) {
  txt::begin();
  lastKey = key(now);
  if (slot == 0)      drawQuote(now);
  else if (slot == 1) drawTodo();
  else                drawQr();
}

}  // namespace mode3
