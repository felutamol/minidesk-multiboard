// Mini ESP32-C3: Mode 1 Chibi, Mode 2 Foto, Mode 3 Kartu
#include <Arduino.h>
#include <LittleFS.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "config.h"
#include "lgfx_setup.hpp"
#include "backlight.h"
#include "input.h"
#include "power.h"
#include "gfx.h"
#if BOARD_ID == 1
#include "mode1.h"
#include "mode3.h"
#else
#include "anim_character.h"
#include "mode3_b.h"
#endif
#include "mode2.h"
#include "ble.h"
#include "flower3d.h"

SET_LOOP_TASK_STACK_SIZE(16 * 1024);

static LGFX_MiniDesk tft;
static ButtonInput button;
static int mode = 1;
static bool wasBleActive = false;
static bool forceRedraw = true;
static bool bleToggledOnce = false;
static uint32_t lastBleToggleMs = 0;
static uint32_t modeAt = 0xFFF00000u, bootAt = 0, lastFrame = 0;
static uint32_t statAt = 0, frameCount = 0, drawUs = 0, pushUs = 0;
static bool onBattery = false, idleSleeping = false;
static int batPercent = -1;
static uint32_t lastInputMs = 0;
static int prevMode = 1, prevExpr = 0;

// Posisi terakhir, bertahan selama deep sleep
RTC_DATA_ATTR static uint8_t rtcMode = 1, rtcExpr = 0, rtcPhoto = 0, rtcCard = 0;

// ===================== CALLBACK BLE =====================
static void onPhotoUpdated(int slot) {
  mode2::leave();
  mode2::setSlot(slot, millis());
  forceRedraw = true;
  Serial.printf("[BLE] Foto slot %d diperbarui\n", slot);
}

static void onCardUpdated(int slot, const std::string& title,
                          const std::string& body, const std::string& from) {
  mode3::setCard(slot, title, body, from);
  forceRedraw = true;
  Serial.printf("[BLE] Kartu slot %d diperbarui (judul=\"%s\", dari=\"%s\")\n",
                slot, title.c_str(), from.c_str());
}

static bool onGetCard(int slot, std::string& title, std::string& body, std::string& from) {
  if (slot < 0 || slot > 2) return false;
  title = mode3::cards[slot].title;
  body  = mode3::cards[slot].body;
  from  = mode3::cards[slot].from;
  return true;
}

static void onResetCards() {
  mode3::resetCards();
  forceRedraw = true;
  Serial.println("[BLE] Kartu dikembalikan ke default");
}

static void onBeforeBleStart() {
  if (mode == 2) mode2::leave();
  if (mode == 3) mode3::releasePeek();
  aux.deleteSprite();  // bebaskan ~40 KB RAM untuk NimBLE + buffer foto
  auxOwner = AUX_NONE;
}

static void onBleStopped() {
  Serial.println("[BLE] OFF -> reset penuh");
  while (digitalRead(PIN_BTN_INT) == LOW) delay(10);  // tunggu tombol dilepas
  delay(200);
  NimBLEDevice::deinit(false);             // matikan stack dan controller BLE
  esp_sleep_enable_timer_wakeup(200000);   // bangun lagi setelah 0,2 detik
  esp_deep_sleep_start();                  // bangun = boot dari awal
}

static void onGetBattery(int& batMv, int& batPct) {
#if defined(USE_BAT_ADC) && USE_BAT_ADC
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(PIN_BAT_ADC);
  const int mv = (int)((sum / 8) * 2);  // divider resistor 1:1 (x2) di GPIO0
  batMv = mv;
  if (mv < 2500) {
    batPct = -1;  // dianggap Daya USB / tanpa baterai
  } else {
    int pct = (mv - 3300) * 100 / (4200 - 3300);
    if (pct < 0) pct = 0;
    else if (pct > 100) pct = 100;
    batPct = pct;
  }
#else
  batMv = 0;
  batPct = -1;  // web otomatis menampilkan "Daya USB"
#endif
}

