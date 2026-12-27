#pragma once
// Daya layar & deep sleep per board
#include <Arduino.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "config.h"
#include "lgfx_setup.hpp"

namespace power {

// Panggil paling awal di setup(), sebelum init layar
inline void boot() {
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)PIN_TFT_BL);  // PIN_TFT_BL == PIN_TFT_PWR == GPIO3
#if USE_TFT_POWER_MOSFET
  pinMode(PIN_TFT_PWR, OUTPUT);
  digitalWrite(PIN_TFT_PWR, LOW);  // AO3401 ON
  delay(60);
#endif
}

[[noreturn]] inline void deepSleep(LGFX_MiniDesk& tft) {
  tft.waitDMA();
#if HAS_BACKLIGHT
  tft.setBrightness(0);
#endif
  tft.sleep();

#if USE_TFT_POWER_MOSFET
  // Lepas bus dan jadikan semua jalur layar hi-Z sebelum VCC diputus (anti back-powering)
  tft.releaseBus();
  const int8_t pins[] = {PIN_TFT_SCK, PIN_TFT_SDA, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST};
  for (int i = 0; i < 5; i++) pinMode(pins[i], INPUT);
  digitalWrite(PIN_TFT_PWR, HIGH);  // AO3401 OFF
  gpio_hold_en((gpio_num_t)PIN_TFT_PWR);
  gpio_deep_sleep_hold_en();
#elif HAS_BACKLIGHT
  ledcDetachPin(PIN_TFT_BL);
  pinMode(PIN_TFT_BL, OUTPUT);
  digitalWrite(PIN_TFT_BL, LOW);
  gpio_hold_en((gpio_num_t)PIN_TFT_BL);
  gpio_deep_sleep_hold_en();
#endif

  while (digitalRead(PIN_BTN_INT) == LOW) delay(10);
  delay(50);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_BTN_INT, ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

}  // namespace power
