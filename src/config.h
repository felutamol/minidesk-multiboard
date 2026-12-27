#pragma once
#include <Arduino.h>

#if defined(BOARD_ESP_DESK)
#include "boards/esp_desk.h"
#elif defined(BOARD_MINI_BB)
#include "boards/mini_full_bb.h"
#elif defined(BOARD_MINI_PCB)
#include "boards/mini_full_pcb.h"
#else
#error "Pilih env: esp_desk, mini_full_bb, atau mini_full_pcb"
#endif

// ===================== PINOUT ESP32-C3 SUPERMINI =====================
constexpr int8_t PIN_TFT_SCK  = 4;
constexpr int8_t PIN_TFT_SDA  = 6;   // MOSI
constexpr int8_t PIN_TFT_RST  = 10;
constexpr int8_t PIN_TFT_DC   = 7;
constexpr int8_t PIN_TFT_CS   = 5;   // Terkonfirmasi CS active-LOW (bukan BLK)
constexpr int8_t PIN_BTN_INT  = 1;   // Tombol Interrupt (INPUT_PULLUP -> GND)

constexpr int8_t PIN_TFT_BL   = 3;   // Board 1: backlight
constexpr int8_t PIN_TFT_PWR  = 3;   // Board 2 PCB: gate AO3401 (LOW = nyala)
constexpr int8_t PIN_BAT_ADC  = 0;

#define USE_LOW_CPU_CLOCK     1
#define CPU_MHZ               160    // 160 MHz agar alpha-blend & float animasi halus (80 untuk lebih hemat daya)
#define USE_PANEL_ST7735S     1

constexpr uint16_t TFT_W            = 128;
constexpr uint16_t TFT_H            = 160;
constexpr uint16_t PANEL_MEM_W      = BOARD_MEM_W;
constexpr uint16_t PANEL_MEM_H      = BOARD_MEM_H;
constexpr int16_t  PANEL_OFFSET_X   = 0;
constexpr int16_t  PANEL_OFFSET_Y   = 0;
constexpr bool     PANEL_RGB_ORDER  = true;
constexpr bool     PANEL_INVERT     = false;
constexpr uint8_t  PANEL_ROTATION   = BOARD_ROTATION;
constexpr uint8_t  PANEL_SPI_MODE   = 0;
constexpr uint32_t SPI_FREQ_WRITE   = BOARD_SPI_HZ;

// ===================== BACKLIGHT & BATERAI =====================
constexpr uint32_t BL_PWM_FREQ      = 12000;
constexpr uint8_t  BL_PWM_CHANNEL   = 0;
constexpr uint8_t  BL_BRIGHTNESS    = 230;
constexpr uint8_t  BL_MIN_USER      = 30;
constexpr uint8_t  BL_DIM           = 60;        // saat tidur / BLE ON
constexpr uint8_t  BL_LOWBAT        = 80;        // batas saat baterai lemah
constexpr int      BL_FADE_STEP     = 4;
constexpr uint32_t BL_PREVIEW_MS    = 3000;
constexpr int      BAT_LOW_PCT      = 25;
constexpr int      BAT_OK_PCT       = 30;
constexpr uint32_t BAT_CHECK_MS     = 5000;

// ===================== HEMAT DAYA (hanya saat baterai terdeteksi) =====================
constexpr uint32_t IDLE_SLEEP_MS    = BOARD_IDLE_SLEEP_MIN * 60000UL;  // 0 = mati
constexpr uint32_t IDLE_DEEP_MS     = BOARD_DEEP_MIN * 60000UL;        // 0 = mati
constexpr uint32_t IDLE_DEEP_LOW_MS = BOARD_DEEP_LOW_MIN * 60000UL;    // baterai < 25%

// ===================== TIMING & FPS =====================
constexpr uint32_t TARGET_FRAME_MS  = 33;    // ~30 FPS
constexpr uint32_t SLEEP_FRAME_MS   = 66;    // ~15 FPS saat chibi tidur (lebih halus dari 10 FPS)
constexpr uint32_t EDGE_DEBOUNCE_MS = 30;
constexpr uint32_t CLICK_WIN_MS     = 350;
constexpr uint32_t LONG_PRESS_MS    = 1500;

// ===================== FITUR =====================
#define AUTO_SLEEP      0      // 1 = tidur otomatis setelah idle (default simulator: mati)
#define FUR_TUFT        1      // bulu telinga
#define AUTO_BLINK      1
constexpr uint32_t SLEEP_IDLE_MS  = 10000;
constexpr uint32_t BOOT_MS        = 2400;   // lama sapaan "Ohayou!"

// ===================== BLE UPLOAD (BURST MODE) =====================
constexpr const char* BLE_DEVICE_NAME = BOARD_NAME; // wajib diawali "MiniDesk" (cocok filter web)
constexpr size_t      MAX_JPG_BYTES   = 24576;         // maks 24 KB per foto
constexpr size_t      MAX_CARD_JSON   = 3072;          // maks 3 KB per kartu (UTF-8 Jepang/Korea)