static int onSetBrightness(int v) {
  bl::setUser(v);
  return bl::userLevel;
}

static int onGetBrightness() { return bl::userLevel; }

static void checkBattery() {
  int mv = 0, pct = -1;
  onGetBattery(mv, pct);
  const bool wasLow = bl::lowBat;
  bl::setBattery(pct);
  batPercent = pct;
  if (wasLow != bl::lowBat) forceRedraw = true;  // ikon muncul / hilang
  onBattery = pct >= 0;
}

// ===================== MODE & INPUT =====================
static void switchMode(int m, uint32_t now) {
  if (mode == 2) mode2::leave();
  if (mode == 3) mode3::releasePeek();
  mode = m;
  modeAt = now;
  if (m == 1) mode1::lastT = 0;
  if (m == 2) mode2::enter(now);
  if (m == 3) mode3::closeAll();
  forceRedraw = true;
}

// ===================== HEMAT DAYA =====================
static void enterIdleSleep(uint32_t now) {
  prevMode = mode;
  prevExpr = mode1::target;
  idleSleeping = true;
  if (mode != 1) switchMode(1, now);
  mode1::autoSlept = false;
  mode1::wakeAt = 0;
  mode1::goTo(4, now);
  forceRedraw = true;
  Serial.println("[PWR] idle -> tidur");
}

static void wakeFromIdle(uint32_t now) {
  idleSleeping = false;
  mode1::goTo(prevExpr, now);
  if (prevMode != mode) switchMode(prevMode, now);
  forceRedraw = true;
  Serial.println("[PWR] bangun");
}

static void enterDeepSleep() {
  Serial.println("[PWR] idle lama -> deep sleep");
  rtcMode  = idleSleeping ? prevMode : mode;
  rtcExpr  = idleSleeping ? prevExpr : mode1::target;
  rtcPhoto = mode2::slot;
  rtcCard  = mode3::slot;
  if (NimBLEDevice::getInitialized()) {
    peer::setScan(false);
    NimBLEDevice::deinit(false);
  }
  power::deepSleep(tft);
}

static void powerUpdate(uint32_t now) {
  if (ble::takeActivity() || ble::isTransferring()) lastInputMs = now;
  if (!onBattery) return;  // ADC mati / baterai tidak terdeteksi: jangan tidur
  const uint32_t idle = now - lastInputMs;
  const uint32_t deep = bl::lowBat ? IDLE_DEEP_LOW_MS : IDLE_DEEP_MS;
  if (deep && idle >= deep) enterDeepSleep();
  else if (IDLE_SLEEP_MS && idle >= IDLE_SLEEP_MS && !idleSleeping && !ble::isActive())
    enterIdleSleep(now);
}

static void handle(ButtonEvent e, uint32_t now) {
  if (e == BTN_NONE) return;
  lastInputMs = now;
  if (idleSleeping) {
    mode1::lastActivity = now;
    wakeFromIdle(now);
    if (e != BTN_LONG_PRESS) return;  // klik pertama hanya membangunkan
  }
  static const char *NAMES[] = {"", "Single", "Double", "Triple", "Long"};
  mode1::lastActivity = now;

  if (e == BTN_LONG_PRESS) {
    const uint32_t cur = millis();
    // Pengaman anti double-trigger bila tombol sedikit memantul saat ditekan lama
    if (bleToggledOnce && (uint32_t)(cur - lastBleToggleMs) < 400) return;
    bleToggledOnce = true;
    lastBleToggleMs = cur;

    if (ble::isActive()) ble::stop();
    else ble::start();
    forceRedraw = true;
    lastFrame = 0;
  } else if (ble::isActive()) {
    peer::onClick(e == BTN_DOUBLE_CLICK, e == BTN_SINGLE_CLICK);
    ble::markDirty();
  } else {
    if (e == BTN_TRIPLE_CLICK)      switchMode(mode % 3 + 1, now);
    else if (e == BTN_DOUBLE_CLICK) { if (mode == 3) mode3::nextCard(); }
    else if (mode == 1)             mode1::click(now);
    else if (mode == 2)             mode2::setSlot((mode2::slot + 1) % 5, now);
    else                            mode3::click(now);
    forceRedraw = true;
  }

  Serial.printf("[BTN] %s | mode=%d ekspresi=%d foto=%d kartu=%d BLE=%d\n",
                NAMES[e], mode, mode1::target, mode2::slot, mode3::slot,
                ble::isActive() ? 1 : 0);
}

