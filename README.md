# MiniDesk (1 codebase, 3 board)

    pio run -e esp_desk -t upload          # Board 1 (8 pin, 1.8")
    pio run -e mini_full_bb -t upload      # Board 2 breadboard
    pio run -e mini_full_pcb -t upload     # Board 2 PCB (AO3401 + divider)

Skin Mode 1 Board 2: taruh `src/character_skin.h` (kontrak: skin::Expr, drawCharacter,
drawBurst, drawSense). Tanpa file itu dipakai `src/skin_default.h`.

Flag fitur di `include/boards/*.h` (ubah lalu flash ulang):

- `FEAT_MODE3_SPOTIFY` (hanya Board 1): 1 = Party/Quote/Letter + To-Do + QR/Spotify, 0 = Party/Quote/Letter saja.
- `FEAT_PEER` (semua board): 1 = cari teman aktif, 0 = mati. Pairing butuh 1 di kedua board.

Dashboard: `tools/ble_dashboard.html` (HTTPS / localhost). `?debug=1` untuk pratinjau tanpa board.

Board 2 PCB: gate AO3401 di GPIO3 + pull-up 100k ke 3V3; BAT+ - 100k - GPIO0 - 100k - GND.
