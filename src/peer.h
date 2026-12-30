#pragma once
// Komunikasi dua board tanpa koneksi: manufacturer data + passive scan (NimBLE 1.4.x)
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <string>
#include "config.h"

namespace peer {

enum State : uint8_t { NONE, SEEN, WAITING, FLOWER };

static constexpr uint8_t  PROTO = 1;
static constexpr uint8_t  PALETTES = 4;
static constexpr uint32_t LOST_MS = 5000, READY_MS = 60000;

struct Rx { uint8_t board, ready, color, seq; uint32_t at; bool fresh; };
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static Rx rx = {0, 0, 0, 0, 0, false};

static State    state = NONE;
static uint8_t  ready = 0, color = 0, seq = 0, peerReady = 0;
static uint32_t lastSeen = 0, readyAt = 0, inputAt = 0;
static bool     seen = false, scanning = false, scanFast = false;

inline bool inFlower() { return FEAT_PEER && state == FLOWER; }

static std::string payload() {
  const char p[9] = {(char)0xFF, (char)0xFF, 'M', 'D', (char)PROTO, (char)BOARD_ID,
                     (char)ready, (char)color, (char)seq};
  return std::string(p, 9);
}

// Advertising utama: flags + manufacturer data (14 byte)
static void pushData() {
  NimBLEAdvertisementData ad;
  ad.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  if (FEAT_PEER) ad.setManufacturerData(payload());
  NimBLEDevice::getAdvertising()->setAdvertisementData(ad);
}

// connected = HP sedang tersambung: tetap siaran, tapi non-connectable
inline void advertise(const char* svcUuid, bool connected) {
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->stop();
  adv->setAdvertisementType(connected ? BLE_GAP_CONN_MODE_NON : BLE_GAP_CONN_MODE_UND);
  pushData();
  NimBLEAdvertisementData sr;  // scan response: UUID 128-bit + nama (30 byte)
  sr.setCompleteServices(NimBLEUUID(svcUuid));
  sr.setName(BOARD_NAME);
  adv->setScanResponseData(sr);
  adv->start();
}

class ScanCb : public NimBLEAdvertisedDeviceCallbacks {
  void onResult(NimBLEAdvertisedDevice* d) override {
    const std::string m = d->getManufacturerData();
    if (m.size() != 9 || (uint8_t)m[0] != 0xFF || (uint8_t)m[1] != 0xFF ||
        m[2] != 'M' || m[3] != 'D' || (uint8_t)m[4] != PROTO || (uint8_t)m[5] == BOARD_ID) return;
    portENTER_CRITICAL(&mux);
    rx = {(uint8_t)m[5], (uint8_t)m[6], (uint8_t)m[7], (uint8_t)m[8], millis(), true};
    portEXIT_CRITICAL(&mux);
  }
};
static ScanCb scanCb;

inline void setScan(bool on) {
  if (!FEAT_PEER) return;
  const bool fast = state == WAITING || state == FLOWER;
  NimBLEScan* s = NimBLEDevice::getScan();
  if (on && scanning && fast != scanFast) {  // ganti duty: mulai ulang
    s->stop();
    scanning = false;
  }
  if (on == scanning) return;
  if (on) {
    scanFast = fast;
    s->setAdvertisedDeviceCallbacks(&scanCb, true);  // true: terima duplikat
    s->setActiveScan(false);
    s->setInterval(fast ? 100 : 150);
    s->setWindow(fast ? 40 : 30);  // 40% saat pairing, 20% saat menunggu
    s->setMaxResults(0);  // jangan simpan hasil
    scanning = s->start(0, nullptr, false);
  } else {
    s->stop();
    scanning = false;
  }
}

inline void reset() {
  state = NONE;
  ready = peerReady = 0;
  seen = false;
  portENTER_CRITICAL(&mux);
  rx.fresh = false;
  portEXIT_CRITICAL(&mux);
}

static void setReady(uint8_t v) {
  ready = v;
  readyAt = millis();
  pushData();
}

// Tombol di mode BLE (long press ditangani main)
inline void onClick(bool isDouble, bool isSingle) {
  if (!FEAT_PEER) return;
  inputAt = millis();
  if (state == FLOWER) {
    if (isSingle) {
      color = (color + 1) % PALETTES;
      seq++;
      pushData();
    } else if (isDouble) {
      setReady(0);
      state = seen ? SEEN : NONE;
    }
  } else if (isDouble && seen) {
    setReady(ready ? 0 : 1);
    state = ready ? WAITING : SEEN;
  }
}

// Kembalikan true bila tampilan status perlu digambar ulang
inline bool update(bool transferring) {
  if (!FEAT_PEER) return false;
  setScan(!transferring);
  const State before = state;
  const uint32_t now = millis();

  portENTER_CRITICAL(&mux);
  const Rx r = rx;
  rx.fresh = false;
  portEXIT_CRITICAL(&mux);

  if (r.fresh) {
    seen = true;
    lastSeen = r.at;
    peerReady = r.ready;
    const int8_t d = (int8_t)(r.seq - seq);
    if (d > 0 || (d == 0 && r.color != color && r.board < BOARD_ID)) {
      seq = r.seq;
      color = r.color % PALETTES;
      pushData();
    }
  }
  if (transferring) lastSeen = now;  // scan berhenti saat upload: jangan anggap hilang
  if (seen && !transferring && (int32_t)(now - lastSeen) > (int32_t)LOST_MS) seen = false;

  if (state == FLOWER) {
    // Teman keluar atau hilang: keduanya kembali ke layar BLE
    if (!seen || !peerReady) {
      setReady(0);
      state = seen ? SEEN : NONE;
    }
  } else {
    if (ready && now - readyAt > READY_MS) setReady(0);
    if (ready && seen && peerReady) {
      state = FLOWER;
      inputAt = now;
    } else {
      state = ready ? WAITING : (seen ? SEEN : NONE);
    }
  }
  return state != before;
}

}  // namespace peer
