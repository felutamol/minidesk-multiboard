#pragma once
// Board 1: 8 pin, TFT 1.8" V1.1, tanpa MOSFET, backlight PWM GPIO3
#define BOARD_ID              1
#define BOARD_NAME            "MiniDesk-A"
#ifndef FEAT_MODE3_SPOTIFY
#define FEAT_MODE3_SPOTIFY    1   // 1 = Party/Quote/Letter + To-Do + QR-Spotify, 0 = Party/Quote/Letter saja
#endif
#ifndef FEAT_PEER
#define FEAT_PEER             1   // 1 = cari teman (BLE antar board + bunga), 0 = mati
#endif
#if FEAT_MODE3_SPOTIFY
#define CARD_SLOTS            5
#define FEAT_JSON             "\"photo\",\"cards\",\"todo\",\"qr\",\"bl\""
#else
#define CARD_SLOTS            3
#define FEAT_JSON             "\"photo\",\"cards\",\"bl\""
#endif
#define HAS_BACKLIGHT         1
#define USE_TFT_POWER_MOSFET  0
#ifndef USE_BAT_ADC
#define USE_BAT_ADC           0   // 1 setelah divider 100k/100k terpasang di GPIO0
#endif
#define BOARD_MEM_W           132
#define BOARD_MEM_H           162
#define BOARD_ROTATION        0
#define BOARD_SPI_HZ          27000000
#define BOARD_IDLE_SLEEP_MIN  10
#define BOARD_DEEP_MIN        30
#define BOARD_DEEP_LOW_MIN    30
