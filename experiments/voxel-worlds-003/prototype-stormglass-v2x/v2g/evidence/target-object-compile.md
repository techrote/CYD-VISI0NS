# Classic ESP32 object compile

- Compiler: `xtensa-esp32-elf-g++` 8.4.0 (`crosstool-NG esp-2021r2-patch5`).
- Flags: `-std=gnu++17 -O2 -fno-exceptions -fno-rtti -mlongcalls -mtext-section-literals -DVISIONS_ESP32=1`.
- Input: `src/stormglass_v2g.cpp`.
- Source SHA-256: `40e1add357f9798ff9be8200abd54e7d624d816c20da7b87b937380ca35aaa74`.
- Result: compile succeeded; object size reports 13,371 B text, 0 B data, 0 B BSS.
- Object SHA-256: `7d61226100dd860d019ac1d923c12b8a69470d989be442f7987c3cf6183c77b3`.

This only checks source compatibility and compiler output for one translation unit. It does not link firmware or measure target memory use, runtime, display throughput, or FPS. The object is in the ignored `build/target/` directory and can be reproduced with the command in the prototype README.
