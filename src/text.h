#pragma once
// Teks kartu Mode 3: UTF-8, Latin pakai Montserrat, Jepang/Korea pakai font bitmap.
#include <LovyanGFX.hpp>
#include <string>
#include <vector>
#include "fonts_mont.h"

namespace txt {

static lgfx::PointerWrapper data9, data11, data12, data15;
static lgfx::VLWfont mont9, mont11, mont12, mont15;
static bool loaded = false;

// Tabel metrik VLW dimuat sekali saja (sekitar 1 KB RAM per ukuran)
inline void begin() {
  if (loaded) return;
  data9.set(MONT9_VLW, sizeof(MONT9_VLW));    mont9.loadFont(&data9);
  data11.set(MONT11_VLW, sizeof(MONT11_VLW)); mont11.loadFont(&data11);
  data12.set(MONT12_VLW, sizeof(MONT12_VLW)); mont12.loadFont(&data12);
  data15.set(MONT15_VLW, sizeof(MONT15_VLW)); mont15.loadFont(&data15);
  loaded = true;
}

// Panjang (byte) satu karakter UTF-8 mulai posisi i, dan codepoint-nya
inline size_t decode(const std::string &s, size_t i, uint32_t &cp) {
  const uint8_t a = s[i];
  size_t n = a >= 0xF0 ? 4 : a >= 0xE0 ? 3 : a >= 0xC0 ? 2 : 1;
  if (i + n > s.size()) n = 1;
  cp = n == 1 ? a : a & (0x7F >> n);
  for (size_t k = 1; k < n; k++) cp = (cp << 6) | (s[i + k] & 0x3F);
  return n;
}

inline bool isHangul(uint32_t cp) {
  return (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0x3130 && cp <= 0x318F);
}
// Jepang tidak memakai spasi: baris boleh dipotong di antara karakternya
inline bool isJapanese(uint32_t cp) {
  return (cp >= 0x3000 && cp <= 0x30FF) || (cp >= 0x3400 && cp <= 0x9FFF) || (cp >= 0xFF00 && cp <= 0xFFEF);
}
// Tanda baca yang tidak boleh berada di awal baris
inline bool isClosing(uint32_t cp) {
  return cp == 0x3001 || cp == 0x3002 || cp == 0xFF01 || cp == 0xFF1F || cp == 0xFF0C ||
         cp == 0xFF0E || cp == 0x300D || cp == 0x300F || cp == 0xFF09 || cp == 0x30FC;
}

inline const lgfx::IFont *pick(uint32_t cp, const lgfx::IFont *latin) {
  if (cp < 0x80) return latin;
  if (isHangul(cp)) return &fonts::efontKR_12;
  return &fonts::lgfxJapanGothic_12;
}

// Gambar (atau hanya ukur) per potongan yang memakai font sama
inline int run(LovyanGFX *g, const std::string &s, int x, int baseline,
               const lgfx::IFont *latin, uint16_t col, bool draw) {
  int w = 0;
  size_t i = 0;
  while (i < s.size()) {
    uint32_t cp;
    size_t n = decode(s, i, cp);
    const lgfx::IFont *f = pick(cp, latin);
    size_t j = i + n;
    while (j < s.size()) {
      n = decode(s, j, cp);
      if (pick(cp, latin) != f) break;
      j += n;
    }
    const std::string part = s.substr(i, j - i);
    g->setFont(f);
    if (draw) {
      g->setTextDatum(textdatum_t::baseline_left);
      g->setTextColor(col);
      g->drawString(part.c_str(), x + w, baseline);
    }
    w += g->textWidth(part.c_str());
    i = j;
  }
  return w;
}

inline int width(LovyanGFX *g, const std::string &s, const lgfx::IFont *latin) {
  return run(g, s, 0, 0, latin, 0, false);
}

inline void popChar(std::string &s) {
  while (!s.empty() && (s.back() & 0xC0) == 0x80) s.pop_back();
  if (!s.empty()) s.pop_back();
}

inline std::string fit(LovyanGFX *g, std::string s, int maxW, const lgfx::IFont *latin) {
  if (width(g, s, latin) <= maxW) return s;
  while (!s.empty() && width(g, s + "..", latin) > maxW) popChar(s);
  return s + "..";
}

inline std::vector<std::string> wrap(LovyanGFX *g, const std::string &text, int maxW,
                                     const lgfx::IFont *latin) {
  std::vector<std::string> out;
  std::string line, word;
  bool space = false;  // ada spasi sebelum word

  auto put = [&]() {
    if (word.empty()) return;
    std::string next = line.empty() ? word : line + (space ? " " : "") + word;
    if (!line.empty() && width(g, next, latin) > maxW) { out.push_back(line); next = word; }
    // Kata yang lebih lebar dari kartu dipotong per karakter
    while (width(g, next, latin) > maxW) {
      std::string head = next;
      while (!head.empty() && width(g, head, latin) > maxW) popChar(head);
      if (head.empty()) break;
      out.push_back(head);
      next.erase(0, head.size());
    }
    line = next;
    word.clear();
    space = false;
  };

  size_t i = 0;
  while (i < text.size()) {
    uint32_t cp;
    const size_t n = decode(text, i, cp);
    if (cp == '\n') {
      put(); out.push_back(line); line.clear(); space = false;
    } else if (cp == ' ' || cp == 0x3000) {
      put(); space = true;
    } else if (isJapanese(cp)) {
      put();
      // Tanda baca penutup ikut menempel pada karakter sebelumnya
      size_t j = i + n;
      while (j < text.size()) {
        uint32_t c2;
        const size_t n2 = decode(text, j, c2);
        if (!isClosing(c2)) break;
        j += n2;
      }
      word = text.substr(i, j - i);
      put();
      i = j;
      continue;
    } else if (cp != '\r') {
      word += text.substr(i, n);
    }
    i += n;
  }
  put();
  if (!line.empty()) out.push_back(line);
  while (!out.empty() && out.back().empty()) out.pop_back();
  return out;
}

}  // namespace txt
