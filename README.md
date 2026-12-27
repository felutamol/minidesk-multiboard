# MiniDesk (1 codebase, 3 board)

    pio run -e esp_desk -t upload          # Board 1 (8 pin, 1.8")
    pio run -e mini_full_bb -t upload      # Board 2 breadboard
    pio run -e mini_full_pcb -t upload     # Board 2 PCB (AO3401 + divider)

Skin Mode 1 Board 2: taruh `src/character_skin.h` (kontrak: skin::Expr, drawCharacter,
drawBurst, drawSense). Tanpa file itu dipakai `src/skin_default.h`.

Dashboard: `tools/ble_dashboard.html` (HTTPS / localhost). `?debug=1` untuk pratinjau tanpa board.

Board 2 PCB: gate AO3401 di GPIO3 + pull-up 100k ke 3V3; BAT+ - 100k - GPIO0 - 100k - GND.
