# Cinder Kite - Sega Master System
Original prerendered-3D rail shooter. ROM: `CinderKite.sms` (2 MB, Sega mapper).

Controls: D-pad steer, 1 fire (hold), 2 nova bomb, PAUSE.

Rebuild (g++, Python 3 with numpy and Pillow, SDCC 4.2+, devkitSMS in ~/.devkitsms):

    mkdir -p gen obj shots
    g++ -O3 -ffast-math scenes.cpp -o scenes && ./scenes      # 3D levels and bosses -> frames
    g++ -O3 sprites.cpp -o sprites && ./sprites              # 3D models -> sprites and title
    g++ -O3 encode.cpp -o encode && ./encode 76 44 7         # frames -> tile stream
    python3 assets.py                                        # pack sprites, font, music
    bash build.sh                                            # compile and link the ROM

`build.sh` uses mkrom.py from the smsvideo toolkit; adjust its path if needed.
`bot.py` (controller-only playthrough) and `verify.py` (picture check) need the smstest emulator.
