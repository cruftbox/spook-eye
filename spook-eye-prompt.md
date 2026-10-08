# Project: spook-eye

## Goal
Build a Pepper's ghost floating eye prop. An animated eyeball renders on a small round display lying face-up under a 45° clear acrylic reflector, so the eye appears to float in a dark box. This is a port of Adafruit's "Pepper's Ghost Monster Eye" project (https://learn.adafruit.com/peppers-ghost-monster-eye) to cheaper hardware.

## Target hardware
- Board: ESP32-2424S012, a 1.28" round IPS display module with an integrated ESP32-C3
- Display: GC9A01, 240x240, SPI
- MCU: ESP32-C3, single-core RISC-V 160 MHz, ~400 KB SRAM, 4 MB flash, no PSRAM
- USB: USB-Serial/JTAG only, no native USB mass storage
- No-touch version (ignore the touch controller)

Pin mapping commonly reported for this board (VERIFY against the vendor schematic or a known-working example before relying on it):
SCLK=6, MOSI=7, CS=10, DC=2, BL=3, RST=not connected. BOOT button on GPIO9.

## Source material (MIT licensed, keep attribution)
- Adafruit Monster Eyes library: https://github.com/adafruit/Adafruit_Monster_Eyes
- Reference sketch: Adafruit_Learning_System_Guides repo, `Qualia/Qualia_S3_Peppers_Ghost_Monster_Eye/peppersGhostQualia/peppersGhostQualia.ino`
- Eye graphics (hazel, demon, snake): .eye config files plus BMP textures, linked from the guide's "Code the Eye" page

The library supports GC9A01A displays on the ESP32 family but has only been tested on RP2040, RP2350, ESP32-S2, and ESP32-S3. The C3 is untested. The library normally loads graphics from a CircuitPython CIRCUITPY drive, which requires native USB that the C3 lacks.

## Work plan
1. Confirm the hardware: run esptool (flash_id) to confirm ESP32-C3, flash size, and absence of PSRAM. Report the result.
2. Set up a PlatformIO project (Arduino framework). Get a minimal Arduino_GFX GC9A01 test (color fill, circle, text) running to lock down the pin mapping and backlight before touching the eye library.
3. Read the Monster Eyes library source to find how it loads .eye and BMP files and how much RAM it allocates per eye at 240x240. Report the memory budget before writing the port.
4. Replace the CIRCUITPY storage path. Preferred: a LittleFS or FFat partition uploaded from a data/ folder. Fallback: convert the textures to C arrays in flash. Pick whichever needs fewer changes to the library; patch it in a fork or local copy, not in place.
5. Port the reference sketch:
   - One eye, scale 1 (240x240)
   - BOOT button (GPIO9) cycles hazel, demon, snake
   - The float-away-and-return "roll" behavior on by default, toggled by a long press of BOOT
   - A compile-time option to mirror the image horizontally, since the reflector flips it
6. Measure and print the frame rate over serial. Target is 20+ fps.

## Constraints
- Stop and report if the C3 cannot fit the eye textures in RAM or the frame rate is unusable (under ~15 fps). Do not silently degrade quality to make it fit. In that case the fallback hardware is the Waveshare ESP32-S3-LCD-1.28 (same GC9A01 display, ESP32-S3), which is on the library's tested list. Explain the tradeoff and wait for my decision.
- Keep Adafruit's MIT license headers and credit Phil B. / Liz Clark in the README.
- Ask before flashing anything that erases the whole chip.

## Deliverables
- PlatformIO project in this folder with platformio.ini, src/, data/
- README.md: hardware, pin map, build and upload steps (firmware and filesystem image), how to swap eye graphics, measured fps, and notes on the Pepper's ghost reflector setup (45°, thin 0.5 mm sheet to avoid double images, matte black interior)