static bool isStaticFrame(uint32_t now) {
  if (forceRedraw) return false;
  if (now - modeAt < 950) return false;  // biarkan badge "MODE X" selesai memudar

  if (mode == 1) return now - bootAt > BOOT_MS + 100 && mode1::isStatic(now);
  if (mode == 2) return aux.getBuffer() == nullptr || now - mode2::shownAt >= 2000;
  return mode3::isStatic(now);
}

static void batteryIcon() {
  const uint16_t col = bl::lowBat ? 0xF46D : 0x8EB2;
  gBuf->fillRect(84, 2, 43, 11, C::BG);
  gBuf->drawRect(108, 4, 14, 7, col);
  gBuf->fillRect(122, 6, 2, 3, col);
  gBuf->fillRect(110, 6, batPercent / 10, 3, col);
  char buf[8];
  snprintf(buf, sizeof(buf), "%d%%", batPercent);
  stext(buf, 96, 8, &fonts::Font0, col);
}

static void overlays(uint32_t now) {
  resetXform();
  // Saat boot: tampil bila ada baterai. Sesudahnya: hanya bila baterai lemah
  if (batPercent >= 0 && (bl::lowBat || now - bootAt < BOOT_MS)) batteryIcon();
  if (mode == 1 && now - bootAt < BOOT_MS) {
    for (int dx = -1; dx <= 1; dx++)
      for (int dy = -1; dy <= 1; dy++)
        if (dx || dy) stext("Ohayou!", CX + dx, 150 + dy, &fonts::DejaVu9, C::LINE);
    stext("Ohayou!", CX, 150, &fonts::DejaVu9, C::WHITE);
  }
  if (mode == 2 && aux.getBuffer() == nullptr) return;
  const uint32_t mt = now - modeAt;
  if (mt < 900) {
    const float a = clamp01(1 - ((float)mt - 500) / 400);
    rectA(3, 3, 40, 12, C::BG, .9f * a);
    char buf[16];
    snprintf(buf, sizeof(buf), "MODE %d", mode);
    stext(buf, 23, 9, &fonts::Font0, blend565(C::WHITE, C::BG, (int)(a * 32)));
  }
}

void setup() {
  const bool fromButton = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
  power::boot();

  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
#if USE_LOW_CPU_CLOCK
  setCpuFrequencyMhz(CPU_MHZ);
#endif
#if defined(USE_BAT_ADC) && USE_BAT_ADC
  pinMode(PIN_BAT_ADC, INPUT);
#endif
  tftHardReset();
  tft.init();
  tft.setRotation(PANEL_ROTATION);
  tft.fillScreen((uint16_t)0);
  bl::load();
  checkBattery();
  tft.setBrightness(0);  // fade-in dilakukan di loop()

  canvas.setColorDepth(16);
  if (canvas.createSprite(W, H) == nullptr) {
    while (true) { Serial.println("[ERR] canvas gagal dibuat"); delay(1000); }
  }
  aux.setColorDepth(16);
  if (aux.createSprite(W, H) == nullptr) {
    Serial.println("[WARN] aux cache tidak aktif, pakai render langsung");
  }

  if (!LittleFS.begin(true)) Serial.println("[ERR] LittleFS gagal mount");

  ble::Callbacks bleCb;
  bleCb.onPhotoUpdated   = onPhotoUpdated;
  bleCb.onCardUpdated    = onCardUpdated;
  bleCb.onResetCards     = onResetCards;
  bleCb.onBeforeBleStart = onBeforeBleStart;
  bleCb.onGetBattery     = onGetBattery;
  bleCb.onBleStopped     = onBleStopped;
  bleCb.onGetCard        = onGetCard;
  bleCb.onSetBrightness  = onSetBrightness;
  bleCb.onGetBrightness  = onGetBrightness;
  ble::init(bleCb);
  ble::loadSavedCards();

  randomSeed(esp_random());
  button.begin(fromButton);
  bootAt = millis();
  mode1::lastActivity = bootAt;
  lastInputMs = bootAt;

  if (fromButton) {  // kembali ke tampilan sebelum deep sleep
    mode2::setSlot(rtcPhoto, bootAt);
    mode3::slot = rtcCard;
    mode1::goTo(rtcExpr, bootAt);
    if (rtcMode != 1) switchMode(rtcMode, bootAt);
  }
}

