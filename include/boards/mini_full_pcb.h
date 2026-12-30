#pragma once
// Board 2 PCB final: AO3401 (gate GPIO3 + pull-up 100k ke 3V3), divider baterai
#define BOARD_ID              2
#define BOARD_NAME            "MiniDesk-B"
#define FEAT_JSON             "\"photo\",\"quotes\",\"todo\",\"qr\""
#define FEAT_MODE3_SPOTIFY    1   // Board 2 selalu memakai Mode 3 ini
#ifndef FEAT_PEER
#define FEAT_PEER             1   // 1 = cari teman (BLE antar board + bunga), 0 = mati
#endif
#define CARD_FILE_FMT         "/c%d.json"
#define HAS_BACKLIGHT         0
#define USE_TFT_POWER_MOSFET  1
#define USE_BAT_ADC           1
#define BOARD_MEM_W           128
#define BOARD_MEM_H           160
#define BOARD_ROTATION        2
#define BOARD_SPI_HZ          20000000
#define BOARD_IDLE_SLEEP_MIN  0   // 0 = fitur mati
#define BOARD_DEEP_MIN        20
#define BOARD_DEEP_LOW_MIN    8
