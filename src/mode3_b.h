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
  {"Quotes", "Pelan-pelan juga maju.\nSatu langkah dulu.\nIstirahat itu bagian dari kerja.", ""},
  {"To-Do", "0|Tulis tugasmu di dashboard\n1|Contoh tugas selesai", ""},
  {"Scan aku", "https://github.com/felutamol", ""},
};
static Card cards[3] = {DEFAULT_CARDS[0], DEFAULT_CARDS[1], DEFAULT_CARDS[2]};
static int slot = 0, quoteIdx = 0, page = 0, pages = 1;
static uint32_t popAt = 0, lastKey = 0xFFFFFFFFu;
static bool popOn = false;
static constexpr uint32_t POP_MS = 2500, BURST_MS = 700;
static constexpr int PAGE_LINES = 8;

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

inline void closeAll() { page = 0; popOn = false; lastKey = 0xFFFFFFFFu; }
inline void nextCard() { slot = (slot + 1) % 3; closeAll(); }
inline void releasePeek() { popOn = false; }

inline void setCard(int i, const std::string& title, const std::string& body, const std::string& from) {
  if (i < 0 || i >= 3) return;
  cards[i] = {title, body, from};
  if (i == 0) quoteIdx = 0;
  page = 0;
}

inline void resetCards() {
  for (int i = 0; i < 3; i++) cards[i] = DEFAULT_CARDS[i];
  quoteIdx = 0;
  closeAll();
}

inline void click(uint32_t now) {
  if (slot == 0) {
    const int n = (int)splitLines(cards[0].body).size();
    if (n > 0) quoteIdx = (quoteIdx + 1) % n;
    popOn = true;
    popAt = now;
  } else if (slot == 1) {
    page = (page + 1) % (pages > 0 ? pages : 1);
  }
}

static uint32_t key(uint32_t now) {
  if (popOn && now - popAt >= POP_MS) popOn = false;
  if (slot != 0 || !popOn) return 0;
  const uint32_t t = now - popAt;
  return 1 + (t < BURST_MS ? t / 40 : 100);  // setelah burst, pop-up diam
}

inline bool isStatic(uint32_t now) { return key(now) == lastKey; }

static void drawQuote(uint32_t now) {
  gBuf->fillScreen(C::Q_BG);
  box(2, 2, 124, 156, 8, 1.5f, C::Q_FRAME, C::Q_BG);
  text(txt::fit(gBuf, cards[0].title, 112, &txt::mont12), CX, 18, &txt::mont12, C::SAGE, true);
  const auto q = splitLines(cards[0].body);
  if (!q.empty()) {
    const auto l = txt::wrap(gBuf, q[quoteIdx % q.size()], 112, &txt::mont12);
    for (size_t i = 0; i < l.size() && i < 5; i++)
      text(l[i], CX, 38 + i * 15, &txt::mont12, C::CREAM, true);
  }
  if (popOn) {
    skin::Expr e;
    e.happy = 1;
    skin::drawCharacter(canvas, CX, 124, e, false, 0.55f);
    const uint32_t t = now - popAt;
    if (t < BURST_MS) skin::drawBurst(canvas, CX, 124, t / (float)BURST_MS, C::WHITE, C::Q_BG);
  }
}

static void drawTodo() {
  struct Row { std::string s; bool done, first; };
  std::vector<std::vector<Row>> pg(1);
  for (const auto& item : splitLines(cards[1].body)) {
    const bool done = item.size() > 1 && item[0] == '1' && item[1] == '|';
    const std::string t = (item.size() > 1 && item[1] == '|') ? item.substr(2) : item;
    auto l = txt::wrap(gBuf, t, 100, &txt::mont11);
    if (l.size() > 2) { l.resize(2); l[1] = txt::fit(gBuf, l[1] + "..", 100, &txt::mont11); }
    if ((int)(pg.back().size() + l.size()) > PAGE_LINES) pg.emplace_back();
    for (size_t i = 0; i < l.size(); i++) pg.back().push_back({l[i], done, i == 0});
  }
  pages = pg.size();
  if (page >= pages) page = 0;

  gBuf->fillScreen(C::BG);
  text(txt::fit(gBuf, cards[1].title, 116, &txt::mont15), CX, 19, &txt::mont15, C::CREAM, true);
  gBuf->drawFastHLine(8, 27, 112, C::SAGE);
  int y = 42;
  for (const auto& r : pg[page]) {
    if (r.first) {
      gBuf->drawRect(7, y - 9, 9, 9, C::SAGE);
      if (r.done) gBuf->fillRect(9, y - 7, 5, 5, C::SAGE);
    }
    text(r.s, 21, y, &txt::mont11, r.done ? C::Q_FRAME : C::CREAM, false);
    if (r.done) gBuf->drawFastHLine(21, y - 4, txt::width(gBuf, r.s, &txt::mont11), C::SAGE);
    y += 13;
  }
  char buf[12];
  snprintf(buf, sizeof(buf), "%d/%d", page + 1, pages);
  stext(buf, CX, 152, &fonts::Font0, C::ZZZ);
}

static void drawQr() {
  gBuf->fillScreen(C::BG);
  text(txt::fit(gBuf, cards[2].title, 120, &txt::mont12), CX, 13, &txt::mont12, C::CREAM, true);
  std::string s = cards[2].body.substr(0, cards[2].body.find('\n'));
  while (s.size() > 134) txt::popChar(s);  // batas versi 6
  if (s.empty()) { stext("Isi dari dashboard", CX, 80, &fonts::Font0, C::ZZZ); return; }
  gBuf->qrcode(s.c_str(), 0, 20, 128, 4, true);  // versi mulai 4: <=78 byte = modul 3 px
}

inline void frame(uint32_t now) {
  txt::begin();
  lastKey = key(now);
  if (slot == 0)      drawQuote(now);
  else if (slot == 1) drawTodo();
  else                drawQr();
}

}  // namespace mode3