void loop() {
  static uint32_t tTemp = 0;
  if (millis() - tTemp >= 10000) {
  tTemp = millis();
  Serial.printf("[TEMP] %.1f C\n", temperatureRead());
  }

  const uint32_t now = millis();
  handle(button.poll(now), now);
  ble::update();
  powerUpdate(millis());

  const bool bleNow = ble::isActive();
  const bool sleeping = mode == 1 && mode1::target == 4 && now - mode1::popStart > 600;
  if (bl::batteryDue(now)) checkBattery();
#if HAS_BACKLIGHT
  bl::update(tft, (bleNow && !peer::inFlower()) || sleeping, millis());
#endif
  if (bleNow != wasBleActive) {
    wasBleActive = bleNow;
    forceRedraw = true;
    lastFrame = 0;
  }

  static bool wasFlower = false;
  const bool inFlower = bleNow && peer::inFlower();
  if (wasFlower && !inFlower) ble::markDirty();
  wasFlower = inFlower;
  if (inFlower) {  // melambat ke 10 FPS setelah 60 detik tanpa klik
    const uint32_t ms = millis();
    if (ms - lastFrame >= (ms - peer::inputAt < 60000 ? TARGET_FRAME_MS : SLEEP_FRAME_MS)) {
      lastFrame = ms;
      tft.waitDMA();
      flower::draw(canvas, ms, peer::color);
      canvas.pushSprite(&tft, 0, 0);
    }
    delay(2);
    return;
  }

  if (bleNow) {
    if (ble::drawStatusScreen()) {
      tft.waitDMA();
      canvas.pushSprite(&tft, 0, 0);
    }
    delay(ble::isTransferring() ? 2 : 10);
    return;
  }

  // FPS rendah hanya setelah transisi ke pose tidur selesai (pop + lipatan telinga)
  const uint32_t frameMs = sleeping ? SLEEP_FRAME_MS : TARGET_FRAME_MS;

  static bool bootOverlay = true;
  if (bootOverlay && now - bootAt >= BOOT_MS) {  // bersihkan overlay boot di layar statis
    bootOverlay = false;
    forceRedraw = true;
  }

  if (!isStaticFrame(now)) {
    if (forceRedraw || now - lastFrame >= frameMs) {
      forceRedraw = false;
      lastFrame = now;
      tft.waitDMA();

      const uint32_t t0 = micros();
      resetXform();
      if (mode == 1)      mode1::frame(now);
      else if (mode == 2) mode2::frame(now);
      else                mode3::frame(now);
      overlays(now);
      const uint32_t t1 = micros();
      drawUs += (t1 - t0);

      canvas.pushSprite(&tft, 0, 0);
      pushUs += (micros() - t1);
      frameCount++;
    }
    delay(4);
  } else {
    delay(8);  // mode diam (foto / kartu statis) → CPU santai
  }

  if (now - statAt >= 3000) {
    if (frameCount)
      Serial.printf("FPS=%.1f draw=%.1fms push=%.1fms heap=%lu\n",
                    frameCount * 1000.0f / (now - statAt),
                    (drawUs / frameCount) / 1000.0f,
                    (pushUs / frameCount) / 1000.0f,
                    (unsigned long)ESP.getFreeHeap());
    statAt = now; frameCount = 0; drawUs = 0; pushUs = 0;
  }
}