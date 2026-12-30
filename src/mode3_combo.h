#pragma once
// Board 1 dengan FEAT_MODE3_SPOTIFY: slot 0-2 = Party/Quote/Letter, 3 = To-Do, 4 = QR/Spotify
#include "mode3.h"
#include "mode3_b.h"

namespace mode3 {

static int slot = 0;

// Slot 3 dan 4 dilayani slot 1 (To-Do) dan 2 (QR) milik cardsB
inline bool useB() {
  if (slot < 3) { cardsA::slot = slot; return false; }
  cardsB::slot = slot - 2;
  return true;
}

inline void releasePeek() { cardsA::releasePeek(); cardsB::releasePeek(); }
inline void closeAll()    { cardsA::closeAll();    cardsB::closeAll(); }
inline void nextCard()    { slot = (slot + 1) % CARD_SLOTS; closeAll(); }

inline bool getCard(int i, std::string& t, std::string& b, std::string& f) {
  return i < 3 ? cardsA::getCard(i, t, b, f) : cardsB::getCard(i - 2, t, b, f);
}
inline void setCard(int i, const std::string& t, const std::string& b, const std::string& f) {
  if (i < 3) cardsA::setCard(i, t, b, f);
  else       cardsB::setCard(i - 2, t, b, f);
}
inline void resetCards() { cardsA::resetCards(); cardsB::resetCards(); }

inline void click(uint32_t now)    { if (useB()) cardsB::click(now);  else cardsA::click(now); }
inline bool isStatic(uint32_t now) { return useB() ? cardsB::isStatic(now) : cardsA::isStatic(now); }
inline void frame(uint32_t now)    { if (useB()) cardsB::frame(now);  else cardsA::frame(now); }

}  // namespace mode3
